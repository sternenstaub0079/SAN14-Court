#define COURT_FIXTURE
#include "View.cpp"
#define CHECK(x) do{ if(!(x)){printf("FAIL %d %s\n",__LINE__,#x);return 1;} }while(0)
using shu::P;
extern "C" int CourtCandidateFixture(P,P,P,int);
static BYTE baseImage[0x27D8000], dataWorld[0x88000], turn[0x1800], fac[0x268], men[80][0x200], cities[46][0x168], corps[3][0x30];
static int limits(S14_Limits* l){l->officer_max=6001;l->person_table=0x158;return 1;}
static int readable(const void*,uintptr_t){return 1;}
template<class T> static void put(P p,int off,T n){memcpy(p+off,&n,sizeof n);}
static void soldier(int idx,int id,int army,int status,short merit,const wchar_t* n){
 P p=men[idx];put(dataWorld,0x158+8*id,p);put<WORD>(p,16,id);wcscpy_s((wchar_t*)(p+0x12),7,n);p[0xe0]=army;put<WORD>(p,0xe2,1);p[0xe6]=status;put(p,0x1be,merit);put<WORD>(p,0x1c0,17);
}
static void countCities(int count){for(int j=0;j<46;j++){cities[j][0x30]=j<count?1+j%2:3;cities[j][0x31]=0xfd;put(dataWorld,0xdd38+(j+1)*8,cities[j]);}}
static BYTE strategy[0x500]{},hud[0x100]{};
static int __fastcall originalScene(void*,P){return 43;}
static int __cdecl goodScene(int){return 1;}
static int __cdecl badScene(int id){return id==4?3:1;}
static int countNext=0;
static void* received[4]{};
static void __fastcall dummyNative(void*,void*,void*,void*){}
static void __fastcall dummyTalent(void* a,void* b,void* c,void* d){
 ++countNext;received[0]=a;received[1]=b;received[2]=c;received[3]=d;
}
static unsigned char details[0x200]{};
static int writtenCell=0,drawOrder=0;
static S shownOffice;
static uintptr_t __fastcall upstreamDetail(P view,P person,uintptr_t a,uintptr_t b){
 put<P>(view,0x178,person);
 drawOrder=a==9&&b==43?1:0;writtenCell=0;shownOffice=L"정동장군";return 0x143;
}
static void __fastcall detailText(P page,int cell,const wchar_t* name,int flag){
 if(drawOrder==1&&page==details+0x130&&flag==1){drawOrder=2;shownOffice=name;writtenCell=cell;}
}
static const wchar_t* __fastcall defaultColumn(P){return L"정동장군";}
static uint32_t* __fastcall defaultValue(uint32_t* out,P p){
 out[0]=0;out[2]=p[0xe7];return out;
}
static int __cdecl bindColumn(const char* name,uint32_t slot,uint32_t native,void* cb,void** prev,uint32_t flags){
 if(!strcmp(name,"HanCourtListSort")&&slot==0x1A2F038&&native==0x34FB90&&
    cb==(void*)&listTitle::sortValue&&flags==r43::refuseForeign){*prev=baseImage+native;return 102;}
 if(strcmp(name,"HanCourtListTitle")||slot!=0x1A2F028||native!=0x362FA0||
    cb!=(void*)&listTitle::display||flags!=r43::refuseForeign)return -1;
 *prev=baseImage+native;return 101;
}
static BYTE stockJob[0x58]{},emptyJob[0x58]{};
static P __fastcall samplePost(P){return stockJob;}
static int __fastcall sampleCapacity(P job){return shu::field<WORD>(job,0x34);}
static int returned=0;
static bool approval=false;
static BYTE* sampleRelay(const void* at,const void* to){
 return at==baseImage+courtCommand::site+3&&to==(const void*)&courtCommand::base?baseImage+0x310000:nullptr;
}
static void discardRelay(void* stub){if(stub==baseImage+0x310000)++returned;}
static int sampleInstall(const char*,const S14_Hook* h,S14_U32 count){
 using namespace courtCommand;
 if(!approval||count!=1||h->target!=baseImage+site||h->length!=12||memcmp(h->target,h->expected,h->length))return 0;
 const auto v=h->replacement;int32_t delta{};memcpy(&delta,v+4,4);
 if(v[0]!=0x48||v[1]!=0x8b||v[2]!=0xcd||v[3]!=0xe8||h->target+8+delta!=baseImage+0x310000||
    v[8]!=0xeb||site+10+v[9]!=0x2b4d44)return 0;
 memcpy(h->target,v,h->length);return 1;
}
static int bonusCalls=0,clampCalls=0,granted=0;
static int __fastcall fixtureValue(P p,int k){++bonusCalls;return p==stockJob?2+k:-100;}
static void __fastcall fixtureMorale(P unit,int n){++clampCalls;granted=n;unit[0x1a]=BYTE(std::min(100,n));}
static BYTE* bureauRelay(const void* at,const void* to){
 if(at==baseImage+bureau::statSite+3&&to==(const void*)&bureau::stat)return baseImage+0x300010;
 if(at==baseImage+bureau::outSite&&to==(const void*)&bureau::depart)return baseImage+0x300020;
 return nullptr;
}
static int freed=0;
static void bureauFree(void* p){if(p==baseImage+0x300010||p==baseImage+0x300020)++freed;}
static int bureauInstall(const char* name,const S14_Hook* h,S14_U32 n){
 if(!approval||n!=2||strcmp(name,"SAN14CE.CourtView.Bureau"))return 0;
 if(h[0].length!=8||h[1].length!=5||h[0].replacement[0]!=0x48||h[0].replacement[1]!=0x8b||h[0].replacement[2]!=0xcb)return 0;
 for(int i=0;i<2;i++){
   auto len=h[i].length;
   if(h[i].replacement[len-5]!=0xe8||memcmp(h[i].target,h[i].expected,len))return 0;
   int32_t d{};memcpy(&d,h[i].replacement+len-4,4);
   if(h[i].target+len+d!=baseImage+0x300010+i*16)return 0;
 }
 for(int i=0;i<2;i++)memcpy(h[i].target,h[i].replacement,h[i].length);
 return 1;
}

// Exercise the production cap callbacks against the CE calculation model.
// Model the sequence confirmed in the active Korean CE build: unit store, unit
// read in combat, current cap and new cap on changes, force-only cap for return.
namespace trial {
enum Rule {stock, writeOnly, readOnly, both};
int base=100;
int __fastcall native(P){return base;}
Rule mode=stock;
int cap(P u,bool storing){
    const bool plus=mode==both||(storing?mode==writeOnly:mode==readOnly);
    if(!plus)return native(u);
    if(storing)return bureauCap::effective<bureauCap::Store>(u);
    return bureauCap::effective<bureauCap::Change>(u);
}
void __fastcall save(P u,int value){u[0x1a]=BYTE(std::clamp(value,0,cap(u,true)));}
int combat(P u){
 return std::min(int(u[0x1a]),mode==both||mode==readOnly?bureauCap::effective<bureauCap::Combat>(u):native(u));
}
int adjust(P u,int delta){
    int previous=std::min(int(u[0x1a]),cap(u,false));
    int updated=std::clamp(previous+delta,0,cap(u,false));
    save(u,updated);return u[0x1a];
}
int city(P u,int start,bool reuseUnitCap){
    int incoming=reuseUnitCap?combat(u):std::min(int(u[0x1a]),base);
    int x=int(std::round((incoming*5000+start*5000)/10000.0));
    return std::min(base,x);
}
}

namespace capFixture{
int returned=0;
P relay(const void* where,const void* to){
   using namespace bureauCap;
   Getter cb[]={effective<Store>,effective<Change>,effective<Combat>,effective<Panel>};
   for(int i=0;i<count;i++)if(where==baseImage+bureauCap::points[i].site&&to==(const void*)cb[bureauCap::points[i].path])
      return baseImage+0x320000+i*16;
   return nullptr;
}
void release(void*){++returned;}
int install(const char* mod,const S14_Hook* a,S14_U32 n){
   using namespace bureauCap;
   if(!approval||n!=10||strcmp(mod,"SAN14CE.CourtView.MoraleCap"))return 0;
   for(int i=0;i<count;i++){
     auto& h=a[i];int32_t d{};memcpy(&d,h.replacement+1,4);
     if(h.target!=baseImage+bureauCap::points[i].site||h.length!=(i==0?10:5)||h.replacement[0]!=0xe8||
        h.target+5+d!=baseImage+0x320000+i*16||memcmp(h.expected,h.target,h.length))return 0;
   }
   if(a[0].replacement[5]!=0xeb||a[0].target+7+a[0].replacement[6]!=baseImage+0x242ffd)return 0;
   for(int i=0;i<count;i++)memcpy(a[i].target,a[i].replacement,a[i].length);
   return 1;
}
}

namespace councilTest {
static BYTE posts[74][0x58]{};
static int relation=0,delegated=0,refunds=0;
static int __fastcall evaluate(P officer,P to,P from){
 ++delegated;
 return relation||!officer?0:(int(from[0x37])-to[0x37])*2;
}
static int __fastcall budget(P,int mode){return mode?58:50;}
static int bill=1000;
static int __fastcall expense(P,int){return bill;}
static P unitForce=fac;
static P __fastcall ownerOf(P){return unitForce;}
static BYTE* relay(const void* at,const void* to){
 return (to==(const void*)&secretariat::policy||to==(const void*)&secretariat::food)?baseImage+0x301200+(P(at)-baseImage)%500*16:nullptr;
}
static void freeRelay(void*){++refunds;}
static int install(const char* name,const S14_Hook* h,S14_U32 n){
 if(!approval||!name||n!=(strstr(name,"Policy")?7:1))return 0;
 for(unsigned i=0;i<n;++i){
   if(h[i].length!=5||h[i].replacement[0]!=0xe8||memcmp(h[i].target,h[i].expected,5))return 0;
   int32_t d{};memcpy(&d,h[i].replacement+1,4);
   if(h[i].target+5+d!=relay(h[i].target,(const void*)&secretariat::food))return 0;
 }
 for(unsigned i=0;i<n;++i)memcpy(h[i].target,h[i].replacement,5);
 return 1;
}
static int setup(S14_CoreAPI& core){
 const BYTE grades[]={0,1,1,1,1,1,1,1,1,2,2,2,2,2,2,2,2,3,3,3,3,3,3,3,3,4,4,4,4,4,4,4,4,5,5,5,5,5,5,5,5,6,6,6,6,6,6,6,6,7,7,7,7,7,7,7,7,8,8,8,8,8,8,8,8,9,9,9,9,9,9,9,9,9};
 for(int k=1;k<=73;k++){posts[k][0x37]=grades[k];put(dataWorld,0x784f8+8*k,posts[k]);}
 CHECK(grades[loyalty::stepHigh.id]==loyalty::stepHigh.rank&&grades[loyalty::stepLow.id]==loyalty::stepLow.rank);
 int checkedGrades=0;
 for(int w=0;w<4;++w)for(int k=1;k<=N;++k)if(listed(w,k)){
    const int r=band(w,k);CHECK(r>=1&&r<=10&&commandLimit::gradeFor(w,k)==r);
    ++checkedGrades;
 }
 CHECK(checkedGrades==400);
 for(int i=0;i<256;++i)for(int j=-18;j<=18;j+=2){
   CHECK(loyalty::adjusted(i,j,false)==(j>0?std::max(i,std::min(100,i+j)):std::max(0,i+j)));
   CHECK(loyalty::adjusted(i,j,true)==(j?255:i));
 }
 auto load=[](int a,std::initializer_list<int> values){for(auto v:values)baseImage[a++]=BYTE(v);};
 load(0x1eee10,{0x48,0x89,0x6c,0x24,0x10,0x48,0x89,0x74,0x24,0x18,0x57,0x48,0x83,0xec,0x20});
 load(0x1eeeba,{0xf,0xb6,0x4d,0x37,0xf,0xb6,0x46,0x37,0x2b,0xc1,0xf,0xaf,0x5,0x61,0xc7,0x85,0x1});
 load(0x1f2c50,{0x4c,0x8b,0xc5,0x48,0x8b,0xd6,0x48,0x8b,0xcf,0xe8,0xb2,0xc1,0xff,0xff});
 load(0x1f2cd3,{0x88,0x8f,0xe8,0x0,0x0,0x0,0xf,0xb7,0x87,0x5e,0x1,0x0,0x0});
 load(0x232500,{0x48,0x89,0x5c,0x24,0x8,0x57,0x48,0x83,0xec,0x20,0x85,0xd2});
 load(0x232557,{0xe8,0x94,0xb9,0xf,0x0,0x48,0x8b,0x5c,0x24,0x30,0x3,0xc7,0x48,0x83,0xc4,0x20,0x5f,0xc3});
 load(0x26ad80,{0x40,0x56,0x57,0x41,0x56,0x48,0x83,0xec,0x40,0x48,0xc7,0x44,0x24,0x28});
 load(0x22e2a0,{0x40,0x53,0x48,0x83,0xec,0x20,0x48,0x8b,0x1d,0xb3,0x2c,0x55,0x2,0xe8,0xde,0x3,0x0,0x0});
 load(0x2df141,{0x48,0x8b,0x33,0x8b,0xd7,0x48,0x8b,0xce,0xe8,0x32,0xbc,0xf8,0xff,0x8b,0xe8,0x45,0x85,0xe4,0xf,0x85});
 load(0x263a8b,{0xe8,0x70,0xea,0xfc,0xff});
 load(0x6bea7e,{0xe8,0x7d,0x3a,0xb7,0xff});
 load(0x6d67ac,{0xe8,0x4f,0xbd,0xb5,0xff});
 load(0x756214,{0xe8,0xe7,0xc2,0xad,0xff});
 load(0x77d0f9,{0xe8,0x2,0x54,0xab,0xff});
 load(0x784e51,{0xe8,0xaa,0xd6,0xaa,0xff});
 load(0x92a7d2,{0xe8,0x29,0x7d,0x90,0xff});
 baseImage[0x1eeeba]^=1;CHECK(!shu::linkLoyalty());baseImage[0x1eeeba]^=1;
 CHECK(shu::linkLoyalty());shu::nativeDelta=evaluate;
 auto prev=core;
 core.MakeRelay=relay;core.FreeRelay=freeRelay;core.InstallHooks=install;
 for(auto a:secretariat::policySites){
   baseImage[a]^=1;CHECK(!secretariat::attachPolicy());baseImage[a]^=1;
 }
 baseImage[0x2df149]^=1;CHECK(!secretariat::attachFood());baseImage[0x2df149]^=1;
 approval=false;CHECK(!secretariat::attachPolicy()&&!secretariat::attachFood()&&refunds==8);
 approval=true;CHECK(secretariat::attachPolicy()&&secretariat::attachFood());
 CHECK(!secretariat::attachPolicy()&&!secretariat::attachFood());
 approval=false;core=prev;secretariat::capacity=budget;secretariat::provisions=expense;secretariat::owner=ownerOf;
 for(int i=0;i<=10000;++i)for(int n=0;n<=5;++n){
    auto cost=secretariat::reduce(i,n);CHECK(cost>=0&&(i-cost)*100<=i*n&&i*n-(i-cost)*100<100);
 }
 puts("PASS 400 grade mappings, 9728 loyalty bounds, 60006 ration bounds, 8 CE call sites, atomic rejection.");
 return 0;
}
}


#include "TestRankAccess.h"
namespace wuFixture {
static int freed{},calls{};
static bool approve=false,refuseSecond=false;
static P relay(const void* where,const void* handler){
 for(int j=0;j<wuDefense::count;j++){
   auto site=wuDefense::sites[j];
   using namespace wuDefense;
   const Calc fun[]={calc<Battle>,calc<Panel>,calc<Estimate>};
   if(where==baseImage+site.at&&handler==(const void*)fun[site.path])return baseImage+0x340000+16*j;
 }
 return nullptr;
}
static void release(void*){++freed;}
static int install(const char* module,const S14_Hook* hooks,unsigned n){
 const bool second=!strcmp(module,"SAN14CE.CourtView.WuDefenseB");
 if(n>16||n!=9||(!second&&strcmp(module,"SAN14CE.CourtView.WuDefenseA")))return 0;
 unsigned off=second?n:0;
 for(unsigned i=0;i<n;i++){
   const auto& h=hooks[i];int32_t delta=0;memcpy(&delta,h.replacement+1,4);
   if(h.target!=baseImage+wuDefense::sites[i+off].at||h.length!=5||memcmp(h.target,h.expected,5)||
      h.replacement[0]!=0xe8||h.target+5+delta!=baseImage+0x340000+(i+off)*16)return 0;
 }
 return approve&&!(second&&refuseSecond);
}
static float __fastcall raw(float power,P u,P other,P f,int flags,int prev){
 ++calls;return flags==1&&prev==6&&other==nullptr&&f==turn?power:-1.0f;
}
}

static void __fastcall mockMorale(P u,int n){u[0x1a]=BYTE(n);}
static int modelCheck(int w,int ruler){
 Book b{};b.ruler=ruler;b.force=7;b.ok=true;b.cities=1;b.date=2200101;
 CHECK(b.realm()==w&&b.total()==100);
 const int tiers[4][5]={{8,32,51,83,100},{8,32,52,95,100},{8,32,53,97,100},{8,32,50,83,100}};
 for(int i=0;i<175;i++){
   Man p{1001+i,0,9500-i,95,true,L"시험"};
   for(int j=0;j<5;j++)p.stats[j]=1+(j*31+i*13)%100;
   b.men.push_back(p);
 }
 for(int t=0;t<=4;t++){
   b.floor=t;b.crown=t==4;b.unlock();auto trial=b;
   CHECK(b.capacity()+(t>=2?headquarters::capacity(5,w)-1:0)==tiers[w][t]);
   auto order=planStaff(trial,0,2);CHECK(staffCount(order)==b.capacity());
   auto stale=trial;stale.date++;CHECK(!staffApply(stale,order));
   CHECK(staffApply(trial,order)&&trial.filled()==trial.capacity());
   for(int j=0;j<headCount(w);j++){
      auto q=trial;auto k=generalAt(w,j);const bool allowed=t>=3||(t==2&&j>=(w==2?12:8));
      CHECK(mayOpen(q,k)==allowed);
      if(!allowed)continue;
      CHECK(designate(q,openRequest(q,k))&&q.capacity()==tiers[w][t]);
      CHECK(staffApply(q,planStaff(q,4,1)));
      CHECK(q.filled()==q.capacity());
      for(int s:groupList(q)[4].seats)if(s)CHECK(q.title(s).find(q.title(k))==0);
      auto data=snapshot(q);CHECK(intact(data));auto copy=b;
      CHECK(restore(copy,data)&&copy.head==k&&snapshot(copy).checksum==data.checksum);
      data.posts[0]=999;data.checksum=digest(data);CHECK(!intact(data));
      CHECK(releaseAll(copy,releaseRequest(copy,5))&&!copy.head&&copy.office[k].who==q.office[k].who);
      CHECK(!countHeld(copy,5).seats&&!releaseMatches(copy,releaseRequest(copy,5)));
      CHECK(designate(copy,openRequest(copy,k)));
      CHECK(releaseAll(copy,releaseRequest(copy,5))&&!copy.head&&copy.office[k].who==q.office[k].who);
      CHECK(releaseAll(q,releaseRequest(q,4))&&!q.hasHead()&&!headquarters::collect(q,5).count);
      CHECK(releaseAll(q,releaseRequest(q))&&q.people()==0);
   }
 }
 for(int t:{0,1,2,3,5}){
   int n=headquarters::capacity(t,w);if(!n)continue;
   for(int mask=0;mask<(1<<n);mask++){
      int count=0;for(int j=0;j<n;j++)count+=(mask>>j)&1;
      const bool chief=mask&1;
      int expected=!count||((t==5||(!t&&w!=1))&&!chief)?0:(w==2&&t==5)||count==n?5:1+4*count/n;
      CHECK(headquarters::grade(t,count,chief,w)==expected);
   }
 }
 auto q=b;int first=generalAt(w,0),last=generalAt(w,headCount(w)-1),s=groupList(q)[4].seats[0];
 CHECK(change(q,{7,ruler,0,first,1001})&&change(q,{7,ruler,0,last,1002}));
 CHECK(designate(q,openRequest(q,last)));
 CHECK(!change(q,{7,ruler,0,s,1001})&&!change(q,{7,ruler,0,s,1002}));
 CHECK(designate(q,openRequest(q,first))&&change(q,{7,ruler,0,s,1002}));
 CHECK(!mayOpen(q,last));CHECK(headquarters::collect(q).includes(1002));
 CHECK(change(q,{7,ruler,s,0,1002}));CHECK(designate(q,openRequest(q,last)));
 CHECK(!change(q,{7,ruler,0,s,1001}));
 Record old{};old.version=5;old.ruler=ruler;old.floor=4;
 for(int k=1;k<=N;k++)if(priorListed[w][k])old.posts[k]=1000+k;
 if(w==3)old.posts[0]=44;
 old.checksum=digest(old);CHECK(importBoard(old)&&intact(old)&&restore(q,old));
 for(int k=1;k<=N;k++)CHECK(q.office[k].who==(listed(w,k)&&priorSeat[w][k]?1000+k:0));
 CHECK(q.hasHead()&&intact(snapshot(q)));
 if(w==2){
   auto z=b;z.men[0].id=631;
   CHECK(staffApply(z,planStaff(z,0,2))&&z.office[56].who==631&&commandLimit::bySeat(w,56)==18000);
 }
 if(w==1){
   auto z=b;z.men[0].id=960;z.men[1].id=559;
   CHECK(staffApply(z,planStaff(z,0,2))&&z.office[20].who==960&&z.office[21].who==559);
 }
 if(w==0){
   auto z=b;z.men[0].id=440;CHECK(staffApply(z,planStaff(z,0,2))&&z.office[14].who==440);
 }
 if(w==0){
    CHECK(b.total()==100&&headquarters::capacity(0,0)==15&&headquarters::capacity(2,0)==13);
    CHECK(shuViews[0].seats[7]==22&&shuViews[0].seats[12]==91&&shuViews[2].seats[11]==98);
    CHECK(b.title(22)==L"행중참군"&&b.title(91)==L"호조연"&&b.title(98)==L"중상시");
    CHECK(inChancellery(22)&&inChancellery(91)&&!inChancellery(98));
    CHECK(b.need(22)==4&&b.need(91)==4&&b.need(98)==3);
    CHECK(band(0,22)==7&&band(0,91)==8&&band(0,98)==4&&band(0,98)==band(0,4));
    CHECK(commandLimit::bySeat(0,22)==7000&&commandLimit::bySeat(0,91)==7000&&commandLimit::bySeat(0,98)==9000);
    CHECK(commandLimit::salary(b,22,0)==80&&commandLimit::salary(b,91,0)==60&&commandLimit::salary(b,98,0)==140);
    for(int t:{0,2}){
       auto test=b;int sum=0;
       for(int k:headquarters::panel(t,0).seats)if(k)sum+=commandLimit::salary(test,k,0);
       CHECK(sum==(t==0?1380:1460));
    }
    auto king=b;king.floor=3;king.crown=false;king.unlock();
    CHECK(!king.office[22].open&&!king.office[91].open&&king.office[98].open);
    CHECK(!change(king,{7,ruler,0,22,1002})&&!change(king,{7,ruler,0,91,1003}));
    CHECK(change(king,{7,ruler,0,98,1001}));
    auto full=b;
    CHECK(change(full,{7,ruler,0,22,1001})&&change(full,{7,ruler,0,91,1002})&&change(full,{7,ruler,0,98,1003}));
    auto saved=snapshot(full);
    auto loaded=b;
    CHECK(intact(saved)&&restore(loaded,saved)&&snapshot(loaded).checksum==saved.checksum);
    CHECK(loaded.office[22].who==1001&&loaded.office[91].who==1002&&loaded.office[98].who==1003);
    {
       const auto oldRoot=shu::root;
       const auto folder=std::wstring(L".\\shu62-test-")+std::to_wstring(GetCurrentProcessId());
       CHECK(CreateDirectoryW(folder.c_str(),nullptr));
       shu::root=folder;
       const auto older=shu::shu061Path(2),current=shu::path(2,0);
       CHECK(older!=current);
       auto previous=saved;
       previous.posts[22]=previous.posts[91]=previous.posts[98]=0;
       previous.posts[29]=1004;previous.checksum=digest(previous);
       HANDLE f=CreateFileW(older.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
       DWORD bytes=0;
       CHECK(f!=INVALID_HANDLE_VALUE&&WriteFile(f,&previous,sizeof(previous),&bytes,nullptr)&&bytes==sizeof(previous));
       CHECK(CloseHandle(f));
       Record slot{};
       CHECK(shu::loadRecord(2,slot,0)&&!memcmp(&slot,&previous,sizeof(slot)));
       CHECK(!slot.posts[22]&&!slot.posts[91]&&!slot.posts[98]&&slot.posts[29]==1004);
       CHECK(shu::storeRecord(2,saved)&&shu::loadRecord(2,slot,0)&&!memcmp(&slot,&saved,sizeof(slot)));
       CHECK(DeleteFileW(current.c_str()));
       CHECK(shu::loadRecord(2,slot,0)&&!memcmp(&slot,&previous,sizeof(slot)));
       CHECK(DeleteFileW(older.c_str())&&RemoveDirectoryW(folder.c_str()));
       shu::root=oldRoot;
       puts("PASS Shu E to F: old data intact, new seats vacant, new appointments saved, prior slot preserved");
    }
    puts("PASS Shu new seats 22/91/98: tiers, grades, command, monthly salaries 80/60/140 and three appointments restored");
    Record rec{};rec.ruler=ruler;rec.floor=4;rec.posts[0]=52;
    rec.posts[1]=rec.posts[52]=1001;rec.posts[2]=1002;rec.posts[3]=1003;
    rec.posts[29]=1004;rec.posts[39]=1005;rec.checksum=digest(rec);
    const auto stored=rec;
    auto bad=rec;bad.posts[2]=1006;CHECK(!normalizeBoard(bad));
    bad=rec;bad.posts[2]=1004;bad.checksum=digest(bad);CHECK(!normalizeBoard(bad));
    auto restored=b;
    CHECK(normalizeBoard(rec)&&intact(rec)&&restore(restored,rec));
    CHECK(!rec.posts[1]&&!rec.posts[2]&&!rec.posts[3]&&restored.head==52);
    CHECK(restored.office[52].who==1001&&restored.office[29].who==1004&&restored.office[39].who==1005);
    CHECK(restored.filled()==3&&stored.posts[1]==1001&&stored.checksum==digest(stored));
    CHECK(headquarters::skip(1,w)==2&&headquarters::capacity(1,w)==11);
    CHECK(headquarters::collect(restored,1).count==1);
    Man m{};m.old=29;CHECK(loyalty::effective(restored,m)==3);
    m.extra=39;CHECK(loyalty::effective(restored,m)==2);
    std::swap(m.old,m.extra);CHECK(loyalty::effective(restored,m)==2);
    m.old=1;m.extra=0;CHECK(loyalty::effective(restored,m)==10);
    puts("PASS Shu prior v6 ignores 3 retired seats only, preserves general, 11 counted, invalid data rejected");
 }
 if(w==1){
    int shared=0;
    for(int k=1;k<=N;k++)if(listed(w,k)&&!martial(w,k)){
       for(int j=1;j<=N;j++)if(listed(3,j)&&!martial(3,j)&&b.title(k)==han::posts[j].title){
           CHECK(band(w,k)==band(3,j));++shared;break;
       }
    }
    CHECK(shared==33);
    const int central[]={2,2,5,5,7,7,9,9,4,6,8};
    for(int i=0;i<11;i++)CHECK(band(w,weiViews[1].seats[i])==central[i]);
    CHECK(band(w,34)==5&&band(w,161)==5&&band(w,144)==8&&band(w,159)==9);
    puts("PASS Wei 33 common seats match Han, central 11 including ranks 6/8/9/9, personnel and adviser 5, assistant 8, justice 9");
 }
 const int monthly[]={5860,6280,5540,6140};
 int totalPay=0;
 for(int i=1;i<=N;i++)if(listed(w,i)&&!martial(w,i))totalPay+=commandLimit::monthlyPay(band(w,i));
 CHECK(totalPay==monthly[w]);
 printf("PASS realm %d, %d offices, all tiers, staffing, dismissal, head, dual, record migration and round trips\n",w,b.total());
 return 0;
}
extern "C" uint64_t CourtPayFixture(P,int,int);
extern "C" uint64_t CourtScoutFixture(P,P,int);
static int effectCase=0;
static int __fastcall sampleTrait(P p,int which){return p&&which==0x2e?effectCase:999;}
static int __fastcall scoutStatus(P p){return p==fac?1:0;}
static int __fastcall sampleOrders(P){return 18;}
static int __fastcall sampleIntel(P){return 3000;}
static int __fastcall sampleHome(P,P,P){return 100;}
static int __fastcall sampleForecast(P,P,P,int days,int){return 20*days;}
#include "ReplayCases.h"
namespace profileCheck {
 static unsigned calls=0;
 static P relay(const void* a,const void* cb){return a&&cb?baseImage+0x2300000:nullptr;}
 static void release(void*){}
 static int install(const char*,const S14_Hook* h,unsigned n){
   if(!h||!n||n>16)return 0;
   for(unsigned i=0;i<n;++i){
     const bool march=h[i].target==baseImage+shuMarch::site;
     if(h[i].length!=(march?11:5)||h[i].replacement[0]!=0xe8||memcmp(h[i].target,h[i].expected,h[i].length))return 0;
     if(march){
        for(int j=5;j<11;j++)if(h[i].replacement[j]!=0x90)return 0;
        memcpy(h[i].target,h[i].replacement,h[i].length);
     }
     int32_t delta{};memcpy(&delta,h[i].replacement+1,4);
     if(h[i].target+5+delta!=baseImage+0x2300000)return 0;
   }
   calls+=n;return 1;
 }
 static int verify(const wchar_t* fn,S14_CoreAPI& core){
   FILE* f=nullptr;CHECK(!_wfopen_s(&f,fn,L"rb")&&f);
   CHECK(fread(baseImage,1,0xb00000,f)==0xb00000);fclose(f);
   CHECK(crownReplay::layout(baseImage));
   baseImage[0x598772]^=1;CHECK(!crownReplay::layout(baseImage));baseImage[0x598772]^=1;
   puts("PASS collection viewer preflight and replay flag rejection");
   core.MakeRelay=relay;core.FreeRelay=release;core.InstallHooks=install;
   baseImage[0x2b6e27]^=1;CHECK(!courtIncome::attachPay()&&!headquarters::payOnline);baseImage[0x2b6e27]^=1;
   CHECK(courtIncome::attachPay());CHECK(courtIncome::attachOrders());CHECK(courtIncome::attachIntel());
   CHECK(wuEffects::attachAttack());CHECK(wuDefense::attach());
   baseImage[0x8eb04f]^=1;CHECK(!directory::attach());baseImage[0x8eb04f]^=1;
   CHECK(directory::attach());CHECK(calls==47);
   baseImage[0x7d8fa1]^=1;CHECK(!courtPriority::attach());baseImage[0x7d8fa1]^=1;
   CHECK(courtPriority::attach()&&calls==59);
   auto route=baseImage+0x18793a;BYTE original[5]{};memcpy(original,route,5);
   CHECK(*route==0xe8);baseImage[shuMarch::site]^=1;
   CHECK(!shuMarch::attach()&&!headquarters::marchOnline&&calls==59);
   baseImage[shuMarch::site]^=1;
   baseImage[0x2b2550]=0xe9; // Mock already active SeasonRules entry.
   CHECK(shuMarch::attach()&&calls==60&&headquarters::marchOnline);
   CHECK(baseImage[0x2b2550]==0xe9&&!memcmp(route,original,5)&&!shuMarch::attach());
   puts("PASS CE mobility shared return, SeasonRules entry + path caller preserved, conflict rejected");
   printf("PASS cached CE 60 sites, R43 registration sizes <=16, stale salary call refused\n");return 0;
 }
}
int wmain(int argc,wchar_t** argv){
 {
   using namespace shu;
   wchar_t dir[MAX_PATH],file[MAX_PATH];
   CHECK(GetTempPathW(MAX_PATH,dir)&&GetTempFileNameW(dir,L"cap",0,file));
   for(int i=1;i<=10;++i){
     wchar_t k[16],v[16];swprintf_s(k,L"Rank%d",i);
     swprintf_s(v,L"%d",15000+i);CHECK(WritePrivateProfileStringW(L"Military",k,v,file));
     swprintf_s(v,L"%d",25100+i);CHECK(WritePrivateProfileStringW(L"Civil",k,v,file));
   }
   CHECK(commandLimit::loadCaps(file)==0);
   for(int w=0;w<4;w++){
     int n=0;
     for(int k=1;k<=N;k++)if(listed(w,k)){
       ++n;int g=commandLimit::gradeFor(w,k);
       CHECK(commandLimit::bySeat(w,k)==(martial(w,k)?15000:25100)+g);
       for(int j=1;j<=N;j++)if(listed(w,j)&&commandLimit::gradeFor(w,j)==g&&g>1&&martial(w,k)&&!martial(w,j))
          CHECK(listOrder::post(w,j)<listOrder::post(w,k));
     }
     CHECK(n==100);
   }
   CHECK(WritePrivateProfileStringW(L"Military",L"Rank1",L"30000",file));
   CHECK(WritePrivateProfileStringW(L"Civil",L"Rank1",L"1000",file));
   CHECK(WritePrivateProfileStringW(L"Civil",L"Rank2",L"30001",file));
   CHECK(WritePrivateProfileStringW(L"Civil",L"Rank3",L"999",file));
   CHECK(WritePrivateProfileStringW(L"Military",L"Rank4",L"1000x",file));
   CHECK(commandLimit::loadCaps(file)==3);
   auto& a=commandLimit::caps.value;
   CHECK(a[1][1]==30000&&a[0][1]==1000&&a[0][2]==10000&&a[0][3]==9000&&a[1][4]==15000&&a[1][5]==15005);
   CHECK(DeleteFileW(file));CHECK(commandLimit::loadCaps(file)==0);
   CHECK(a[1][1]==20000&&a[0][1]==20000&&a[1][5]==14000);
   printf("PASS Troops.ini all 400 seats, reverse order, boundaries, fallback\n");
 }
 if(argc==3&&!wcscmp(argv[1],L"--declaration")){
    // Optional migration check: use an existing file for input only.
    shu::root=argv[2];Record rec{};
    CHECK(shu::loadRecord(0,rec,0)&&rec.ruler==952&&rec.declared&&intact(rec));
    Book b{};b.ruler=rec.ruler;b.force=1;b.ok=true;b.initial=rec.floor;b.floor=b.initial;
    b.cities=rec.cities;b.date=rec.date;b.king=L"유비";b.gold=239500;b.country.available=kingdoms::full;
    std::set<int> ids;
    for(int i=1;i<=N;i++)if(rec.posts[i]>0&&ids.insert(rec.posts[i]).second)b.men.push_back({rec.posts[i],0,500,80,true,L"검사"});
    b.unlock();CHECK(restore(b,rec)&&b.crown&&b.tier==4);
    auto before=snapshot(b);auto q=crownRequest(b,7);
    CHECK(q.event==kingdoms::grant&&q.quoteCost==0&&legalName(b,q)&&change(b,q));
    CHECK(b.country.id==7&&b.gold==239500&&snapshot(b).checksum==before.checksum);
    printf("PASS existing Liu Bei record %d -> no-cost selection, assignments unchanged, read only\\n",rec.date);
    return 0;
 }
 if(argc==3&&!wcscmp(argv[1],L"--list-order")){
    shu::root=argv[2];
    for(int w=0;w<4;++w){
       Record rec{};CHECK(shu::loadRecord(0,rec,w)&&intact(rec)&&nation(rec.ruler)==w);
       Book b{};b.ruler=rec.ruler;b.force=1;b.ok=true;b.initial=b.floor=rec.floor;
       b.cities=rec.cities;b.date=rec.date;
       std::set<int> seen;
       for(int k=1;k<=N;k++)if(rec.posts[k]&&seen.insert(rec.posts[k]).second)
          b.men.push_back({rec.posts[k],0,500,80,true,L"검사"});
       b.unlock();CHECK(restore(b,rec));
       shu::detailLinked=true;shu::indexTitles(b);
       struct Row{int pos,grade,limit,seat;};
       std::vector<Row> rows;
       for(auto& m:b.men){
          int k=commandLimit::governs(b,m.old,m.extra);if(!k)continue;
          int order=shu::listOrder::player[m.id];
          if(w==0&&m.holds(14))k=14;
          rows.push_back({order,band(w,k),commandLimit::seatLimit(b,k),k});
       }
       std::sort(rows.begin(),rows.end(),[](auto a,auto b){return a.pos<b.pos;});
       for(size_t i=1;i<rows.size();++i){
          auto a=rows[i-1],z=rows[i];
          CHECK(a.grade<z.grade||(a.grade==z.grade&&a.limit>=z.limit));
       }
       printf("PASS saved list %d: %zu active officers",w,rows.size());
       if(w==0){printf(", highest grade seats");for(auto row:rows)if(row.grade==1)printf(" %d",row.seat);}
       puts("");
    }
    return 0;
 }
 if(argc==2){
    shu::root=argv[1];
    for(int w=0;w<4;w++){
       Record rec{};bool ok=shu::loadRecord(0,rec,w);
       printf("read-only record namespace %d = %s\n",w,ok&&intact(rec)?"PASS":"FAIL");
       CHECK(ok&&intact(rec));
    }
    return 0;
 }
 S14_CoreAPI core{};S14_Resolved res{};core.resolved=&res;res.ReadLimits=limits;core.Readable=readable;shu::api=&core;shu::image=baseImage;
 if(argc==3&&!wcscmp(argv[1],L"--replay"))return replayTest::verify(argv[2]);
 if(argc==3&&!wcscmp(argv[1],L"--profile"))return profileCheck::verify(argv[2],core);
 #include "FogCases.h"
 #include "DiagnosticCases.h"
 put(baseImage,0x2780F60,dataWorld);put(dataWorld,0x871e8,turn);turn[0x3a]=7;put<WORD>(turn,0x34,207);turn[0x36]=1;turn[0x37]=1;
 put(dataWorld,0xdf30+7*8,fac);
 for(int j=0;j<3;j++){corps[j][16]=j==2?8:7;put(dataWorld,0xe0d0+(j+1)*8,corps[j]);}

 static_assert(defaultCrownCost==1000000);
 auto setGold=[](int id,int value){put<LONG>(cities[id-1],0x34,value);};
 auto balance=[](int id){return shu::field<LONG>(cities[id-1],0x34);};
 for(int i=1;i<=46;++i){
   auto p=cities[i-1];put<WORD>(p,0x4e,i);wcscpy_s((wchar_t*)(p+0x12),5,i==1?L"성도":L"강주");
   setGold(i,i==1?300000:450000);
 }
 soldier(0,952,1,1,0,L"유비");soldier(1,945,1,1,0,L"유선");soldier(2,10,1,4,9000,L"제갈량");
 soldier(3,11,2,2,-50,L"장비");soldier(4,12,3,3,5000,L"조조");soldier(5,13,1,6,5000,L"유선");
 BYTE statA[]={80,41,100,97,75},statB[]={96,98,31,20,59};
 memcpy(men[2]+0xec,statA,5);memcpy(men[3]+0xec,statB,5);
 CHECK(councilTest::setup(core)==0);CHECK(titleTest::run(core)==0);
 int rulers[]={945,521,553,599};
 for(int w=0;w<4;w++)CHECK(modelCheck(w,rulers[w])==0);
 put<WORD>(fac,16,553);put<WORD>(turn,0x34,220);turn[0x36]=1;turn[0x37]=1;
 soldier(0,553,1,1,0,L"손권");fac[0x47]=1;
 int ids[40]{};
 for(int i=0;i<40;i++){ids[i]=2101+i;soldier(i+1,ids[i],1,4,5000,L"시험");}
 countCities(11);shu::Context live{};CHECK(shu::session(live));
 live.people=(P*)(dataWorld+0x158);live.count=6001;
 #include "TreasuryCases.h"
 headquarters::online=1;headquarters::limitOnline=1;ready=1;
 bureau::setMorale=mockMorale;
 Book emptyCourt{};emptyCourt.ok=true;emptyCourt.force=7;emptyCourt.ruler=553;emptyCourt.floor=4;emptyCourt.crown=true;emptyCourt.cities=11;emptyCourt.date=2200101;emptyCourt.unlock();
 for(int id:ids){emptyCourt.men.push_back({id,0,8800,94,true,L"시험"});for(auto& v:emptyCourt.men.back().stats)v=90;}
       BYTE unit[0x160]{};unit[0x10]=1;
 {
 namespace link=shu::saveLink;
 for(int stale:{952,945,10,11,12,13})live.people[stale]=nullptr;
 const auto prior=shu::root;
 shu::root=S(L"link-fixture-")+std::to_wstring(GetCurrentProcessId());
 CHECK(CreateDirectoryW(shu::root.c_str(),nullptr));
 unsigned char key[32]={1};ULONGLONG epoch=123;int valid=1;
 link::epoch=&epoch;link::ok=&valid;link::hash=key;
 auto b=emptyCourt;CHECK(change(b,{7,553,0,1,ids[0]}));auto a=snapshot(b);
 link::sample(nullptr,true);link::sample(&a);
 Record test{};link::Key existing{};CHECK(link::readKey(existing)&&!link::read(existing,test));
 key[0]=2;link::sample();link::Key first{};CHECK(link::readKey(first)&&link::read(first,test)&&test.posts[1]==ids[0]);
 auto secondRecord=snapshot(emptyCourt);link::sample(&secondRecord);key[0]=3;link::sample();
 link::Key second{};CHECK(link::readKey(second)&&link::read(second,test)&&test.posts[1]==0);
 CHECK(!link::store(first,secondRecord)&&link::read(first,test)&&test.posts[1]==ids[0]);
 ++epoch;key[0]=2;link::sample();CHECK(!link::armed);
 shu::StatusSample sample{live.world,live.clock,live.force,live.fid,live.ruler,shu::dateAt(live),11,1};
 CHECK(link::recover(live,sample));CHECK(InterlockedExchange(&shu::warmSignal,0)==2);CHECK(shu::published.office[1].who==ids[0]);CHECK(shu::published.crown);
 ++epoch;key[0]=3;link::sample();CHECK(link::recover(live,sample)&&shu::published.filled()==0);CHECK(InterlockedExchange(&shu::warmSignal,0)==2);
 ++epoch;key[0]=1;link::sample();CHECK(!link::recover(live,sample));CHECK(!shu::warmSignal);
 CHECK(DeleteFileW(link::path(first).c_str())&&DeleteFileW(link::path(second).c_str()));
 CHECK(RemoveDirectoryW(link::folder().c_str())&&RemoveDirectoryW(shu::root.c_str()));
 link::epoch=nullptr;link::hash=nullptr;link::ok=nullptr;link::known=false;link::armed=false;
 shu::root=prior;shu::resetBoard();
 puts("PASS exact save link two same-day saves, no empty legacy override, collision, restore crown and dismissal");
 }
       auto player=[&](int i){return live.people[ids[i]];};
       auto pub=[&](Book copy){AcquireSRWLockExclusive(&shu::lock);shu::publishBook(copy,live,true);ReleaseSRWLockExclusive(&shu::lock);};
 {
   // Exercise both the in-game replacement estimate and the transaction on mock officers.
   const auto savedRuler=live.ruler;
   const BYTE l0=player(0)[0xe8],l1=player(1)[0xe8];
   put<WORD>(fac,16,945);live.ruler=945;
   for(auto pair:{std::pair<int,int>{29,39},{39,29},{39,40},{30,39}}){
     auto trial=emptyCourt;trial.ruler=945;trial.date=shu::dateAt(live);trial.unlock();
     player(0)[0xe8]=trial.men[0].loyal=80;
     player(1)[0xe8]=trial.men[1].loyal=80;
     CHECK(change(trial,{7,945,0,pair.first,ids[0]})&&change(trial,{7,945,0,pair.second,ids[1]}));
     pub(trial);
     Request x{7,945,pair.first,pair.second,ids[0]};x.incumbent=ids[1];
     const auto preview=shu::forecast(x);
     const int from=pair.first==29?3:pair.first==30?5:2;
     const int to=pair.second==29?3:2;
     CHECK(preview.selected==80+2*(from-to)&&preview.incumbent==80+2*(to-10));
     auto next=trial;CHECK(change(next,x));
     shu::LoyaltyBatch batch{};
     CHECK(batch.prepare(live,trial,next,&x)&&batch.apply());
     CHECK(player(0)[0xe8]==preview.selected&&player(1)[0xe8]==preview.incumbent);
     batch.rollback();CHECK(player(0)[0xe8]==80&&player(1)[0xe8]==80);
   }
   {
     auto court=emptyCourt;court.ruler=521;court.date=shu::dateAt(live);court.unlock();
     put<WORD>(fac,16,521);live.ruler=521;
     for(int i=0;i<11;++i){
       court.men[i].loyal=player(i)[0xe8];
       CHECK(change(court,{7,521,0,weiViews[1].seats[i],ids[i]}));
     }
     pub(court);
     int post=weiViews[1].seats[0];Request remove{7,521,post,0,ids[0]};
     auto view=shu::forecast(remove);CHECK(view.selected==72);
     auto next=court;CHECK(change(next,remove));
     shu::LoyaltyBatch move{};CHECK(move.prepare(live,court,next)&&move.apply());
     CHECK(player(0)[0xe8]==72);move.rollback();CHECK(player(0)[0xe8]==80);
     puts("PASS Wei 11/11 dismissal -16 to -8, preview, apply and rollback");
   }
   put<WORD>(fac,16,savedRuler);live.ruler=savedRuler;
   player(0)[0xe8]=l0;player(1)[0xe8]=l1;pub(emptyCourt);
   puts("PASS Shu forecast matches applied loyalty for both officers: promotion, demotion, lateral, three steps, rollback");
 }
       auto sortie=[&](int i,int input){put<WORD>(unit,0x12,ids[i]);bureau::depart(unit,input);return int(unit[0x1a]);};
{
 auto originalCore=core;
 core.MakeRelay=wuFixture::relay;core.FreeRelay=wuFixture::release;core.InstallHooks=wuFixture::install;
 for(const auto& marker:wuEffects::terrainMarkers)memcpy(baseImage+marker.site,marker.bytes,marker.len);
 for(const auto& marker:wuDefense::markers)memcpy(baseImage+marker.site,marker.bytes,marker.len);
 for(auto s:wuDefense::sites){baseImage[s.at]=0xe8;put<int>(baseImage,s.at+1,wuDefense::target-s.at-5);}
 CHECK(wuDefense::profile());
 for(auto s:wuDefense::sites){baseImage[s.at]^=1;CHECK(!wuDefense::attach());baseImage[s.at]^=1;}
 CHECK(!wuDefense::attach()&&wuFixture::freed==18&&!headquarters::defenseOnline);
 wuFixture::approve=true;wuFixture::refuseSecond=true;
 CHECK(!wuDefense::attach()&&wuFixture::freed==27&&!headquarters::defenseOnline);
 wuFixture::refuseSecond=false;CHECK(wuDefense::attach()&&headquarters::defenseOnline);
 wuDefense::stock=wuFixture::raw;wuEffects::attackBase=wuFixture::raw;
 core=originalCore;
 put<WORD>(fac,16,553);
#include "ArmyCases.h"
 Book emperor=emptyCourt;emperor.ruler=553;emperor.floor=4;emperor.crown=true;emperor.unlock();
 auto measure=[&](int i,float power=100.f,int path=0){
    put<WORD>(unit,0x12,ids[i]);
    auto fn=path==0?wuDefense::calc<wuDefense::Battle>:path==1?wuDefense::calc<wuDefense::Panel>:wuDefense::calc<wuDefense::Estimate>;
    return fn(power,unit,nullptr,turn,1,6);
 };
 BYTE tile[0x40]{},terrain[0x40]{};
 constexpr int cell=2447,kind=17,cellSlot=0xe270+cell*8,kindSlot=0x73860+kind*8;
 P oldTile=shu::field<P>(live.world,cellSlot),oldTerrain=shu::field<P>(live.world,kindSlot);
 auto prevCell=shu::field<WORD>(unit,0x2a);
 put<WORD>(unit,0x2a,cell);tile[0x10]=kind;
 put<P>(live.world,cellSlot,tile);put<P>(live.world,kindSlot,terrain);

 int cases=0;const auto& staff=wuViews[4];
 for(int j=0;j<20;j++){
    auto q=emperor;
    q.crown=false;q.floor=q.cities=2;q.unlock();
    if(j<12){q.floor=3;q.unlock();}
    const int post=generalAt(2,j);
    CHECK(change(q,{7,553,0,post,ids[0]})&&designate(q,openRequest(q,post)));
    for(int i=0;i<14;i++){
       if(i)CHECK(change(q,{7,553,0,staff.seats[i-1],ids[i]}));
       pub(q);
       for(int wet:{0,2,0}){
         terrain[0x2c]=BYTE(wet|0x80);
         for(int a=0;a<15;a++){
            const bool active=a<=i;
            CHECK(bureau::level(player(a),ids[a],0)==0);
            CHECK(bureau::level(nullptr,ids[a])==0&&sortie(a,79)==79);
            for(int path=0;path<3;path++){
               float expected=100.f;
               CHECK(measure(a,100.f,path)==expected);
               CHECK(measure(a,0.f,path)==0.f);
               cases++;
            }
         }
       }
    }
    player(0)[0xe0]=3;CHECK(measure(1)==100.f&&bureau::level(player(1),ids[1],0)==0);player(0)[0xe0]=1;
    CHECK(change(q,{7,553,post,0,ids[0]}));pub(q);
    CHECK(measure(1)==100.f&&bureau::level(player(1),ids[1],0)==0);
 }
 printf("PASS Wu defense %d cases, 20 chiefs, 14 members, nondeployed control 100, leadership 0, morale 0\n",cases);
 for(int mask=0;mask<8;mask++){
    auto b=emperor;
    for(int i=0;i<3;i++)if((mask>>i)&1)CHECK(change(b,{7,553,0,wuViews[1].seats[i],ids[i]}));
    for(int n=0;n<=11;n++){
       if(n)CHECK(change(b,{7,553,0,wuViews[1].seats[2+n],ids[2+n]}));
       pub(b);auto t=headquarters::collect(b,1);CHECK(t.count==n);
       CHECK(t.level()==(n==11?5:n?1+4*n/11:0));
       for(int i=0;i<14;i++)CHECK(bureau::level(player(i),ids[i],3)==0);
    }
 }
 auto h=emperor;
 for(int i=0;i<13;i++)CHECK(change(h,{7,553,0,wuViews[0].seats[i],ids[i]}));
 pub(h);player(15)[0x161]=1;int who=0;CHECK(wuEffects::heal(player(15),who)==0);
 CHECK(bureau::level(player(4),ids[4],2)==0&&sortie(4,75)==75);
 for(int w=0;w<4;w++){
    put<WORD>(fac,16,rulers[w]);auto b=emptyCourt;b.ruler=rulers[w];b.unlock();
    for(int k:headquarters::panel(2,w).seats)if(k)CHECK(change(b,{7,rulers[w],0,k,ids[b.filled()]}));
    pub(b);CHECK(secretariat::level(fac)==5);
    CHECK(bureau::level(player(0),ids[0],3)==0);

 }
 put<WORD>(fac,16,553);
 for(int i=0;i<8;i++)CHECK(change(h,{7,553,0,wuViews[2].seats[i],ids[i+13]}));
 pub(h);CHECK(wuEffects::heal(player(15),who)==10);
 {LONG oa=headquarters::attackOnline,om=headquarters::marchOnline;headquarters::attackOnline=headquarters::marchOnline=1;static BYTE pool[2][512]{};auto a=pool[1];auto orig=shu::field<P>(dataWorld,fieldCommand::poolOffset);
 put<P>(dataWorld,fieldCommand::poolOffset,pool[0]);put<P>(dataWorld,fieldCommand::poolOffset+8,a);
 a[0x10]=1;put<WORD>(a,0x12,ids[34]);put<WORD>(a,0x16,1000);put<WORD>(a,0x2a,cell);
 for(int wet:{0,2}){
  terrain[0x2c]=BYTE(wet);
  CHECK(wuEffects::attack<0>(100,a,nullptr,turn,1,6)==(wet?110.f:100.f));
  CHECK(wuDefense::calc<wuDefense::Battle>(100,a,nullptr,turn,1,6)==(wet?110.f:100.f));
  CHECK(shuMarch::apply(a,100)==(wet?120.f:100.f));
 }
 headquarters::attackOnline=oa;headquarters::marchOnline=om;terrain[0x2c]=0;a[0x10]=0;put<P>(dataWorld,fieldCommand::poolOffset,orig);put<P>(dataWorld,fieldCommand::poolOffset+8,nullptr);}
 put<WORD>(fac,16,rulers[3]);
 auto civil=emptyCourt;civil.ruler=rulers[3];civil.unlock();
 for(int i=0;i<15;++i)CHECK(change(civil,{7,rulers[3],0,hanViews[0].seats[i],ids[i]}));
 pub(civil);CHECK(sortie(18,70)==75);
 for(auto& m:civil.men)m.stats[2]=m.stats[3]=50;
 pub(civil);CHECK(sortie(18,70)==74);
 puts("PASS retired personal bonuses, Wu linked recovery, Han all-force morale 60/50, all four secretariats");
 // Check all four department effect sources and command names on the active roster.
 for(int w=0;w<4;w++){
    const int ruler=rulers[w];put<WORD>(fac,16,ruler);
    auto b=emptyCourt;b.ruler=ruler;b.unlock();
    const int leader=generalAt(w,0),secondary=generalAt(w,1);
    CHECK(change(b,{7,ruler,0,leader,ids[0]})&&change(b,{7,ruler,0,secondary,ids[20]}));
    CHECK(designate(b,openRequest(b,leader)));
    int k=0;
    for(int seat:headquarters::panel(5,w).seats)if(seat){++k;CHECK(change(b,{7,ruler,0,seat,ids[k]}));}
    pub(b);
    for(int j=0;j<=k;j++){
       CHECK(bureau::level(player(j),ids[j],0)==0);
       CHECK(sortie(j,80)==80);
       CHECK(bureau::level(nullptr,ids[j])==0);
    }
    CHECK(designate(b,openRequest(b,secondary)));pub(b);
    CHECK(bureau::level(player(0),ids[0],0)==0&&bureau::level(player(20),ids[20],0)==0);
    CHECK(b.title(headquarters::panel(5,w).seats[0]).find(b.title(secondary))==0);
    for(int a:headquarters::panel(1,w).seats)if(a)CHECK(change(b,{7,ruler,0,a,ids[++k]}));
    pub(b);CHECK(shu::teams[1].level()==5);
    for(int j=0;j<headquarters::skip(1,w);j++){
       const int person=b.office[headquarters::panel(1,w).seats[j]].who;
       CHECK(!bureau::level(live.people[person],person,3));
    }
 }
 puts("PASS all 4 HQ legacy leadership and morale disabled, replacement and council exclusions");
 courtIncome::trait=sampleTrait;courtIncome::turnOrders=sampleOrders;
 courtIncome::intelLimit=sampleIntel;courtIncome::playerForce=scoutStatus;
 courtIncome::homeInput=sampleHome;courtIncome::scoutInput=sampleForecast;
 wuEffects::attackBase=wuFixture::raw;
 headquarters::attackOnline=headquarters::absenceOnline=headquarters::spyOnline=headquarters::payOnline=headquarters::orderOnline=1;
 int expected[12]={0,1,1,2,2,2,3,3,3,4,4,5};
 int payrollTests=0;
 put<unsigned>(baseImage,listTitle::office,21);
 put<unsigned>(baseImage,listTitle::office+0x10,132);
 put<unsigned>(baseImage,listTitle::office+0x14,8);
 put<unsigned>(baseImage,listTitle::office+0x48,0x21c);
 put<P>(baseImage,listTitle::getterSlot,baseImage+listTitle::native);
 CHECK(listTitle::profile()&&!listTitle::profile(true));
 put<P>(baseImage,listTitle::sortSlot,baseImage+listTitle::sortNative);
 listTitle::attach(bindColumn);
 listTitle::activate([](int t){return int(t==101);});
 CHECK(listTitle::enabled&&!listTitle::sortEnabled);
 listTitle::activate([](int t){return int(t==102);});
 CHECK(!listTitle::enabled&&!listTitle::sortEnabled);
 listTitle::activate([](int t){return int(t==101||t==102);});
 CHECK(listTitle::enabled&&listTitle::sortEnabled);
 listTitle::previousSort=defaultValue;listTitle::previous=defaultColumn;
 std::vector<std::pair<int,int>> sortedGrades;
 auto keyOf=[](P p)->int{
    uint32_t v[4]={77,0xF21A,88,0x3E41};
    BYTE old=p[0xe7];
    if(listTitle::fullValue(v,p)!=v||v[0]!=0||v[1]!=0xF21A||v[3]!=0x3E41||p[0xe7]!=old)return -1;
    return int(v[2]);
 };
 int single[4][N+1]{};
 auto job=[](int key){return key/int(shu::listOrder::nameStride);};
 auto gradeOf=[&](int key){return job(key)/int(shu::listOrder::seatsPerBand)/16;};
 std::vector<std::pair<int,std::pair<int,int>>> byCap;
 CHECK(listTitle::sortValue(nullptr,player(0))==nullptr);
 player(0)[0xe7]=72;player(1)[0xe7]=1;
 int dualSort=0;
 for(int w=0;w<4;w++){
    auto b=emptyCourt;int ruler=rulers[w];b.ruler=ruler;b.unlock();
    if(w==han::realm){
       // Include the two Shangshu seats outside the contiguous 21..32 range.
       struct CivilSeat {int id,grade,cap,pay;};
       constexpr CivilSeat checks[]={
          {8,6,8000,100},{14,6,8000,100},{21,3,9000,160},
          {22,5,8000,120},{23,5,8000,120},{24,6,8000,100},{25,6,8000,100},
          {26,6,8000,100},{27,6,8000,100},{28,7,7000,80},{29,7,7000,80},
          {30,4,9000,140},{31,6,8000,100},{32,7,7000,80},
          {42,3,9000,160},{43,3,9000,160}
       };
       for(auto t:checks){
          CHECK(band(w,t.id)==t.grade&&commandLimit::seatLimit(b,t.id)==t.cap);
          CHECK(commandLimit::salary(b,t.id,0)==t.pay);
       }
       for(int k=33;k<=41;k++){
          CHECK(band(w,k)==2&&commandLimit::seatLimit(b,k)==10000);
          CHECK(commandLimit::salary(b,k,0)==180);
       }
       for(int chief:{1,2,3,9,15}){
          CHECK(band(w,chief)==1&&commandLimit::seatLimit(b,chief)==20000);
          CHECK(commandLimit::salary(b,chief,0)==200);
       }
       for(int chief:{3,9,15}){
          constexpr CivilSeat staff[]={{1,5,8000,120},{2,7,7000,80},{3,7,7000,80},{4,8,7000,60}};
          for(auto t:staff){
             int k=chief+t.id;
             CHECK(band(w,k)==t.grade&&commandLimit::seatLimit(b,k)==t.cap);
             CHECK(commandLimit::salary(b,k,0)==t.pay);
          }
       }
       puts("PASS Han civil grades, caps and pay: 12 staff, 14 secretariat, 9 ministers, 7 unchanged");
    }
    put<WORD>(fac,16,ruler);soldier(0,ruler,1,1,0,L"군주");
    put<WORD>(corps[0],0x12,ruler);put<WORD>(corps[1],0x12,ids[1]);
    int tab=w==3?3:1,at=headquarters::skip(tab,w);
    const auto& list=headquarters::panel(tab,w);
    for(int i=0;i<at;i++)CHECK(change(b,{7,ruler,0,list.seats[i],ids[20+i]}));
    for(int i=0;i<=11;i++){
       if(i)CHECK(change(b,{7,ruler,0,list.seats[at+i-1],ids[i]}));
       pub(b);
       CHECK(courtIncome::issue(corps[0])==18+(w==3?expected[i]*2:i*10/11));
       CHECK(courtIncome::issue(corps[1])==18&&courtIncome::issue(corps[2])==18);
       CHECK(headquarters::caption(b,tab).find(L"명령서 +"+std::to_wstring(w==3?expected[i]*2:i*10/11))!=S::npos);
    }
    auto all=emptyCourt;all.ruler=ruler;all.unlock();
    int gen=generalAt(w,0);
    CHECK(change(all,{7,ruler,0,gen,ids[21]})&&designate(all,openRequest(all,gen)));
    for(int k=1;k<=N;k++)if(listed(w,k)){
       auto trial=all;
       if(k==gen)trial.office[k].who=0;
       auto* m=const_cast<Man*>(trial.get(ids[0]));m->old=k;trial.office[k].who=ids[0];pub(trial);
       int expectedBase=(11-band(w,k))*20;
       const int rank=band(w,k);
       single[w][k]=keyOf(player(0));
       uint32_t cell[3]={};
       listTitle::sortValue(cell,player(0));CHECK(cell[0]==0&&cell[2]>0&&cell[2]<6001);
       auto stateBefore=player(0)[0xe6];player(0)[0xe6]=5;
       listTitle::sortValue(cell,player(0));CHECK(cell[0]==0&&cell[2]==6001);
       player(0)[0xe6]=stateBefore;
       CHECK(gradeOf(single[w][k])==rank&&gradeOf(keyOf(player(1)))==11);
       byCap.push_back({single[w][k],{rank,-commandLimit::seatLimit(trial,k)}});
       CHECK(trial.combined(k,0)==listTitle::display(player(0)));
       sortedGrades.emplace_back(keyOf(player(0)),rank);
       for(int effect:{0,-100,50}){
          effectCase=effect;
          auto value=CourtPayFixture(player(0),0x2e,140);
          CHECK(int(value>>32)==expectedBase&&int(uint32_t(value))==effect);
          CHECK(courtIncome::pay(player(1),180)==10);
          ++payrollTests;
       }
       int a=generalAt(w,0),c=generalAt(w,headCount(w)-1);
       CHECK(commandLimit::salary(trial,k,a)==expectedBase+(k==a?0:20*(11-band(w,a))));
       CHECK(commandLimit::salary(trial,c,k)==expectedBase+(k==c?0:20*(11-band(w,c))));
       if(!martial(w,k)){
          m->extra=c;trial.office[c].who=m->id;pub(trial);
          int dualKey=keyOf(player(0));
          CHECK(gradeOf(dualKey)==std::min(band(w,c),rank));
          CHECK(job(dualKey)==shu::listOrder::post(w,commandLimit::governs(trial,k,c))||rank==1);
          CHECK(courtIncome::pay(player(0),140)==expectedBase+20*(11-band(w,c)));
          std::swap(m->old,m->extra);pub(trial);
          CHECK(courtIncome::pay(player(0),140)==expectedBase+20*(11-band(w,c)));
          CHECK(keyOf(player(0))==dualKey);
          m->old=a;m->extra=k;trial.office[c].who=0;trial.office[a].who=m->id;pub(trial);
          CHECK(courtIncome::pay(player(0),140)==expectedBase+20*(11-band(w,a)));
          if(rank==1&&band(w,a)==1){
             CHECK((CourtPayFixture(player(0),0x2e,140)>>32)==400);
             CHECK(keyOf(player(0))==single[w][k]);
             std::swap(m->old,m->extra);pub(trial);
             CHECK(keyOf(player(0))==single[w][k]);
          }
          dualSort+=2;
       }
    }
    CHECK(courtIncome::pay(men[0],77)==77);
    player(0)[0xe0]=3;CHECK(courtIncome::pay(player(0),140)==140&&keyOf(player(0))==72);player(0)[0xe0]=1;
    ready=0;CHECK(keyOf(player(0))==72);ready=1;
    listTitle::sortEnabled=0;CHECK(keyOf(player(0))==72);listTitle::sortEnabled=1;
    pub(all);CHECK(gradeOf(keyOf(player(0)))==11);
    // Walk the actual UI in order for each equal grade and command cap.
    int last[11][2]{},duplicates=0;
    for(int tabNo=0;tabNo<5;tabNo++){
       int prev=0;
       for(int k:groupList(all)[tabNo].seats){
          if(!k)break;
          int g=band(w,k);int& prior=last[g][g==1?0:int(martial(w,k))];
          if(prev&&all.title(k)==all.title(prev)){
             CHECK(single[w][k]==prior);
             auto d=all;
             d.men[0].old=prev;d.men[1].old=k;
             d.office[prev].who=ids[0];d.office[k].who=ids[1];
             d.men[0].name=L"한수";d.men[1].name=L"관우";pub(d);
             CHECK(keyOf(player(1))<keyOf(player(0)));
             std::swap(d.men[0].name,d.men[1].name);pub(d);
             CHECK(keyOf(player(0))<keyOf(player(1)));
             ++duplicates;
          }else if(w==3&&k==1)CHECK(single[w][1]<single[w][3]);
          else CHECK(single[w][k]>prior);
          prior=single[w][k];prev=k;
       }
    }
    CHECK(duplicates==(w==2?2:1));pub(all);
    CHECK(keyOf(men[0])==men[0][0xe7]);
    headquarters::payOnline=0;CHECK(courtIncome::pay(player(0),140)==140);headquarters::payOnline=1;
 }
 CHECK(payrollTests==1200);
 std::sort(byCap.begin(),byCap.end());
 for(size_t i=1;i<byCap.size();++i){
    CHECK(byCap[i-1].second<=byCap[i].second);
    if(byCap[i-1].second!=byCap[i].second)CHECK(byCap[i-1].first<byCap[i].first);
 }
 int lastShu=0;
 for(int k:{14,78,116,52,53,54,55,56,58,59,57,39,40,41,42,43,44,45,46,47,120}){
    CHECK(single[0][k]>lastShu);lastShu=single[0][k];
 }
 puts("PASS list order: Shu 7 first, 18k then 10k before 17k, four layouts, 5 duplicate pairs both names, 400 grade/cap keys");
 CHECK(sortedGrades.size()==400&&dualSort==408);
 std::stable_sort(sortedGrades.begin(),sortedGrades.end(),[](auto a,auto b){return a.first<b.first;});
 for(size_t i=1;i<sortedGrades.size();i++)CHECK(sortedGrades[i-1].second<=sortedGrades[i].second);
 std::stable_sort(sortedGrades.begin(),sortedGrades.end(),[](auto a,auto b){return a.first>b.first;});
 for(size_t i=1;i<sortedGrades.size();i++)CHECK(sortedGrades[i-1].second>=sortedGrades[i].second);
 puts("PASS officer-list 400 posts in both directions, 408 dual orders, dismissal, original ID, ruler, foreign, disabled and R43 fallback");
 puts("PASS 400 salaries x 3 trait inputs via ASM, 800 seat sums, 612 dual pay checks, 48 order levels and non-ruler district controls");
 {
    auto q=emptyCourt;q.ruler=521;q.unlock();put<WORD>(fac,16,521);
    put<int>(baseImage,0x1a4b5e8,15000);
    for(int n=0;n<=11;n++){
      if(n)CHECK(change(q,{7,521,0,headquarters::panel(0,1).seats[11-n],ids[n]}));
      pub(q);
      int lv=expected[n];
      CHECK(shu::teams[0].count==n&&shu::teams[0].level()==lv);
      CHECK(courtIncome::home(fac,turn,player(0))==100+lv*5);
      CHECK(courtIncome::forecast(fac,turn,player(0),10,0)==200+lv*10);
      auto pair=CourtScoutFixture(fac,player(0),200);
      CHECK(int(pair>>32)==200+lv*10&&int(pair)==1);
      CHECK(int(CourtScoutFixture(turn,player(0),200)>>32)==200);
      for(int i=1;i<12;i++){
         CHECK(bureau::level(player(i),ids[i],2)==0);
         CHECK(sortie(i,70)==70);
      }
      CHECK(bureau::level(player(0),ids[0],2)==0);
    }
    put<int>(corps[0],0x24,2897);CHECK(courtIncome::home(fac,turn,player(0))==103);put<int>(corps[0],0x24,0);
    CHECK(courtIncome::increase(14980,5,15000)==15000);
    CHECK(courtIncome::increase(-50,5,15000)==-50);
    CHECK(courtIncome::increase(0,5,15000)==0);
    puts("PASS Wei 11 intelligence, archive alone, both spy rewards, nonmember source, scout ASM, caps and no morale");
 }
 {
    {
       auto board=emptyCourt;board.ruler=945;board.unlock();put<WORD>(fac,16,945);
       for(int n=0;n<=13;n++){
           if(n)CHECK(change(board,{7,945,0,headquarters::panel(2,0).seats[n-1],ids[n]}));
           pub(board);const int expected=n?1+4*n/13:0;
           CHECK(shu::teams[2].count==n&&shu::teams[2].level()==expected&&secretariat::level(fac)==expected);
           if(n>=12)CHECK(shu::teams[2].includes(ids[12])&&bureau::level(player(12),ids[12],3)==0);
       }
       CHECK(change(board,{7,945,98,0,ids[12]}));pub(board);
       CHECK(shu::teams[2].count==12&&secretariat::level(fac)==4&&!shu::teams[2].includes(ids[12]));
       puts("PASS Shu secretariat 0-13, palace post and censor included, remove chamberlain drops 5 to 4");
    }
    int w=0;auto q=emptyCourt;q.ruler=945;q.unlock();put<WORD>(fac,16,945);
    int chief=generalAt(w,0);
    CHECK(change(q,{7,945,0,chief,ids[0]})&&designate(q,openRequest(q,chief)));
    BYTE region[0x100]{};region[0x78]=7;put<WORD>(region,0x36,ids[33]);
    put<WORD>(unit,0x2a,cell);put<P>(live.world,cellSlot,tile);put<P>(live.world,kindSlot,terrain);
    for(int i=0;i<=15;i++){
       if(i)CHECK(change(q,{7,945,0,headquarters::panel(0,w).seats[i-1],ids[13+i]}));
       if(i&&i<12)CHECK(change(q,{7,945,0,headquarters::panel(5,w).seats[i-1],ids[i]}));
       pub(q);
       int command=1+4*std::min(12,i+1)/12,pm=i?1+4*i/15:0;
       CHECK(shu::teams[0].count==i&&shu::teams[0].level()==pm);
       if(i>=8)CHECK(bureau::level(player(21),ids[21],2)==0);
       if(i>=13)CHECK(bureau::level(player(26),ids[26],2)==0);
       CHECK(sortie(0,80)==80&&sortie(14,80)==80&&bureau::level(player(14),ids[14],2)==0);
       for(int kind=0;kind<=1;kind++){
          CHECK(hanAbsence::apply(region,player(33),200,2,kind)==100);
          region[0x78]=8;CHECK(hanAbsence::apply(region,player(33),200,2,kind)==100);region[0x78]=7;
       }
       for(int wet:{0,2,0}){
         terrain[0x2c]=BYTE(wet|0x80);
         for(int j=0;j<30;j++){
             const int a=0;
             const int d=0;
             CHECK(measure(j)==100.f+d);
             CHECK(wuEffects::attack<0>(100,unit,nullptr,turn,1,6)==100.f+a);
         }
       }
    }
    Request replace{7,945,0,headquarters::panel(0,0).seats[0],ids[0]};replace.incumbent=ids[14];CHECK(change(q,replace));
    pub(q);terrain[0x2c]=0;
    CHECK(sortie(0,70)==70&&bureau::level(player(0),ids[0],2)==0&&bureau::level(player(0),ids[0],0)==0);
    CHECK(measure(0)==100.f&&wuEffects::attack<0>(100,unit,nullptr,turn,1,6)==100.f);
    CHECK(courtIncome::pay(player(0),10)==400);
    CHECK(hanAbsence::relieved(100,50,50)==75&&hanAbsence::relieved(100,50,10)==55);
    
    #include "MarchCases.h"
    puts("PASS No legacy Shu attack, PM defense or personal intelligence, embark/disembark, absence both, no dual morale, combined salary");
 }
#include "CommandCases.h"
#include "ForceCourtCases.h"
 return 0;
 }
}

