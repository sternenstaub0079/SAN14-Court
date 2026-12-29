{
 // All offices and eligibility checks, with collateral offices and an active head.
 int totalSlots=0,tests=0;ULONGLONG startTime=GetTickCount64();
 for(int w=0;w<4;w++){
    Book b=emptyCourt;b.ruler=rulers[w];b.unlock();
    int first=generalAt(w,0),second=generalAt(w,1),third=generalAt(w,2);
    int low=troops(w).seats[w==2?51:47],desk=groupList(b)[2].seats[0];
    int staff=groupList(b)[4].seats[0];
    CHECK(low&&band(w,low)==10);
    for(auto& m:b.men)m.stats[0]=52+(m.id%40);
    CHECK(change(b,{b.force,b.ruler,0,desk,ids[0]}));
    CHECK(change(b,{b.force,b.ruler,0,first,ids[0]}));
    CHECK(change(b,{b.force,b.ruler,0,low,ids[1]}));
    CHECK(change(b,{b.force,b.ruler,0,third,ids[2]}));
    army::Editor e;e.begin(b,first);
    CHECK(e.capacity==(w==2?52:48)&&e.free==e.capacity-3);
    totalSlots+=e.capacity;auto original=snapshot(b).checksum;
    e.put(b,ids[1]);
    CHECK(e.draft.office[first].who==ids[1]&&e.draft.office[low].who==ids[0]);
    CHECK(e.draft.office[desk].who==ids[0]&&e.draft.get(ids[0])->holds(desk)&&e.pay==0);
    CHECK(e.selected==second&&e.moved==2&&!e.removed&&!e.appointed);
    e.put(b,ids[5]);CHECK(e.selected==generalAt(w,3)&&e.appointed==1);
    e.undo(b);e.undo(b);CHECK(snapshot(e.draft).checksum==original&&e.changes.empty());
    e.marked={ids[7],ids[8],ids[9]};e.fill(b);
    CHECK(e.appointed==3&&e.draft.office[second].who==ids[9]&&e.draft.office[first].who==ids[0]);
    CHECK(e.changes.size()==3&&e.marked.empty()&&snapshot(b).checksum==original);
    e.undo(b);CHECK(e.changes.empty());
    e.selected=first;e.act(b,army::Remove);
    CHECK(e.draft.get(ids[0])->holds(desk)&&!e.draft.get(ids[0])->extra&&e.removed==1&&e.pay==-200);
    e.selected=second;e.put(b,ids[0]);CHECK(e.draft.get(ids[0])->holds(desk)&&e.moved==1&&!e.removed);
    Book next;
    CHECK(army::build(b,e.plan,next)&&intact(snapshot(next)));
    auto tamper=e.plan;tamper.plan[desk]=ids[2];CHECK(!army::build(b,tamper,next));
    tamper=e.plan;tamper.plan[low]=ids[0];CHECK(!army::build(b,tamper,next));
    tamper=e.plan;tamper.plan[low]=b.ruler;CHECK(!army::build(b,tamper,next));
    auto stale=b;stale.men[0].loyal--;CHECK(!army::build(stale,e.plan,next));
    stale=b;stale.readOnly=true;CHECK(!army::build(stale,e.plan,next));
    stale=b;stale.tier=0;for(int k:troops(w).seats)if(k)stale.office[k].open=false;
    tamper=army::start(stale);tamper.plan[second]=ids[7];CHECK(!army::build(stale,tamper,next));
    CHECK(designate(b,openRequest(b,first))&&change(b,{b.force,b.ruler,0,staff,ids[1]}));
    e.begin(b,first);e.put(b,ids[1]);CHECK(e.changes.empty()&&!e.hint.empty());
    e.selected=second;e.put(b,ids[1]);CHECK(e.changes.empty()&&!e.hint.empty());
    e.selected=second;e.put(b,ids[0]);CHECK(e.draft.head==second&&e.draft.office[staff].who==ids[1]);
    CHECK(e.draft.office[desk].who==ids[0]&&e.draft.hasHead());
    for(int t=0;t<=4;t++){
       Book team=emptyCourt;team.ruler=rulers[w];team.crown=t==4;team.floor=t;team.cities=1;team.unlock();
       for(int i=40;i<500;++i)team.men.push_back({2101+i,0,0,88,true,L"인사시험"});
       for(auto& m:team.men)m.stats[0]=50+m.id%50;
       e.begin(team,first);CHECK(e.free>0);
       for(int i=0;i<e.free;i++)e.marked.push_back(team.men[i].id);
       e.fill(team);CHECK(!e.free&&e.appointed==e.capacity&&intact(snapshot(e.draft)));
       CHECK(!e.selected);e.undo(team);CHECK(e.free==e.capacity&&e.changes.empty());
       ++tests;
    }
 }
 CHECK(totalSlots==196);
 {
    auto prior=live.ruler;live.ruler=945;put<WORD>(fac,16,945);
    auto a=emptyCourt;a.ruler=945;a.date=shu::dateAt(live);a.unlock();
    const int l0=player(0)[0xe8],l1=player(1)[0xe8];
    player(0)[0xe8]=a.men[0].loyal=85;
    player(1)[0xe8]=a.men[1].loyal=73;
    CHECK(change(a,{a.force,945,0,52,ids[0]})&&change(a,{a.force,945,0,68,ids[1]}));
    pub(a);
    army::Editor d;d.begin(a,52);d.put(a,ids[1]);
    CHECK(d.moved==2&&d.pay==0);
    auto q=shu::forecast(d.plan).quote;
    CHECK(q.proof&&q.count==2&&q.value(ids[0],0)==67&&q.value(ids[1],0)==91);
    shu::LoyaltyBatch edits{};
    CHECK(edits.prepare(live,a,d.draft)&&edits.apply());
    CHECK(player(0)[0xe8]==67&&player(1)[0xe8]==91);
    edits.rollback();CHECK(player(0)[0xe8]==85&&player(1)[0xe8]==73);
    player(0)[0xe8]=BYTE(l0);player(1)[0xe8]=BYTE(l1);
    live.ruler=prior;put<WORD>(fac,16,prior);pub(emptyCourt);
    puts("PASS army swap loyalty 85->67 / 73->91, single final delta, rollback");
 }
 printf("PASS army editor %d seats, %d tiers, 500 officers, dual swap, undo, move, locked, head, stale, aggregate %llu ms\n",totalSlots,tests,GetTickCount64()-startTime);
}