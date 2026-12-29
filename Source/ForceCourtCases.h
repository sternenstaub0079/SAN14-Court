// Synthetic world, simultaneous human force and four AI courts. No game files.
{
 using namespace shu;
 namespace ai=courts;
 static BYTE realms[4][0x268]{},armies[4][0x80]{},troops[4][111][0x200]{};
 static const int kings[]={952,521,553,599};
 auto d=[&](int yy,int mm,int dd,scenario::Signal sig=scenario::Signal::none){
    put<WORD>(turn,0x34,WORD(yy));turn[0x36]=BYTE(mm);turn[0x37]=BYTE(dd);
    Context ctx{};session(ctx);int day=dateAt(ctx);cityRanks::observe(ctx,day,sig);ai::observe(ctx,day);
 };
 auto idAt=[](int w,int j){
    if(!j)return kings[w];
    if(!w&&j==1)return 440;
    if(w==1&&j==1)return 960;
    if(w==1&&j==2)return 559;
    if(w==2&&j==1)return int(wu::zhangZhao);
    return 3000+120*w+j;
 };
 auto of=[&](int w)->const ai::Council& {return ai::live->houses[10+w];};
 for(int w=0;w<4;w++){
    put<P>(dataWorld,0xdf30+(10+w)*8,realms[w]);put<WORD>(realms[w],16,WORD(kings[w]));realms[w][0x47]=1;
    put<P>(dataWorld,0xe0d0+(10+w)*8,armies[w]);armies[w][16]=10+w;put<WORD>(armies[w],0x12,kings[w]);
    for(int j=0;j<=110;j++){
       auto p=troops[w][j];const int id=idAt(w,j);
       put<P>(dataWorld,0x158+8*id,p);put<WORD>(p,16,WORD(id));wcscpy_s((wchar_t*)(p+0x12),7,L"모의");
       p[0xe0]=BYTE(10+w);p[0xe6]=j?4:1;p[0xe7]=12;p[0xe8]=85;put<short>(p,0x1be,short(5000+j));
       for(int k=0;k<5;k++)p[0xec+k]=BYTE(50+(j*7+k*23)%48);
    }
 }
 for(int j=0;j<46;j++)cities[j][0x30]=BYTE(j<6?1:10+(j-6)/10);
 bureau::postOf=samplePost;bureau::officeValue=[](P,int)->int{return 7;};
 commandLimit::online=1;headquarters::foodOnline=1;headquarters::policyOnline=1;
 courtCommand::nativePost=samplePost;courtCommand::nativeValue=sampleCapacity;
 put<WORD>(stockJob,0x34,6111);
 courtPriority::districtFor=[](P)->P{return nullptr;};
 courtPriority::ability=[](P,int,int){return 99;};
 courtPriority::capacity=sampleCapacity;courtPriority::nativeOffice=samplePost;
 courtPriority::merit=[](P){return 10;};courtPriority::priority=[](P){return 0;};
 courtPriority::filter=[](P,int){return 0;};courtPriority::score=[](P,int){return 10;};
 auto start=GetTickCount64();
 d(220,1,1,scenario::Signal::fresh);
 CHECK(ai::live&&ai::live->total==4&&ai::live->filled==400);
 #include "DirectoryCases.h"
 printf("PASS AI 4 concurrent courts, 440 candidates, 400 appointments, first planning %llu ms\n",GetTickCount64()-start);
 CHECK(of(0).book.office[chancellor].who==440);
 for(auto x:weiChiefs)CHECK(of(1).book.office[x.seat].who==x.person);
 CHECK(of(2).book.office[wu::marshal].who==wu::zhangZhao);
 CHECK(courtIncome::pay(player(0),140)==400&&bureau::stat(player(0),0)==0&&bureau::stat(player(0),1)==0);
 CHECK(bureau::stat(men[0],0)==7);
 for(int w=0;w<4;w++){
   const auto& h=of(w);const auto& b=h.book;
   CHECK(b.realm()==w&&b.tier==4&&b.hasHead()&&b.people()==b.total());
   CHECK(courtIncome::pay(troops[w][0],77)==77&&bureau::stat(troops[w][0],2)==7);
   for(auto& m:b.men){
      P p=live.people[m.id];CHECK(!m.extra&&p[0xe7]==12&&p[0xe8]==85);
      CHECK(S(listTitle::display(p))==b.label(m));
      const int g=m.old?band(w,m.old):0;
      CHECK(job(keyOf(p))==(g?job(single[w][m.old]):int(shu::listOrder::vacant))&&courtIncome::pay(p,140)==(g?220-20*g:10));
      if(m.old)CHECK(courtCommand::base(p)==commandLimit::bySeat(w,m.old));
      for(int k=0;k<5;k++){
         int value=0;
         CHECK(bureau::stat(p,k)==value);
      }
   }
   {
    std::vector<std::pair<unsigned,unsigned>> ordered;
    for(auto& m:b.men){
     uint32_t out[4]={};auto officer=live.people[m.id];
     CHECK(listTitle::sortValue(out,officer)==out&&out[0]==0&&out[2]>0&&out[2]<=6000);
     ordered.emplace_back(keyOf(officer),out[2]);
    }
    std::sort(ordered.begin(),ordered.end());
    for(size_t j=1;j<ordered.size();++j)CHECK(ordered[j-1].second<ordered[j].second);
   }
   const auto stockGrade=stockJob[0x37];
   for(const auto& m:b.men){
     P a=live.people[m.id];
     int x=m.old?band(w,m.old):11;
     CHECK(CourtCandidateFixture(stockJob,a,nullptr,0)==(x==11?0:21000-x*1000));
     CHECK(CourtCandidateFixture(stockJob,nullptr,a,1)==(x==11?0:21000-x*1000));
     auto post=courtPriority::row<0>(a);
     for(const auto& o:b.men){
       P c=live.people[o.id];int y=o.old?band(w,o.old):11;
       CHECK(courtPriority::row<1>(c)[0x37]==y&&post[0x37]==x&&stockJob[0x37]==stockGrade);
       const int expect=x!=y?x<y:m.id<o.id;
       BYTE lhs[0x20]{},rhs[0x20]{};put<WORD>(lhs,0x12,m.id);put<WORD>(rhs,0x12,o.id);
       CHECK(courtPriority::units(nullptr,lhs,rhs)==expect);
       CHECK(courtPriority::ranked(nullptr,a,c)==expect&&courtPriority::filtered(nullptr,a,c)==expect);
     }
   }
   CHECK(courtPriority::key(stockJob,troops[w][0])==6111);
   CHECK(secretariat::policy(realms[w],0)==55);
   unit[0x26]=2;councilTest::unitForce=realms[w];councilTest::bill=1000;
   CHECK(courtIncome::issue(armies[w])==28);
   const int head=h.staff[5].id[0];CHECK(head!=0);
   put<WORD>(unit,0x12,head);CHECK(secretariat::food(unit,1)==950);
   bureau::depart(unit,70);CHECK(unit[0x1a]==(w==3?75:70));
   CHECK(w?h.march.nominal()==0:h.march.nominal()>0);
   terrain[0x2c]=0;
   for(int j:{0,1,110}){
      put<WORD>(unit,0x12,idAt(w,j));
      for(BYTE type:{1,2}){
         unit[0x10]=type;
         CHECK(CourtMarchFixture(unit,10000.f)==10000.f+(type==2?h.march.truck():h.march.nominal()));
      }
   }
   unit[0x10]=1;put<WORD>(unit,0x12,head);
   {
      auto pc=h.command.nominal();
      CHECK(pc.eff>0&&pc.range>0&&h.command.chief==head);
      BYTE* a=arena[1];BYTE* b2=arena[2];
      place(a,head,22000);place(b2,idAt(w,0),22001);
      CHECK(fabs(wuEffects::attack<1>(100,a,nullptr,turn,1,6)-(100+pc.eff/10.))<.0001);
      CHECK(fabs(wuDefense::calc<wuDefense::Panel>(100,b2,nullptr,turn,1,6)-(100+pc.eff/20.))<.0001);
      place(a,head,22010);
      CHECK(wuDefense::calc<wuDefense::Panel>(100,b2,nullptr,turn,1,6)==100.f);
      a[0x10]=b2[0x10]=0;
   }
   for(int wet:{0,2}){
      terrain[0x2c]=BYTE(wet);
      if(w==2){
        const auto expected=headquarters::council(b);
        CHECK(CourtMarchFixture(unit,10000.f)==10000.f+(wet?expected.bonus(2000):0));
      }
      CHECK(wuEffects::attack<0>(100,unit,nullptr,turn,1,6)==100.f);
      CHECK(wuDefense::calc<wuDefense::Battle>(100,unit,nullptr,turn,1,6)==100.f);
      if(!w){
         put<WORD>(unit,0x12,h.staff[0].id[0]);
         CHECK(wuDefense::calc<wuDefense::Battle>(100,unit,nullptr,turn,1,6)==100.f);
         put<WORD>(unit,0x12,head);
      }
   }
   P p=live.people[head];p[0x161]=1;int target=0;
   CHECK(wuEffects::heal(p,target)==(w==2?(headquarters::council(b).bonus(1000)+50)/100:0));
   BYTE area[0x100]{};area[0x78]=BYTE(10+w);put<WORD>(area,0x36,head);
   CHECK(hanAbsence::apply(area,p,200,2,0)==(w==3?150:w==0?100+(h.march.nominal()+50)/100:100));
   CHECK(hanAbsence::apply(area,p,200,2,1)==(w==3?150:w==0?100+(h.march.nominal()+50)/100:100));
   area[0x78]=7;CHECK(hanAbsence::apply(area,p,200,2,1)==100);
   CHECK(courtIncome::home(realms[w],turn,p)==(w==1?125:100));
   CHECK(courtIncome::forecast(realms[w],turn,p,10,0)==(w==1?250:200));
   CHECK(courtIncome::home(fac,turn,p)==100);
   p[0xe0]=1;
   CHECK(courtIncome::pay(p,73)==73&&keyOf(p)==12&&bureau::stat(p,0)==7&&courtCommand::base(p)==6111);
   p[0xe0]=10+w;
 }
 puts("PASS 48400 paired priority checks including ties, 880 left/right candidate terms, native rows unchanged");
 puts("PASS human + AI 440 pay/title/sort, 400 caps, 2200 stats, 4x orders, food, policy, attack, defense, healing, absence, spy, morale and transfers");
 auto initial=snapshot(of(3).book);
 int removed=initial.posts[of(3).book.head];P prisoner=live.people[removed];prisoner[0xe6]=6;
 CHECK(courtIncome::pay(prisoner,72)==72&&bureau::stat(prisoner,0)==7);
 d(220,1,11);
 CHECK(of(3).book.filled()==100);
 for(int k=1;k<=N;k++)if(initial.posts[k]&&initial.posts[k]!=removed)CHECK(of(3).book.office[k].who==initial.posts[k]);
 const auto before=snapshot(of(3).book);
 prisoner[0xe6]=4;memset(prisoner+0xec,100,5);
 d(220,3,21);
 CHECK(of(3).book.get(removed)->idle());
 for(int k=1;k<=N;k++)CHECK(of(3).book.office[k].who==before.posts[k]);
 d(220,4,1);
 CHECK(!of(3).book.get(removed)->idle());
 CHECK(ai::season(2200101)==ai::season(2200321)&&ai::season(2200401)+1==ai::season(2200701)&&
     ai::season(2201001)+1==ai::season(2210101));
 realms[3][0x47]=8;
 d(220,1,1,scenario::Signal::fresh);
 CHECK(of(3).book.tier==1&&of(3).book.filled()==of(3).book.capacity());
 auto low=snapshot(of(3).book);
 d(220,1,11);
 CHECK(of(3).book.tier==3&&of(3).book.hasHead()&&of(3).book.filled()==of(3).book.capacity());
 for(int k=1;k<=N;k++)if(low.posts[k])CHECK(of(3).book.office[k].who==low.posts[k]);
 auto marker=ai::live;
 d(220,1,11);CHECK(marker==ai::live);
 ai::publish(nullptr);
 CHECK(courtIncome::pay(prisoner,140)==140&&courtIncome::pay(player(0),10)==400);
 d(220,8,1,scenario::Signal::load);CHECK(of(3).book.tier==3&&ai::live->total==4);
 ai::publish(nullptr);
 #include "AccessionCases.h"
 puts("PASS AI first day, same-day reuse, promotion, vacancies, prisoners, seasonal reassignment, player isolation, load and reset");
}
