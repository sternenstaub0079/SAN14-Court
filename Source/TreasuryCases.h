{
 using namespace shu;
 CHECK(crownLabel(defaultCrownCost)==L"칭제 금 100만");
 const S folder=root;
 wchar_t temp[MAX_PATH]{};const DWORD n=GetTempPathW(MAX_PATH,temp);CHECK(n&&n<MAX_PATH);
 root=S(temp)+L"CourtPaymentTest-"+std::to_wstring(GetCurrentProcessId())+L"-"+std::to_wstring(GetTickCount64());
 CHECK(CreateDirectoryW(root.c_str(),nullptr));
 countCities(4);fac[0x47]=2;put<WORD>(men[0],0xe2,1);
 setGold(1,120000);setGold(2,330000);setGold(3,490000);setGold(4,140000);setGold(5,900000);
 Context ctx{};CHECK(session(ctx));ctx.count=6001;ctx.people=(P*)(dataWorld+0x158);
 Book king{};king.ruler=ctx.ruler;king.force=ctx.fid;king.floor=3;king.cities=4;
 king.ok=true;king.date=dateAt(ctx);king.unlock();
 CHECK(readTreasury(ctx,king)&&king.gold==1080000&&king.homeShare()==110000&&king.usableGold()==1040000&&king.canCrown());
 {
    const auto* priorApi=shu::api;
    S14_CoreAPI probe=*priorApi;
    static int checks=0;
    probe.Readable=[](const void*,uintptr_t){++checks;return 1;};
    shu::api=&probe;
    Book exact=king,fast=king;
    CHECK(readTreasury(ctx,exact));int normal=checks;checks=0;
    CHECK(readTreasury(ctx,fast,true)&&fast.funds==exact.funds&&fast.gold==exact.gold);
    const int batched=checks;CHECK(batched<normal);
    probe.Readable=[](const void*,uintptr_t n){return int(n<=0xe4);};
    setGold(2,330003);CHECK(readTreasury(ctx,fast,true)&&fast.gold==1080003);
    setGold(2,330000);CHECK(readTreasury(ctx,fast,true)&&fast.funds==exact.funds);
    shu::api=priorApi;
    printf("PASS treasury range validation %d -> %d probes; strict API refresh and exact transaction path\n",normal,batched);
 }
 static BYTE national[49][0x90]{};
 for(int i=1;i<=48;i++){
   wcscpy_s(reinterpret_cast<wchar_t*>(national[i]+16),4,kingdoms::list[i].name);
   put<P>(dataWorld,0x78168+8*i,national[i]);
 }
 fac[0x48]=0;kingdomBridge::read(ctx,king);
 CHECK(king.country.available==kingdoms::full&&king.country.busy==0);
 CHECK(!legalName(king,crownRequest(king,0))&&!legalName(king,crownRequest(king,49)));
 const auto order=crownRequest(king,7);Book after=king;
 CHECK(change(after,order)&&after.gold==80000&&after.funds.amount[4]==50000&&!after.canCrown());
 auto failed=[&](){return balance(1)==120000&&balance(2)==330000&&balance(3)==490000&&balance(4)==140000&&balance(5)==900000;};
 CrownPayment tx{&ctx,&king,&order};
 CHECK(tx.debit()&&tx.paid==4&&tx.ledger[0].id==1&&tx.ledger[1].id==3&&tx.ledger[2].id==2&&tx.ledger[3].id==4);
 CHECK(!tx.debit()&&balance(1)==10000&&balance(2)==10000&&balance(3)==10000&&balance(4)==50000&&balance(5)==900000);
 CHECK(tx.refund()&&failed());
 for(int j=0;j<4;j++){
   CrownPayment test{&ctx,&king,&order};test.stopAt=j;
   CHECK(!test.debit()&&!test.refundFailed&&failed());
 }
 auto rec=snapshot(after);
 kingdomBridge::Change dual{&ctx,&king,&order};
 simulateCommitFailure=true;CrownPayment partial{&ctx,&king,&order};
 CHECK(!storeRecord(0,rec,&partial,nullptr,&dual)&&fac[0x48]==0&&!dual.changed&&!dual.failed&&failed()&&!partial.refundFailed&&GetFileAttributesW(path(0,2).c_str())==INVALID_FILE_ATTRIBUTES);
 simulateCommitFailure=false;
 cities[2][0x30]=3;CHECK(!tx.debit()&&failed());cities[2][0x30]=1;
 setGold(2,330001);setGold(3,489999);
 Book moved=king;CHECK(readTreasury(ctx,moved)&&moved.gold==king.gold&&!currentQuote(moved,order)&&!tx.debit());
 setGold(2,330000);setGold(3,490000);CHECK(failed());
 put<WORD>(men[0],0xe2,4);CHECK(!tx.debit()&&failed());put<WORD>(men[0],0xe2,1);
 setGold(1,79999);Book low=king;CHECK(readTreasury(ctx,low)&&low.usableGold()==999999&&!low.canCrown());
 setGold(1,80000);CHECK(readTreasury(ctx,low)&&low.canCrown()&&low.usableGold()==1000000);
 setGold(1,1010000);Book local=king;CHECK(readTreasury(ctx,local));
 auto one=crownRequest(local);CrownPayment alone{&ctx,&local,&one};
 CHECK(alone.debit()&&alone.paid==1&&balance(1)==10000&&balance(2)==330000&&alone.refund());
 setGold(1,500);setGold(2,600000);setGold(3,600000);
 Book thin=king;CHECK(readTreasury(ctx,thin)&&!thin.homeShare()&&thin.canCrown());
 auto poor=crownRequest(thin);CrownPayment skip{&ctx,&thin,&poor};
 CHECK(skip.debit()&&skip.paid==2&&balance(1)==500&&balance(2)==10000&&balance(3)==190000&&balance(4)==140000);
 CHECK(skip.refund()&&balance(1)==500&&balance(2)==600000&&balance(3)==600000);
 setGold(2,330000);setGold(3,490000);
 setGold(1,120000);CHECK(failed());
 CrownPayment complete{&ctx,&king,&order};
 CHECK(!storeRecord(0,rec,&complete)&&failed());
 BYTE foreign[0x268]{};put<WORD>(foreign,16,945);foreign[0x48]=7;
 put<P>(dataWorld,0xdf30+5*8,foreign);
 Book observed=king;kingdomBridge::read(ctx,observed);
 CHECK(!observed.country.allows(7)&&observed.country.allows(24));
 CHECK(!storeRecord(0,rec,&complete,nullptr,&dual)&&!fac[0x48]&&failed());
 put<P>(dataWorld,0xdf30+5*8,nullptr);
 put<P>(dataWorld,0x78168+7*8,national[4]);CHECK(!dual.apply()&&failed());
 put<P>(dataWorld,0x78168+7*8,national[7]);
 fac[0x48]=8;CHECK(!dual.apply()&&fac[0x48]==8);fac[0x48]=0;
 for(int id=1;id<=48;id++){
   auto selected=crownRequest(king,id);
   kingdomBridge::Change selection{&ctx,&king,&selected};
   CHECK(selection.apply()&&fac[0x48]==id&&fac[0x47]==2&&selection.revert()&&!fac[0x48]);
 }
 CrownPayment stopped{&ctx,&king,&order};stopped.stopAt=2;
 kingdomBridge::Change noCharge{&ctx,&king,&order};
 CHECK(!storeRecord(0,rec,&stopped,nullptr,&noCharge)&&failed()&&!fac[0x48]);
 kingdomBridge::Change applyName{&ctx,&king,&order};
 CHECK(storeRecord(0,rec,&complete,nullptr,&applyName)&&complete.paid==4&&fac[0x48]==7&&fac[0x47]==2);
 CHECK(balance(4)==50000&&balance(1)==10000&&balance(2)==10000&&balance(3)==10000&&balance(5)==900000);
 CHECK(!tx.debit()&&balance(4)==50000);
 Record readBack{};CHECK(loadRecord(0,readBack,king.realm())&&readBack.declared);
 CHECK(DeleteFileW(path(0,king.realm()).c_str()));
 // Model an older Liu Bei court with an existing declaration but no native name.
 fac[0x48]=0;put<WORD>(fac,16,952);ctx.ruler=952;
 Book liu=king;liu.ruler=952;liu.crown=true;liu.gold=239500;liu.unlock();
 auto oldRecord=snapshot(liu);liu.crown=false;liu.unlock();
 CHECK(restore(liu,oldRecord)&&liu.tier==4&&liu.crown);
 auto freeOrder=crownRequest(liu,7);CHECK(freeOrder.event==kingdoms::grant&&!freeOrder.quoteCost);
 auto named=liu;CHECK(change(named,freeOrder)&&named.country.id==7&&named.gold==239500&&named.funds==liu.funds);
 auto earlier=freeOrder;earlier.quoteDay--;CHECK(!legalName(liu,earlier));
 auto invalid=freeOrder;invalid.quoteCost=1000000;CHECK(!legalName(liu,invalid));
 kingdomBridge::Change freeName{&ctx,&liu,&freeOrder};
 simulateCommitFailure=true;
 CHECK(!storeRecord(0,snapshot(named),nullptr,nullptr,&freeName)&&!fac[0x48]);
 simulateCommitFailure=false;
 CHECK(storeRecord(0,snapshot(named),nullptr,nullptr,&freeName)&&fac[0x48]==7&&fac[0x47]==2);
 CHECK(balance(4)==50000&&balance(1)==10000&&balance(2)==10000&&balance(3)==10000);
 CHECK(!legalName(named,freeOrder)&&!change(named,freeOrder));
 CHECK(DeleteFileW(path(0,liu.realm()).c_str())&&RemoveDirectoryW(root.c_str()));
 for(int i=1;i<=48;i++)put<P>(dataWorld,0x78168+8*i,nullptr);
 fac[0x48]=0;put<WORD>(fac,16,553);
 puts("PASS 48 native kingdom IDs, distinct homonyms, occupied/stale protection, old Liu Bei declaration free, rollback and single-payment");

 root=folder;fac[0x47]=1;
 for(int i=1;i<=46;i++)setGold(i,i==1?300000:450000);
 countCities(11);
 puts("PASS coronation 1000000 home-first, wealth descending, 10000 reserve, foreign excluded, stale quote, zero/partial rollback, commit failure, exact threshold and save");
}
