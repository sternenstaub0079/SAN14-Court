static BYTE arena[501][512]{};
for(int j=0;j<=500;j++)put<P>(dataWorld,fieldCommand::poolOffset+8*j,arena[j]);
auto place=[](BYTE* u,int leader,int cell){
 u[0x10]=1;put<WORD>(u,0x12,WORD(leader));put<WORD>(u,0x16,1000);put<WORD>(u,0x2a,WORD(cell));
};
{
 using namespace commandStaff;
 auto saveCourt=shu::published;
 int savedRuler=shu::field<WORD>(fac,16);
 int rulers2[]={945,521,553,599};
 CHECK(radius(79,79,4)==1&&radius(80,80,4)==2&&radius(90,90,4)==3&&radius(84,84,1)==3);
 for(int e=0;e<=100;++e){Totals tt{e*170*4,e*170*7,4,7};CHECK(tt.result(3).range==3+e/30&&tt.result(3).eff==e);}
 unsigned rng=1;auto random=[&](){rng=rng*1664525u+1013904223u;return (rng>>16)%101;};
 for(int realm=0;realm<4;++realm){
   int r=rulers2[realm];put<WORD>(fac,16,WORD(r));
   auto b=emptyCourt;b.ruler=r;b.unlock();
   for(auto& m:b.men)for(auto& v:m.stats)v=100;
   int h=generalAt(realm,0);CHECK(change(b,{7,r,0,h,ids[0]})&&designate(b,openRequest(b,h)));
   int idx=0,adminSeat=0,armySeat=0;
   for(auto k:headquarters::panel(5,realm).seats)if(k){
      CHECK(change(b,{7,r,0,k,ids[++idx]}));
      if(commandStaff::job(b,k).admin)adminSeat=k;else armySeat=k;
   }
   auto cp=make(b);auto power=cp.nominal();
   int ac=0;for(int i=0;i<cp.count;++i)ac+=cp.posts[i].admin;
   CHECK(ac==(realm==3?6:7)&&idx==cp.count&&power.eff==100&&power.range==6);
   pub(b);
   place(arena[1],ids[0],22000);place(arena[2],ids[36],22006);
   auto attack=[](P u){return wuEffects::attack<0>(100,u,nullptr,turn,1,6);};
   auto defense=[](P u){return wuDefense::calc<wuDefense::Battle>(100,u,nullptr,turn,1,6);};
   for(int wet:{0,2}){
     terrain[0x2c]=BYTE(wet);
     CHECK(attack(arena[1])==110&&defense(arena[1])==110);
     for(int d:{1,2,3,4,5,6,7,6,1}){
       place(arena[2],ids[36],22000+d);
       CHECK(attack(arena[2])==(d<=6?105:100)&&defense(arena[2])==attack(arena[2]));
     }
   }
   arena[2][16]=2;CHECK(attack(arena[2])==100);arena[2][16]=1;
   arena[1][16]=2;CHECK(defense(arena[2])==100);arena[1][16]=1;
   put<WORD>(arena[1],0x16,0);CHECK(attack(arena[1])==100&&attack(arena[2])==100);
   place(arena[1],ids[0],22000);
   auto state=player(0)[0xe6];player(0)[0xe6]=6;CHECK(defense(arena[2])==100);player(0)[0xe6]=state;
   auto corp=player(36)[0xe0];player(36)[0xe0]=3;CHECK(defense(arena[2])==100);player(36)[0xe0]=corp;
   place(arena[2],ids[36],65535);CHECK(attack(arena[2])==100);
   place(arena[2],ids[36],22002);
   auto replacement=b;int h2=generalAt(realm,1);
   CHECK(change(replacement,{7,r,0,h2,ids[33]})&&designate(replacement,openRequest(replacement,h2)));
   pub(replacement);CHECK(attack(arena[1])==100&&defense(arena[2])==100);
   place(arena[500],ids[33],22003);
   CHECK(attack(arena[500])==110&&defense(arena[1])==105);
   arena[500][16]=0;CHECK(attack(arena[1])==100);
   auto full=b;
   int outsider=generalAt(realm,12),other=generalAt(realm,13);
   const int fixed=b.office[adminSeat].who,army=b.office[armySeat].who;
   CHECK(change(b,{7,r,0,outsider,fixed}));
   CHECK(make(b).nominal().admin==(realm==3?91:92));
   CHECK(change(b,{7,r,0,other,army})&&make(b).nominal().military==(fullDual(b,armySeat)?100:100*(2*(idx-ac)-1)/(2*(idx-ac))));
   auto before=make(b).nominal();pub(b);
   CHECK(fabs(attack(arena[1])-(100+before.eff*.1))<.0001);
   for(auto& m:b.men)if(m.old&&m.id!=fixed&&m.id!=army&&m.id!=ids[0])for(auto& v:m.stats)v=25;
   auto req=planStaff(b,4,1);CHECK(staffCount(req)>0);
   auto stale=b;stale.date++;CHECK(!staffApply(stale,req));
   CHECK(staffApply(b,req)&&make(b).nominal().eff==before.eff&&b.office[h].who==ids[0]);
   CHECK(b.office[adminSeat].who==fixed&&b.office[armySeat].who==army&&b.get(fixed)->extra&&b.get(army)->extra);
   CHECK(!staffCount(planStaff(b,4,1)));
   // Independent 6! enumeration under a mixture of role groups.
   for(int pass=0;pass<10;++pass){
     auto tinyRoster=full;
     for(auto& m:tinyRoster.men)for(int& v:m.stats)v=15+random()%80;
     int kk[6]{},na=0,nm=0;
     for(int k:headquarters::panel(5,realm).seats)if(k){
       bool desk=commandStaff::job(tinyRoster,k).admin;
       if(desk?na<3:nm<3){kk[na+nm]=k;if(desk)na++;else nm++;}
       else tinyRoster.office[k].open=false;
     }
     optimal::Matcher matcher(tinyRoster,5);matcher.setup();CHECK(matcher.rows.size()==6&&matcher.pool.size()>=6);
     matcher.pool.resize(6);matcher.search();
     int index[]={0,1,2,3,4,5},best=-1;
     do{
       int d=0,m=0;
       for(int j=0;j<6;j++){
         auto role=commandStaff::job(tinyRoster,kk[j]);auto& man=*matcher.pool[index[j]];
         (role.admin?d:m)+=2*std::min(8500,role.fit(man));
       }
       best=std::max(best,std::min(6*d,3*(m+d)));
     }while(std::next_permutation(index,index+6));
     CHECK(matcher.best.value==best);
   }
   auto big=full;
   for(auto& m:big.men)for(int& v:m.stats)v=int(random());
   for(int i=0;i<500;++i){Man x{4100+i,0,800,99,true,L"후보"};for(auto& v:x.stats)v=int(random());big.men.push_back(x);}
   auto start=GetTickCount64();optimal::Matcher opt(big,5);Request request{};opt.plan(request);
   printf("PASS realm=%d full HQ 500 extra candidates %llu ms solves=%d\n",realm,GetTickCount64()-start,opt.calls);
   arena[1][16]=arena[2][16]=0;
 }
 // Shu strategic assignment, extra skill pinned, two-way exchange and no-op.
 auto b=emptyCourt;b.ruler=945;b.unlock();
 for(auto& m:b.men)for(int& v:m.stats)v=90;
 for(int t:{0,2})for(auto k:headquarters::panel(t,0).seats)if(k)CHECK(change(b,{7,945,0,k,ids[b.filled()]}));
 int pk=b.office[18].who;
 CHECK(change(b,{7,945,0,generalAt(0,0),pk}));
 for(auto& m:b.men)if(m.old==26)for(int& v:m.stats)v=25;
 auto x=planStaff(b,0,1);
 CHECK(staffCount(x)>0&&staffApply(b,x)&&b.office[18].who==pk&&b.get(pk)->extra&&b.office[29].who!=0);
 CHECK(headquarters::makeMarch(b).nominal()>=990);
 CHECK(!staffCount(planStaff(b,0,1)));
 put<WORD>(fac,16,WORD(savedRuler));pub(saveCourt);
 puts("PASS all 4 HQ 28800 permutations, dual pins, no-op, leader switch, release, live range, invalid tile, both surfaces and Shu optimization");
}
