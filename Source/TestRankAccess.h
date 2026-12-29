#pragma once
namespace titleTest {
static BYTE rows[13][0xc0]{};
static int shownNation=-1,visits=0,commandCalls=0,released=0;
static bool accept=false;
static P relay(const void* site,const void* dest){
 if(!site||!dest)return nullptr;
 return baseImage+0x270000+(uintptr_t(site)%257)*16;
}
static void rollback(void*){++released;}
static int install(const char* name,const S14_Hook* h,S14_U32 n){
 bool list=strcmp(name,"SAN14CE.CourtView.RankAccess")!=0;
 if(!accept||n!=(list?(!strcmp(name,"SAN14CE.CourtView.RankLabel")?7:1):9))return 0;
 for(unsigned i=0;i<n;i++){
   int off=list?0:rankAccess::sites[i].offset;
   if(h[i].length>16||memcmp(h[i].target,h[i].expected,h[i].length)||h[i].replacement[off]!=0xe8)return 0;
   int32_t delta;memcpy(&delta,h[i].replacement+off+1,4);
   if(h[i].target+off+5+delta!=relay(h[i].target+off,baseImage))return 0;
 }
 for(unsigned i=0;i<n;i++)memcpy(h[i].target,h[i].replacement,h[i].length);
 return 1;
}
static int __fastcall command(P f,int r){
 if(f!=fac||r<1||r>9)return 0;
 turn[0x165d]=rows[r][0xb3];++commandCalls;return 1;
}
static int bind(const char*,unsigned s,unsigned e,void* target,void** original,unsigned flags){
 if(s!=0x14b10d0||e!=0x8da060||flags!=r43::refuseForeign||target!=(void*)&rankList::display)return 0;
 *original=baseImage+e;return 913;
}
static int accepted(int k){return k==913?1:0;}
static uintptr_t __fastcall draw(P,P* args){
 ++visits;
 if(shownNation<0)return args[1]==baseImage+rankList::groups&&args[2]==baseImage+rankList::table;
 auto f=(rankList::Column*)args[2];
 
 if(args[1]!=(P)rankList::pages||f!=rankList::fields[shownNation]||f[16].heading!=-1)return 0;
 static const int opened[4][5]={{8,32,51,83,100},{8,32,52,95,100},{8,32,50,83,100},{8,32,53,97,100}};
 const wchar_t* names[]={L"작위 없음",L"후",L"공",L"왕",L"황제"};
 for(int t=4;t>=0;t--){
   auto p=rows[rankAccess::byTier[t]];
   if(wcscmp(f[0].text(p),names[t])||_wtoi(f[15].text(p))!=opened[shownNation][t]||!*f[7].text(p))return 0;
   if(t==3&&!wcsstr(f[7].text(p),L"칭제"))return 0;
   if((t>=2)!=bool(wcsstr(f[15].text(p),L"개부")))return 0;
   if(t==1&&!wcsstr(f[7].text(p),L"포위점령"))return 0;
   if(t==2&&!wcsstr(f[7].text(p),L"출정"))return 0;
   if(t==4&&!wcsstr(f[7].text(p),L"1,000,000"))return 0;
   if(t>0&&t<4&&!wcsstr(f[7].text(p),std::to_wstring(titles::threshold[t]).c_str()))return 0;
 }
 return 1;
}
static int redraws=0;
static BYTE __fastcall styleOf(P f){return (rows[rankAccess::id<4>(f)][0xb2]&8)?3:2;}
static int __fastcall idleState(P,const char*){return 0;}
static void __fastcall updateRibbon(P){
 if(rankHud::changed(nullptr,nullptr)){++redraws;baseImage[0x27d72bc]=styleOf(fac);}
}
static const wchar_t* printed=nullptr;
static int printedId=0;
static void __fastcall printTitle(P,int id,const wchar_t* text,int){printed=text;printedId=id;}
static const wchar_t* __fastcall oldTitle(P f){return reinterpret_cast<const wchar_t*>(rows[f[0x47]]+16);}
static int bindTitle(const char*,unsigned s,unsigned e,void* target,void** old,unsigned flags){
 if(s!=0x1a3a8b8||e!=0x3636b0||flags!=r43::refuseForeign||target!=(void*)&rankLabel::column)return 0;
 *old=baseImage+e;return 913;
}
static int testCityRanks(){
 using shu::scenario::Signal;
 using namespace rankAccess;
 const WORD initialKing=shu::field<WORD>(fac,16),yr=shu::field<WORD>(turn,0x34);
 const int day=turn[0x37],rank=fac[0x47],cmd=turn[0x165d];
 put<WORD>(turn,0x34,208);put<WORD>(fac,16,599);
 BYTE ai[0x270]{},second[0x30]{};put<WORD>(ai,16,521);put(dataWorld,0xdf30+8*8,ai);
 second[16]=8;put(dataWorld,0xe0d0+8*4,second);
 auto allocate=[](int own,int other){
   countCities(own);
   for(int i=own;i<46;i++)cities[i][0x30]=BYTE(i<own+other?3+i%2:0);
 };
 auto scan=[](int d,Signal event){
   turn[0x37]=BYTE(d);shu::Context c{};
   if(!shu::session(c,false))return false;
   if(event!=Signal::none)shu::cityRanks::reset();
   shu::cityRanks::observe(c,shu::dateAt(c),event);
   return true;
 };
 Promotion message{};
 int n=0;
 for(int raw=0;raw<=12;raw++)for(int own:{1,2,3,5,6,9,10,20}){
   const int other=21-own;
   fac[0x47]=ai[0x47]=BYTE(raw);allocate(own,other);
   CHECK(scan(1,Signal::fresh)&&scan(1,Signal::none));
   const int opening=raw>=4&&raw<=8?4:raw;
   CHECK(mapped(ai,9)==opening&&mapped(fac,0)==opening&&!shu::takePromotion(message));
   auto expect=[&](int k){
      if(raw<1||raw>9)return raw;
      const int native=raw==9?0:raw>3?1:5-raw;
      return byTier[std::max(native,k>=10?3:k>=6?2:k>=3?1:0)];
   };
   turn[0x37]=11;CHECK(mapped(ai,9)==expect(other)); // before the strategy callback
   CHECK(scan(11,Signal::none)&&scan(11,Signal::none));
   for(P force:{P(fac),P(ai)}){
      int expected=expect(force==fac?own:other);
      for(int path=0;path<10;path++)CHECK(mapped(force,path)==expected);
      CHECK(!wcscmp(rankLabel::column(force),(expected==4?L"후":(wchar_t*)(rows[expected]+16))));
      CHECK(!wcscmp(rankLabel::display(force),rankLabel::column(force)));
      CHECK(research<9>(force)==rows[expected]&&diplomacy<3>(dataWorld,force)==rows[expected]);
      CHECK(force[0x47]==raw);++n;
   }
   if(raw>=1&&raw<=9){
      turn[0x165d]=0xff;nextRead=0;syncCommand();CHECK(turn[0x165d]==rows[expect(own)][0xb3]);
   }
   const bool promoted=expect(own)!=opening;
   CHECK(shu::takePromotion(message)==promoted);
   if(promoted)CHECK(message.ruler==599&&message.general&&message.cities==own&&message.after==tierFor(expect(own))&&message.sentence().find(L"승작했습니다")!=S::npos);
   CHECK(!shu::takePromotion(message));
 }
 fac[0x47]=8;ai[0x47]=7;allocate(6,10);CHECK(scan(1,Signal::load));
 CHECK(id<4>(fac)==3&&id<4>(ai)==2&&!shu::takePromotion(message));
 CHECK(styleOf(fac)==3);allocate(2,5);CHECK(scan(11,Signal::none)&&id<4>(fac)==4&&styleOf(fac)==2&&id<4>(ai)==4);
 allocate(10,6);CHECK(scan(21,Signal::none)&&id<4>(fac)==2&&id<4>(ai)==3);
 CHECK(shu::takePromotion(message)&&message.sentence()==L"군주가 후에서 왕으로 승작했습니다."&&!shu::takePromotion(message));
 CHECK(scan(1,Signal::fresh)&&id<4>(fac)==4&&id<4>(ai)==4);
 CHECK(titles::configure(4,8,12)&&scan(11,Signal::none)&&id<4>(fac)==3&&id<4>(ai)==4);
 CHECK(shu::takePromotion(message)&&!shu::takePromotion(message)&&titles::configure(3,6,10));
 put<WORD>(fac,16,952);allocate(1,12);CHECK(scan(1,Signal::fresh)&&scan(11,Signal::none));
 CHECK(id<4>(fac)==4&&id<4>(ai)==2&&!shu::takePromotion(message));
 put<WORD>(ai,16,0);CHECK(mapped(ai,9)==7);
 shu::cityRanks::reset();put<P>(dataWorld,0xdf30+8*8,nullptr);put<P>(dataWorld,0xe0d0+8*4,nullptr);
 put<WORD>(turn,0x34,yr);turn[0x37]=BYTE(day);put<WORD>(fac,16,initialKing);fac[0x47]=BYTE(rank);
 countCities(46);commandCalls=0;turn[0x165d]=BYTE(cmd);nextRead=0;
 printf("PASS %d city-rank cases, 208 opening, AI before refresh, player and AI, 2 corps each, reload, changing cities, thresholds, notices.\n",n);
 return 0;
}


static int testOtherForces(){
 using namespace rankLabel;
 memcpy(baseImage+getter,start,sizeof start);memcpy(baseImage+0x522549,control44,sizeof control44);
 memcpy(baseImage+0x61df49,control20,sizeof control20);
 for(auto& p:rankLabel::points){
    baseImage[p.at]=0xe8;put<int32_t>(baseImage,p.at+1,int32_t(p.fn)-int32_t(p.at+5));
 }
 for(auto& p:rankLabel::points){baseImage[p.at]^=1;CHECK(!rankLabel::install()&&!hooked);baseImage[p.at]^=1;}
 CHECK(rankLabel::install()&&hooked);
 put<int>(baseImage,forceColumn-24,2);put<int>(baseImage,forceColumn+0x30,0x21b);
 put(baseImage,forceColumn,baseImage+getter);put(baseImage,forceColumn+0x10,baseImage+0x350420);
 rankLabel::attach(bindTitle);rankLabel::activate(accepted);CHECK(columnReady);
 oldColumn=stock=oldTitle;putText=printTitle;
 const wchar_t* rawNames[]={L"무효",L"황제",L"왕",L"공",L"대사마",L"대장군",L"중랑장",L"주목",L"주자사",L"없음",L"천공장군",L"후작",L"제독"};
 for(int raw=0;raw<13;++raw)wcscpy_s((wchar_t*)(rows[raw]+16),13,rawNames[raw]);
 const auto former=fac[0x47];const WORD king=shu::field<WORD>(fac,16);
 BYTE ai[0x270]{};put<WORD>(ai,16,521);put(dataWorld,0xdf30+8*3,ai);
 put<WORD>(fac,16,599);countCities(46);CHECK(supported(599)&&nation(599)==3);
 P args[]={nullptr,baseImage+rankList::groups,baseImage+rankList::table};
 int cases=0;
 for(int raw=0;raw<=12;raw++){
    fac[0x47]=BYTE(raw);ai[0x47]=BYTE(raw);
    const bool lower=raw>=4&&raw<=8;
    const int mapped=lower?4:raw;
    const wchar_t* expected=lower?L"후":rawNames[raw];
    for(P force:{P(fac),P(ai)}){
       CHECK(!wcscmp(display(force),expected)&&!wcscmp(column(force),expected));
       for(int path=0;path<=9;path++)CHECK(rankAccess::mapped(force,path)==mapped);
       CHECK(rankAccess::research<9>(force)==rows[mapped]&&rankAccess::research<6>(force)==rows[mapped]);
       CHECK(rankAccess::diplomacy<2>(dataWorld,force)==rows[mapped]&&rankAccess::diplomacy<3>(dataWorld,force)==rows[mapped]);
       CHECK(rankAccess::id<0>(force)==mapped&&rankAccess::id<1>(force)==mapped&&rankAccess::id<4>(force)==mapped);
       if(lower)CHECK(rows[mapped][0xb2]==7&&!(rows[mapped][0xb2]&8));
       CHECK(force[0x47]==raw&&wcscmp(oldTitle(force),rawNames[raw])==0);
       ++cases;
    }
    scene<0x20>(nullptr,0x20,oldTitle(fac),1);CHECK(printedId==0x20&&!wcscmp(printed,expected));
    scene<0x44>(nullptr,0x44,oldTitle(fac),1);CHECK(printedId==0x44&&!wcscmp(printed,expected));
    scene<0x20>(nullptr,0x44,oldTitle(fac),1);CHECK(printed==oldTitle(fac));
    scene<0x44>(nullptr,0x44,L"대장군",1);CHECK(!wcscmp(printed,L"대장군"));
    if(raw>=1&&raw<=9){
       shownNation=2;CHECK(rankList::group()==2);
       int n=0;for(int j=1;j<=12;j++)n+=rankList::include(rows[j]);
       CHECK(n==5&&rankList::display(baseImage,args)&&args[1]==baseImage+rankList::groups&&args[2]==baseImage+rankList::table);
    }else CHECK(rankList::group()==-1);
    if(lower){
       turn[0x165d]=0;rankAccess::nextRead=0;rankAccess::syncCommand();CHECK(turn[0x165d]==3);
       ready=0;CHECK(!wcscmp(display(ai),rawNames[raw])&&rankAccess::mapped(fac,0)==raw);ready=1;
    }
 }
 put<WORD>(fac,16,952);fac[0x47]=8;ai[0x47]=6;
 CHECK(!wcscmp(display(fac),L"왕")&&!wcscmp(column(ai),L"후"));
 CHECK(rankAccess::research<9>(ai)==rows[4]);
 fac[0x47]=9;countCities(3);CHECK(!wcscmp(display(fac),L"후")&&fac[0x47]==9);
 countCities(1);CHECK(!wcscmp(display(fac),L"없음"));countCities(46);
 put<WORD>(ai,16,0);CHECK(rankAccess::mapped(ai,9)==6);
 put<P>(dataWorld,0xdf30+8*3,nullptr);put<WORD>(fac,16,king);fac[0x47]=former;
 CHECK(testCityRanks()==0);commandCalls=0;turn[0x165d]=0;rankAccess::nextRead=0;hooked=columnReady=0;
 printf("PASS %d player and AI rank cases, both scenario controls, names, permissions, special ranks, no changed office or force IDs.\n",cases);
 return 0;
}

static int run(S14_CoreAPI& core){
 const auto prev=core;
 core.MakeRelay=relay;core.FreeRelay=rollback;core.InstallHooks=install;
 static const BYTE flags[]={0,15,15,15,7,7,1,0,0,0,15,15,15};
 static const BYTE units[]={0,5,4,4,3,2,2,1,0,0,5,5,5};
 for(int i=0;i<13;i++){
    rows[i][0xb2]=flags[i];rows[i][0xb3]=units[i];put(dataWorld,0x78490+i*8,rows[i]);
 }
 using namespace rankAccess;
 for(auto& site:sites)memcpy(baseImage+site.at,site.stock,site.len);
 memcpy(baseImage+0x2f0500,setEntry,sizeof setEntry);
 for(auto& site:sites){baseImage[site.at]^=1;CHECK(!rankAccess::install()&&!connected);baseImage[site.at]^=1;}
 CHECK(!rankAccess::install()&&released==9&&!connected);
 accept=true;CHECK(rankAccess::install()&&connected);commandSet=command;
 {
  using namespace rankList;
  memcpy(baseImage+filterSite-6,rowBefore,sizeof rowBefore);memcpy(baseImage+filterSite,rowCall,5);
  memcpy(baseImage+filterSite+5,rowAfter,sizeof rowAfter);memcpy(baseImage+0x8b89df,dialogCall,sizeof dialogCall);
  baseImage[filterSite]^=1;CHECK(!route());baseImage[filterSite]^=1;
  CHECK(route()&&!online);
  auto f=(Column*)(baseImage+table);
  int widths[]={160,90,76,76,76,76,76,1140,160,132,132,132,76,188,132,-1};
  for(int j=0;j<16;j++){f[j].number=j;f[j].width=widths[j];}
  f[0].text=(Render)(baseImage+0x363720);f[7].text=(Render)(baseImage+0x364190);f[7].heading=0x3c9;f[15].heading=-1;
  auto tabs=(rankList::Tab*)(baseImage+groups);
  tabs[0].name=0x2dc;tabs[1].name=0x3ca;tabs[2].name=0x3c9;tabs[3].name=-1;
  CHECK(!prepare());
  put(baseImage,slot,baseImage+renderer);
  CHECK(titles::configure(2,5,12)&&prepare()&&rule[3].find(L"12곳")!=S::npos);
  CHECK(titles::configure(3,6,10));
  rankList::attach(bind);rankList::activate(accepted);CHECK(online&&ticket==913);original=draw;
  ready=1;
  P args[]={nullptr,baseImage+groups,baseImage+table};
  for(int king:{952,945,521,526,599,553,987}){
    put<WORD>(fac,16,king);fac[0x47]=king==599?0:1;shownNation=king==599?-1:king==987?2:king==553?3:king>900?0:1;
    int n=0;
    for(int j=1;j<13;j++)if(include(rows[j])){if(shownNation>=0)CHECK(n<5&&j==byTier[4-n]);++n;}
    CHECK(n==(shownNation<0?12:5));
    CHECK(display(baseImage,args)==1&&args[1]==baseImage+groups&&args[2]==baseImage+table);
  }
  fac[0x47]=0;CHECK(visits==7&&f[7].heading==0x3c9&&f[15].width==-1);
  puts("PASS native dialog, three pages, five ordered rows, four nations, dynamic conditions, full table restored.");
 }
 CHECK(testOtherForces()==0);
 int total=0;BYTE other[0x270]{};other[0x47]=7;
 for(int king:{952,521})for(int raw=1;raw<=9;++raw)for(int n=1;n<=46;n++){
   put<WORD>(fac,16,king);fac[0x47]=BYTE(raw);countCities(n);
   int t=std::max(raw==1?4:raw==2?3:raw==3?2:raw<9?1:0,n>=10?3:n>=6?2:n>=3?1:0);
   int expected=byTier[t];CHECK(id<0>(fac)==expected&&id<1>(fac)==expected&&id<4>(fac)==expected);
   CHECK(diplomacy<2>(dataWorld,fac)==rows[expected]&&diplomacy<3>(dataWorld,fac)==rows[expected]);
   CHECK(id<5>(fac)==expected&&research<6>(fac)==rows[expected]&&research<7>(fac)==rows[expected]);
   CHECK((rows[expected][0xb2]&15)==allowed(t)&&fac[0x47]==raw);
   CHECK(id<0>(other)==7&&diplomacy<2>(dataWorld,other)==rows[7]&&research<6>(other)==rows[7]);++total;
 }
 countCities(3);fac[0x47]=9;put<WORD>(fac,16,952);
 shu::Context ctx{};CHECK(shu::session(ctx));
 shu::StatusSample sample{dataWorld,turn,fac,7,952,shu::dateAt(ctx),3,9};shu::publishAccess(sample,0,false);
 nextRead=0;syncCommand();CHECK(turn[0x165d]==3&&commandCalls==1);
 CHECK((diplomacy<2>(dataWorld,fac)[0xb2]&4)&&(diplomacy<3>(dataWorld,fac)[0xb2]&2));
 CHECK((rows[id<0>(fac)][0xb2]&1)&&!(rows[id<4>(fac)][0xb2]&8));
 {
  using namespace rankHud;
  memcpy(baseImage+0x4529a0,parent,sizeof parent);memcpy(baseImage+0x4529e3,rankHud::test,sizeof rankHud::test);
  memcpy(baseImage+0x452a14,styleCall,sizeof styleCall);
  CHECK(rankHud::attach());rankHud::original=idleState;rebuild=updateRibbon;style=styleOf;
  BYTE frame[0x490]{},bar[0x100]{},layout[0x1a8]{};
  put<int>(frame,0x470,1);put(frame,0x478,bar);put(bar,0,baseImage+0x13d9778);
  put(bar,0x98,layout);put(layout,0,baseImage+0x1478258);
  baseImage[0x27d72bc]=3;put<int>(bar,0x90,13);
  auto redraw=[&](){rankHud::after=0;rankHud::sync(frame);};
  redraw();CHECK(redraws==0);put<int>(bar,0x90,-1);
  redraw();CHECK(redraws==1&&baseImage[0x27d72bc]==2&&!changed(nullptr,nullptr));
  redraw();CHECK(redraws==1);
  countCities(6);redraw();CHECK(redraws==2&&baseImage[0x27d72bc]==3);
  countCities(3);redraw();CHECK(redraws==3&&baseImage[0x27d72bc]==2);
  rankHud::online=0;puts("PASS expedition HUD refresh, busy menu, unchanged rank, promotion and demotion.");
 }
 countCities(6);CHECK(rows[id<4>(fac)][0xb2]&8);nextRead=0;syncCommand();CHECK(turn[0x165d]==4);
 countCities(1);CHECK(id<0>(fac)==9);shu::publishAccess(sample,1,false);CHECK(id<0>(fac)==4);
 shu::publishAccess(sample,1,true);CHECK(id<0>(fac)==1);nextRead=0;syncCommand();CHECK(turn[0x165d]==5);
 put<WORD>(fac,16,599);CHECK(id<0>(fac)==9);nextRead=0;syncCommand();CHECK(commandCalls==3);
 shu::publishAccess({},0,false);turn[0x165d]=0;ready=0;connected=rankList::online=0;
 put<WORD>(fac,16,0);fac[0x47]=0;core=prev;
 printf("PASS %d title gates, native rank preserved, marquis 7, duke 15, succession isolation, command limits and decline.\n",total);
 return 0;
}
}




