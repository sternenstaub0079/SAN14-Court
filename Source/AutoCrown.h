#pragma once
// Included inside shu, after the AI roster has been sampled, on the strategy thread.
namespace autoCrown {
static int pick(const Book& b,unsigned long long taken){
 auto freeName=[&](int id){return !b.reservedName(id)&&(b.country.available&kingdoms::bit(id))&&!(taken&kingdoms::bit(id));};
 if(b.country.id)return freeName(b.country.id)?b.country.id:0;
 const int w=b.realm();
 if(w==0){if(freeName(3))return 3;if(freeName(7))return 7;}
 if(w==1&&freeName(1))return 1;
 if(w==2&&freeName(2))return 2;
 // For other rulers prefer the name associated with their seat. Do not use
 // tribes, collaborations or the names reserved for the three dynasties.
 static const struct{const wchar_t* city;int id;} seats[]={
   {L"업",14},{L"북평",13},{L"계",13},{L"남피",16},{L"평원",15},{L"북해",15},
   {L"진양",4},{L"장안",11},{L"완",32},{L"하비",20},{L"허창",27},{L"허",27},
   {L"수춘",5},{L"진류",18},{L"양양",36},{L"강릉",36},{L"장사",36},{L"회계",37},
   {L"무위",30},{L"천수",30},{L"낙양",10},{L"성도",8},{L"한중",24}
 };
 for(auto& s:seats)if(b.homeName==s.city&&freeName(s.id))return s.id;
 static const int options[]={4,5,8,9,10,11,12,13,14,15,16,17,19,20,21,23,26,27,28,29,30,31,32,33,35,36,37,18,22,24,25,34};
 constexpr int n=int(sizeof options/sizeof(*options));
 for(int j=0;j<n;++j){int id=options[(j+b.ruler)%n];if(freeName(id))return id;}
 return 0;
}
static bool validate(const Context& a,Book& b){
 __try{
    auto& c=b.country;c.busy=kingdomBridge::occupied(a);c.available=0;
    for(int id=1;id<=kingdoms::count;id++)
       if(kingdomBridge::matches(a.world,id))c.available|=kingdoms::bit(id);
    return c.available!=0;
 }__except(EXCEPTION_EXECUTE_HANDLER){courtDiag::caught("ai-crown-names",GetExceptionCode());return false;}
}
#ifdef COURT_FIXTURE
static bool failBeforeRank=false;
#endif
// Same frame, no callbacks to the UI. The native emperor byte is the last
// commit and persists with this force in a normal game save.
static bool finish(CrownPayment& txn,int chosen){
 const Context& a=*txn.ctx;
 bool named=false;
 __try{
    if(!txn.currentActor()||txn.shown->reservedName(chosen)||!kingdomBridge::matches(a.world,chosen)||
       (kingdomBridge::occupied(a)&kingdoms::bit(chosen)))return false;
    volatile char* label=reinterpret_cast<volatile char*>(a.force+0x48);
    if(*label!=chosen){
       if(_InterlockedCompareExchange8(label,char(chosen),0)!=0)return false;
       named=true;
    }
    if(*label==chosen&&
#ifdef COURT_FIXTURE
       !failBeforeRank&&
#endif
       _InterlockedCompareExchange8(reinterpret_cast<volatile char*>(a.force+0x47),1,
          char(txn.shown->native))==txn.shown->native)return true;
 }__except(EXCEPTION_EXECUTE_HANDLER){courtDiag::caught("ai-crown-commit",GetExceptionCode());}
 if(named){
    __try{
       if(_InterlockedCompareExchange8(reinterpret_cast<volatile char*>(a.force+0x48),0,char(chosen))!=chosen)
          note("kingdom-revert-failed");
    }__except(EXCEPTION_EXECUTE_HANDLER){note("kingdom-revert-failed");}
 }
 return false;
}
static bool begin(const Context& player,cityRanks::Snapshot& map,P* people,int count,Book& b){
 const int i=b.force;
 if(!b.ok||b.readOnly||b.preview||b.crown||i<1||i>=46||player.fid==i||player.ruler==b.ruler||
    player.fid!=map.player||player.world!=map.world||player.clock!=map.clock||
    b.date!=map.date||map.date%100!=1||map.date==map.opening||
    !map.normal(i)||!map.cities[i]||map.ruler[i]!=b.ruler||map.native[i]!=b.native||
    map.tier(i)!=3||b.tier!=3)return false;
 Context actor{map.world,map.faction[i],map.clock,i,b.ruler,count,people};
 if(!readTreasury(actor,b)||!b.canCrown())return false;
 if(!validate(actor,b))return false;
 const int name=pick(b,b.country.busy);
 if(!name){note("ai-crown-no-free-name");return false;}
 auto order=crownRequest(b,name);
 CrownPayment txn{&actor,&b,&order};txn.observingPlayer=map.player;
 if(!txn.debit()){note("ai-crown-debit-rejected");return false;}
 if(!finish(txn,name)){
    if(!txn.refund())note("crown-refund-failed");
    note("ai-crown-aborted");return false;
 }
 for(int j=0;j<txn.paid;j++)b.funds.amount[txn.ledger[j].id]=txn.ledger[j].after;
 b.gold-=crownPrice;b.country.id=name;b.native=map.native[i]=1;
 b.floor=b.initial=4;b.crown=true;b.unlock();
 AcquireSRWLockExclusive(&cityRanks::guard);
 auto& r=cityRanks::ranks;
 if(r.world==map.world&&r.clock==map.clock&&r.date==map.date&&r.faction[i]==actor.force&&r.ruler[i]==b.ruler)
    r.native[i]=1;
 ReleaseSRWLockExclusive(&cityRanks::guard);
 char msg[196]{};
 std::snprintf(msg,sizeof msg,"ai-crown-paid date=%d force=%d ruler=%d kingdom=%d home=%d cities=%d cost=%d left=%d",
   b.date,b.force,b.ruler,name,b.homeId,txn.paid,crownPrice,b.gold);note(msg);
 return true;
}
}
