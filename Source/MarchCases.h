{
 auto b=emptyCourt;b.ruler=945;b.unlock();
 for(auto& m:b.men)for(int& z:m.stats)z=100;
 headquarters::marchOnline=1;
 int next=0;
 CHECK(headquarters::makeMarch(b).nominal()==0);
 for(int t:{0,2}){
    for(int k:headquarters::panel(t,0).seats)if(k){
       CHECK(change(b,{7,945,0,k,ids[next++]}));
       if(next<28)CHECK(headquarters::makeMarch(b).nominal()==0);
       if(next>=15)CHECK(headquarters::makeMarch(b).truck()==2000);
    }
    CHECK(headquarters::makeMarch(b).nominal()==(t?1000:0));
 }
 CHECK(next==28);
 {
   BYTE pp[512]{},a[140]{};Man m=b.men.front();put<WORD>(pp,16,m.id);
   a[0]=a[1]=1;for(int z=0;z<5;++z){a[132+z]=80;a[4+z]=5;m.stats[z]=86;}
   a[5]=BYTE(-5);m.stats[1]=76;
   CHECK(!shu::originalStats::recover(m,pp,nullptr)&&m.stats[0]==86);
   a[24]=42;CHECK(!shu::originalStats::recover(m,pp,a));a[24]=0;
   CHECK(shu::originalStats::recover(m,pp,a)&&m.stats[0]==81&&m.stats[1]==81);
   auto c=b;auto draft=planStaff(c,0,4);CHECK(!staffCount(draft)||staffApply(c,draft));
   CHECK(!staffCount(planStaff(c,2,4)));
   auto guard=emptyCourt;guard.ruler=945;guard.unlock();
   FILE* fin=nullptr;
   if(!fopen_s(&fin,"../../roster70.txt","r")&&fin){
      guard.men.clear();int id,x,y,z,q,v,h;
      while(fscanf_s(fin,"%d%d%d%d%d%d%d",&id,&x,&y,&z,&q,&v,&h)==7){
        Man person{id,0,h,100,true,L"fixture"};int stats[]={x,y,z,q,v};memcpy(person.stats,stats,sizeof(stats));guard.men.push_back(person);
      }
      fclose(fin);guard.sortList();CHECK(guard.men.size()==101);
      CHECK(change(guard,{7,945,0,98,596}));CHECK(change(guard,{7,945,0,9,904}));
      auto r=planStaff(guard,0,4);CHECK(staffApply(guard,r));
      printf("PASS joint roster size=%zu Liang=%d Zhao=%d Li=%d count=%d\n",guard.men.size(),guard.get(440)->old,guard.get(596)->old,guard.get(904)->old,guard.filled());
      CHECK(guard.get(440)->old==14&&courtTab(0,guard.get(596)->old)==4&&guard.filled()==89);
      CHECK(!staffCount(planStaff(guard,3,4)));
      guard.preview=false;Model sample;sample.receive(guard,true);
      sample.press(Tab+5);sample.press(Automatic);CHECK(sample.mode==5);
      sample.press(HanSelect);CHECK(sample.wait&&designate(guard,sample.req));
      sample.receive(guard,false);CHECK(sample.tab()==5);sample.press(Automatic);
      CHECK(sample.wait&&sample.req.slot==5&&staffCount(sample.req)==11);
      auto initial=guard;CHECK(staffApply(guard,sample.req)&&guard.filled()==100);
      for(int k=1;k<=N;k++)if(initial.office[k].who)CHECK(initial.office[k].who==guard.office[k].who);
      CHECK(!staffCount(planStaff(guard,4,5)));
      int seat=shuViews[4].seats[1];int holder=guard.office[seat].who;
      CHECK(change(guard,{guard.force,guard.ruler,seat,0,holder}));
      auto partial=guard;auto fill=planStaff(guard,4,5);CHECK(staffCount(fill)==1&&staffApply(guard,fill));
      for(int k=1;k<=N;k++)if(k!=seat)CHECK(partial.office[k].who==guard.office[k].who);
      CHECK(guard.filled()==100&&guard.head==initial.head);
      puts("PASS live-mode Shu 89 -> manual commander -> 100, vacancy-only refill, no changes to incumbents");
   }
 }
 {auto a=b;auto z=headquarters::makeMarch(a);
 for(int i=15;i<28;++i){auto off=z.evaluate([&](int id){return id!=z.who[i];}); CHECK(!off.battle()&&!off.relief()&&off.transport()==2000);}
 CHECK(groupList(a)[2].tab==2);
 for(int group:{0,2}){auto c=a;auto draft=planStaff(c,group,1);CHECK(!staffCount(draft)||staffApply(c,draft));CHECK(headquarters::makeMarch(c).nominal()==1000);}
 }
 auto weaker=b;
 for(auto& m:weaker.men)if(m.id==ids[0])m.stats[2]=40;
 CHECK(headquarters::makeMarch(weaker).nominal()==933);
 auto dual=b;
 CHECK(change(dual,{7,945,0,chief,ids[1]}));
 {auto protectedBook=dual;auto draft=planStaff(protectedBook,3,4);
  CHECK(!staffCount(draft)||staffApply(protectedBook,draft));
  CHECK(protectedBook.get(ids[1])->extra==dual.get(ids[1])->extra&&protectedBook.get(ids[1])->old==dual.get(ids[1])->old);
  puts("PASS joint dual protected, no Condition fallback, name mismatch, both signed deltas and XP retained");
 }
 CHECK(headquarters::makeMarch(dual).nominal()==965&&dual.get(ids[1])->stats[2]==100);
 CHECK(headquarters::caption(dual,0).find(L"+9.65%")!=S::npos);
 CHECK(headquarters::makeMarch(b).view().transport()==2000);
 CHECK(headquarters::makeMarch(b).efficiency()==10000);
 CHECK(headquarters::makeMarch(b).view().relief()==1000);
 pub(b);
 CHECK(hanAbsence::apply(region,player(33),200,2,0)==110);
 CHECK(hanAbsence::apply(region,player(33),200,2,1)==110);
 
 BYTE u[0x160]{};put<WORD>(u,0x12,ids[33]);
 for(int type:{1,2}){
    u[0x10]=BYTE(type);
    CHECK(CourtMarchFixture(u,100.f)==(type==1?110.f:120.f));
    CHECK(CourtMarchFixture(u,0.f)==0.f);
    CHECK(CourtMarchFixture(u,-1.f)==-1.f);
    for(int k:{0,1,4,15,33}){
       auto old=player(k)[0xe6];player(k)[0xe6]=6;
       const int expected=k==0||k==33?0:type==1?(k==1?930:k==4?972:0):(k==1?1786:k==4?1915:2000);
       CHECK(CourtMarchFixture(u,10000.f)==10000.f+expected);
       player(k)[0xe6]=old;
    }
    for(float speed:{12.f,14.f,20.f,30.f,32.76f}){
       float v=CourtMarchFixture(u,speed);
       CHECK(fabs(double(v)-speed*(type==1?1.1:1.2))<0.00001);
       for(float weather:{1.f,.95f,.90f,.8f,.85f,.70f,.45f,.35f,.10f})
          CHECK(fabs(double(v*weather)-speed*(type==1?1.1:1.2)*weather)<0.00001);
    }
 }
 u[0x10]=3;CHECK(CourtMarchFixture(u,100.f)==100.f);
 u[0x10]=1;
 LARGE_INTEGER freq,begin,end;
 QueryPerformanceFrequency(&freq);QueryPerformanceCounter(&begin);
 for(int i=0;i<100000;++i)CHECK(CourtMarchFixture(u,100.f)==110.f);
 QueryPerformanceCounter(&end);
 printf("PASS March 100000 full-team reads (mock world) %.3f ms\n",1000.0*(end.QuadPart-begin.QuadPart)/freq.QuadPart);
 u[0x10]=1;pub(dual);CHECK(CourtMarchFixture(u,100.f)==109.65f);
 pub(emptyCourt);CHECK(CourtMarchFixture(u,100.f)==100.f);
 pub(q);
 puts("PASS Shu movement: troops/transport split, 13-seat gate, chief, dual, staff gaps, no personal bonuses, non-units, reset");
}

