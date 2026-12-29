#pragma once
// Included inside shu. Treasury reads and settlement run on the strategy thread.
// All requests contain value snapshots, never game object addresses.
static bool ownedCity(const Context& c,int id,P& city,originalStats::ReadSpan* scan=nullptr){
 if(id<1||id>46)return false;
 city=field<P>(c.world,0xdd38+8*id);
 if(!city||!(scan?scan->readable(city,0x50):api->Readable(city,0x50))||field<WORD>(city,0x4e)!=id||
    reinterpret_cast<uintptr_t>(city+0x34)%alignof(LONG))return false;
 const int district=city[0x30];if(!district||district>=52)return false;
 P corps=field<P>(c.world,0xe0d0+8*district);
 return valid(corps)&&corps[0x10]==c.fid;
}
static bool readFunds(const Context& c,CityFunds& funds,int& all,originalStats::ReadSpan* scan=nullptr){
 __try{
   funds=CityFunds{};all=0;
   for(int i=1;i<=46;i++){
      P city{};if(!ownedCity(c,i,city,scan))continue;
      const auto gold=field<LONG>(city,0x34);
      if(gold<0||gold>INT_MAX-all)return false;
      funds.mask|=1ull<<i;funds.amount[i]=gold;all+=gold;
   }
   return funds.mask!=0;
 }__except(EXCEPTION_EXECUTE_HANDLER){courtDiag::caught("caught-CourtTreasury",GetExceptionCode());return false;}
}
// Only the menu-opening scan shares validation of adjacent readable records.
 // A transaction and every new quote still validate each city independently.
static bool readTreasury(const Context& c,Book& b,bool opening=false){
 originalStats::ReadSpan scan;
 Treasury home{};CityFunds funds{};int sum=0;
 if(!treasuryAt(c,home)||!readFunds(c,funds,sum,opening?&scan:nullptr)||!funds.has(home.id)||funds.amount[home.id]!=home.gold)return false;
 b.funds=funds;b.homeId=home.id;b.homeName=home.name;b.gold=sum;return true;
}
struct CrownPayment{
 const Context* ctx;
 const Book* shown;
 const Request* order;
 bool refundFailed=false,stale=false;
 // AI and player share the exact same debit ledger. Revalidate the acting
 // ruler and the human session independently before allowing an AI debit.
 int observingPlayer=0;
 bool currentActor()const{
    Context player{};
    if(!session(player,false)||player.world!=ctx->world||player.clock!=ctx->clock||
        ctx->fid!=order->force||ctx->ruler!=order->ruler||dateAt(player)!=order->quoteDay)return false;
    if(!observingPlayer)return player.force==ctx->force&&player.ruler==ctx->ruler&&player.fid==ctx->fid;
    if(player.fid!=observingPlayer||player.force==ctx->force||player.ruler==ctx->ruler||
       ctx->fid==player.fid||ctx->fid<1||ctx->fid>=46||ctx->ruler<=0||ctx->ruler>=ctx->count||
       !ctx->people||!valid(ctx->force)||field<P>(ctx->world,0xdf30+ctx->fid*8)!=ctx->force||
       field<WORD>(ctx->force,0x10)!=ctx->ruler||ctx->force[0x47]!=shown->native||
       ctx->force[0x48]!=shown->country.id)return false;
    P king=ctx->people[ctx->ruler];
    if(!valid(king)||king[0xe6]!=1||field<WORD>(king,0x10)!=ctx->ruler||!king[0xe0]||king[0xe0]>=52)return false;
    auto corps=field<P>(ctx->world,0xe0d0+king[0xe0]*8);
    return valid(corps)&&corps[0x10]==ctx->fid;
 }
 struct Entry{P city;int id,before,after;};
 Entry ledger[46]{};int paid=0;
#ifdef COURT_FIXTURE
 int stopAt=-1;
#endif
 bool refund(){
    bool ok=true;
    while(paid){
       auto& e=ledger[--paid];
       __try{
          P now{};
          if(!ownedCity(*ctx,e.id,now)||now!=e.city||
             InterlockedCompareExchange(reinterpret_cast<volatile LONG*>(now+0x34),e.before,e.after)!=e.after)ok=false;
       }__except(EXCEPTION_EXECUTE_HANDLER){courtDiag::caught("caught-CourtTreasury",GetExceptionCode());ok=false;}
    }
    if(!ok)refundFailed=true;
    return ok;
 }
 bool apply(){
    __try{
       if(!ctx||!shown||!order||paid||!currentQuote(*shown,*order)||order->quoteCost!=crownPrice)return false;
       Treasury home{};CityFunds funds{};int total=0;
       if(!currentActor()||
          !treasuryAt(*ctx,home)||home.id!=order->quoteCity||wcscmp(home.name,shown->homeName.c_str())||
          !readFunds(*ctx,funds,total)||total!=order->quoteGold||!(funds==order->funds)||
          !funds.has(home.id)||funds.amount[home.id]!=home.gold)return false;
       int left=crownPrice;
       while(left){
          const int id=funds.next(home.id);
          if(!id||paid>=46)return false;
          const int before=funds.amount[id],take=std::min(left,funds.spendable(id));
          P city{};if(!ownedCity(*ctx,id,city))return false;
#ifdef COURT_FIXTURE
          if(paid==stopAt)return false;
#endif
          ledger[paid]={city,id,before,before-take};
          if(InterlockedCompareExchange(reinterpret_cast<volatile LONG*>(city+0x34),before-take,before)!=before)return false;
          ++paid;funds.amount[id]-=take;left-=take;
       }
       CityFunds after{};int sum=0;
       return readFunds(*ctx,after,sum)&&sum==total-crownPrice&&after==funds;
    }__except(EXCEPTION_EXECUTE_HANDLER){courtDiag::caught("caught-CourtTreasury",GetExceptionCode());return false;}
 }
 bool debit(){
    if(paid)return false;
    if(apply())return true;
    if(!refund())note("crown-refund-failed");
    return false;
 }
};
