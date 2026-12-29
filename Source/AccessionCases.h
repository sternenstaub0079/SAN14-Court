// A player king and four independent AI kings, ten cities each.
{
 static BYTE national57[49][0x90]{};
 for(int i=1;i<=48;i++){
   wcscpy_s(reinterpret_cast<wchar_t*>(national57[i]+16),4,kingdoms::list[i].name);
   put<P>(dataWorld,0x78168+8*i,national57[i]);
 }
 auto total=[&](int w){int g=0;for(int j=7+10*w;j<=16+10*w;j++)g+=balance(j);return g;};
 auto setup=[&](){
   ai::publish(nullptr);ceremonies::clear();fac[0x47]=2;fac[0x48]=0;
   for(int i=1;i<=6;i++)setGold(i,230000);
   for(int w=0;w<4;w++){
      put<WORD>(realms[w],0x52,WORD(idAt(w,3)));
      realms[w][0x47]=w==0?2:8;realms[w][0x48]=0;
      put<WORD>(troops[w][0],0xe2,WORD(7+10*w));
      for(int j=7+10*w;j<=16+10*w;j++)setGold(j,110000);
   }
 };
 setup();
 d(221,1,1,scenario::Signal::fresh);
 CHECK(!ceremonies::pendingEvent()&&total(0)==1100000&&of(0).book.tier==3);
 d(221,1,11);d(221,1,21);
 CHECK(!ceremonies::pendingEvent()&&of(1).book.tier==3&&total(2)==1100000);
 d(221,2,1);
 const int event[]={54,52,58,217},prefix[]={3,1,2};
 accession::Scene e;
 for(int w=0;w<4;w++){
   auto& b=of(w).book;
   CHECK(ceremonies::pop(e)&&e.valid()&&e.ai&&e.ruler==kings[w]&&e.id()==event[w]);
   CHECK(b.crown&&b.tier==4&&b.native==1&&b.filled()==b.total()&&total(w)==100000);
   if(w==0)CHECK(e.envoyId==440);
   CHECK(b.country.id==realms[w][0x48]&&realms[w][0x47]==1&&cityRanks::ranks.tier(10+w)==4);
   if(w<3)CHECK(e.country==prefix[w]);
   for(int j=7+10*w;j<=16+10*w;j++)CHECK(balance(j)==10000);
   auto user=accession::make(b,false);CHECK(user.valid()&&!user.ai&&user.id()==event[w]);
 }
 CHECK(!ceremonies::pendingEvent()&&fac[0x47]==2&&fac[0x48]==0&&balance(1)==230000);
 for(int i=7;i<=46;i++)setGold(i,210000);
 d(221,2,1);d(221,2,1,scenario::Signal::load);d(221,3,1);
 CHECK(!ceremonies::pendingEvent()&&total(0)==2100000&&total(3)==2100000);
 puts("PASS AI accession 54/52/58/217, 4 simultaneous, 400 appointments, human excluded, opening/11/21, reload, no repeat debit");
 setup();setGold(7,109999);fac[0x48]=1;realms[2][0x48]=2;realms[3][0x47]=1;
 d(221,4,1,scenario::Signal::load);
 CHECK(total(0)==1099999&&of(0).book.tier==3&&total(3)==1100000);
 CHECK(ceremonies::pop(e)&&e.realm==1&&e.country!=1&&e.country!=2&&fac[0x48]==1);
 CHECK(ceremonies::pop(e)&&e.realm==2&&e.country==2&&!ceremonies::pendingEvent());
 troops[0][1][0xe6]=6; // Captured Zhuge Liang is no longer in the court.
 setGold(7,250000);d(221,4,11);CHECK(total(0)==1240000);
 d(221,5,1);CHECK(ceremonies::pop(e)&&e.realm==0&&balance(7)==10000&&total(0)==240000);
 CHECK(e.envoyId==idAt(0,3));
 troops[0][1][0xe6]=4;
 setup();autoCrown::failBeforeRank=true;
 d(221,6,1,scenario::Signal::load);
 autoCrown::failBeforeRank=false;
 CHECK(!ceremonies::pendingEvent());
 for(int w=0;w<4;w++)CHECK(total(w)==1100000&&!realms[w][0x48]&&realms[w][0x47]==(w?8:2));
 put<WORD>(troops[0][0],0xe2,1);troops[1][0][0xe0]=1;
 realms[2][0x48]=1;fac[0x48]=1;realms[3][0x47]=10;
 d(221,7,1);
 CHECK(!ceremonies::pendingEvent());
 for(int w=0;w<4;w++)CHECK(total(w)==1100000);
 troops[1][0][0xe0]=11;
 puts("PASS 1 gold short, reserved balances, occupied names, existing name, home/owner rejection and rollback before rank");
 ai::publish(nullptr);ceremonies::clear();
 // Exercise the real payment handshake, including failed saves and the one-shot
 // success flag returned to the rendering thread. Use only a private temp folder.
 const S previousRoot=shu::root;
 wchar_t dir[MAX_PATH]{};CHECK(GetTempPathW(MAX_PATH,dir));
 shu::root=S(dir)+L"CourtPlayerCrown-"+std::to_wstring(GetCurrentProcessId())+L"-"+std::to_wstring(GetTickCount64());
 CHECK(CreateDirectoryW(shu::root.c_str(),nullptr));
 // Earlier unit tests reused the storage belonging to officer IDs 10..13.
 for(int stale=10;stale<=13;++stale)put<P>(dataWorld,0x158+8*stale,nullptr);
 put<WORD>(fac,16,945);soldier(0,945,1,1,0,L"유선");fac[0x47]=2;fac[0x48]=0;
 for(int i=1;i<=6;i++)setGold(i,230000);
 shu::resetBoard();
 Book userKing;bool trigger=false;
 shu::start(157);CHECK(shu::receive(157,userKing));
 if(!userKing.canCrown())printf("BAD test fixture ok=%d ruler=%d cities=%d tier=%d home=%d gold=%d usable=%d\n",userKing.ok,userKing.ruler,userKing.cities,userKing.tier,userKing.homeId,userKing.gold,userKing.usableGold());
 CHECK(userKing.canCrown());
#include "ArmyTransaction.h"
 auto order=playerCrown(userKing);CHECK(order.country==3&&!order.nameAfter);CHECK(legalName(userKing,order));
 shu::simulateCommitFailure=true;
 CHECK(shu::send(157,order)&&shu::tick(157)&&shu::receive(157,userKing,&trigger));
 CHECK(!trigger&&!userKing.crown&&fac[0x48]==0&&balance(1)==230000);
 shu::simulateCommitFailure=false;
 CHECK(shu::send(157,order)&&shu::tick(157)&&shu::receive(157,userKing,&trigger));
 CHECK(trigger&&userKing.crown&&userKing.country.id==3&&fac[0x48]==3&&fac[0x47]==2&&userKing.gold==380000);
 CHECK(shu::ceremonies::pop(e)&&!e.ai&&e.detached&&e.country==3&&e.ruler==945);
 CHECK(!shu::send(157,order)&&!shu::ceremonies::pendingEvent());
 auto crownedScene=accession::make(userKing,false);CHECK(crownedScene.id()==54&&crownedScene.country==3);
 shu::start(158);CHECK(shu::receive(158,userKing,&trigger)&&!trigger&&userKing.crown);
 CHECK(DeleteFileW(shu::path(0,userKing.realm()).c_str()));
 shu::resetBoard();put<WORD>(fac,16,35);soldier(0,35,1,1,0,L"원소");fac[0x48]=0;
 for(int i=1;i<=6;i++)setGold(i,230000);
 shu::start(159);CHECK(shu::receive(159,userKing)&&userKing.canCrown()&&userKing.isHan());
 auto unpaid=playerCrown(userKing);
 CHECK(unpaid.nameAfter&&!unpaid.country&&legalName(userKing,unpaid)&&!legalName(userKing,crownRequest(userKing,0)));
 auto full=userKing;full.country.busy=kingdoms::full;CHECK(!legalName(full,unpaid));
 full.country.busy=kingdoms::full&~kingdoms::dynasties;
 CHECK(!legalName(full,unpaid)&&!autoCrown::pick(full,full.country.busy));
 full.country.busy&=~kingdoms::bit(25);
 CHECK(legalName(full,unpaid)&&autoCrown::pick(full,full.country.busy)==25);
 for(int id=1;id<=48;id++){
    Book candidate=userKing;candidate.country.busy=0;candidate.country.available=kingdoms::full;
    CHECK(candidate.canChooseName(id)==(id>=4));
    if(id<=3){
       auto blocked=crownRequest(candidate,id);
       CHECK(!legalName(candidate,blocked)&&!change(candidate,blocked)&&!shu::send(159,blocked));
       CHECK(balance(1)==230000&&!fac[0x48]);
    }
 }

 CHECK(shu::send(159,unpaid)&&shu::tick(159)&&shu::receive(159,userKing,&trigger));
 CHECK(trigger&&userKing.crown&&userKing.gold==380000&&fac[0x48]==0);
 Context userCtx{};CHECK(shu::session(userCtx));
 CHECK(!shu::ceremonies::nameDue(userCtx,userKing.date));
 CHECK(shu::ceremonies::pop(e)&&e.id()==217&&e.valid()&&crownReplay::fits(e)&&!e.country);
 CHECK(shu::ceremonies::nameDue(userCtx,userKing.date)&&!shu::ceremonies::nameDue(userCtx,userKing.date));
 shu::start(160);CHECK(shu::receive(160,userKing)&&userKing.crown&&!userKing.country.id);
 for(int id=1;id<=3;id++){
    auto blocked=crownRequest(userKing,id);
    CHECK(blocked.event==kingdoms::grant&&!legalName(userKing,blocked)&&!shu::send(160,blocked));
    auto fake=userKing;fake.country.busy=0;
    kingdomBridge::Change denied{&userCtx,&fake,&blocked};
    CHECK(!denied.apply()&&!fac[0x48]&&userKing.gold==380000);
 }
 auto otherWei=crownRequest(userKing,25);
 CHECK(legalName(userKing,otherWei));
 kingdomBridge::Change alternate{&userCtx,&userKing,&otherWei};
 CHECK(alternate.apply()&&fac[0x48]==25&&alternate.revert()&&!fac[0x48]);
 puts("PASS Han human and AI reserve 1/2/3 only, 45 choices, ID 25 commit, blocked before payment and at grant");
 auto grant=crownRequest(userKing,48);CHECK(grant.event==kingdoms::grant&&!grant.quoteCost);
 CHECK(shu::send(160,grant)&&shu::tick(160)&&shu::receive(160,userKing,&trigger));
 CHECK(!trigger&&userKing.country.id==48&&fac[0x48]==48&&userKing.gold==380000&&!shu::ceremonies::pendingEvent());
 CHECK(DeleteFileW(shu::path(0,userKing.realm()).c_str())&&RemoveDirectoryW(shu::root.c_str()));
 puts("PASS 217 after ceremony prompt once, 48th choice free, no premature name or repeat debit, occupied names blocked");
 shu::root=previousRoot;
 puts("PASS player manual payment pipeline, automatic Shu kingdom, failed save, reopen and no duplicate ceremony");
}