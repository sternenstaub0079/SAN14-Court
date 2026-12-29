#pragma once
#include <cstdio>
#include <set>
namespace shu {
using P=unsigned char*;
static const S14_CoreAPI* api{};
static P image{};
static S root;
template<class T> static T field(P p,size_t n){return *reinterpret_cast<T*>(p+n);}
template<class T> static T fn(size_t n){return reinterpret_cast<T>(image+n);}
#ifdef COURT_FIXTURE
static bool valid(P p){return p!=nullptr;}
#else
static bool valid(P p){return p&&fn<BYTE(*)(P)>(0x331780)(p)!=0;}
#endif
struct Context{P world,force,clock;int fid,ruler,count;P* people;};
static bool session(Context& c,bool requireSupported=true){
 if(!api||!image)return false;
 c.world=field<P>(image,0x2780F60);
 if(!c.world)return false;
 c.clock=field<P>(c.world,0x871e8);
 if(!c.clock)return false;
 c.fid=field<BYTE>(c.clock,0x3a);
 if(c.fid<1||c.fid>=0x33)return false;
 c.force=field<P>(c.world,0xdf30+c.fid*8);
 if(!valid(c.force))return false;
 c.ruler=field<WORD>(c.force,0x10);
 return requireSupported?supported(c.ruler):c.ruler>0&&c.ruler<=6000;
}
static bool route(){
 Context c{};bool ok=false;
 __try{ok=session(c);}__except(EXCEPTION_EXECUTE_HANDLER){note("shu-session-error");return false;}
 char buf[90];std::snprintf(buf,sizeof(buf),"court-route force=%d ruler=%d selected=%d",c.fid,c.ruler,int(ok));note(buf);
 return ok;
}
static S nameOf(P p){
 wchar_t a[8]{},b[8]{};memcpy(a,p+0x12,14);memcpy(b,p+0x20,14);return S(a)+b;
}
static int dateAt(const Context& c){return int(field<WORD>(c.clock,0x34))*10000+int(field<BYTE>(c.clock,0x36))*100+field<BYTE>(c.clock,0x37);}
static int countOwned(const Context& c,bool (&ownCorps)[52]){
 int total=0;
 for(int id=1;id<52;++id){
   P unit=field<P>(c.world,0xE0D0+id*8);
   ownCorps[id]=valid(unit)&&field<BYTE>(unit,0x10)==c.fid;
 }
 for(int i=1;i<=46;++i){
    P city=field<P>(c.world,0xDD38+i*8);
    if(!city)continue;
    int corps=field<BYTE>(city,0x30);
    if(corps<52&&ownCorps[corps])++total;
 }
 return total;
}
// R43 CE uses the ruler's registered home, even while his unit is away.
// Keep game pointers entirely on the strategy thread, never in Book or Request.
static constexpr int crownPrice=defaultCrownCost;
struct Treasury {
 P city=nullptr;
 int id=0,gold=-1;
 wchar_t name[5]{};
};
static bool treasuryAt(const Context& c,Treasury& t){
 __try{
   if(!api||!api->Readable||!c.people||c.ruler<1||c.ruler>=c.count)return false;
   P ruler=c.people[c.ruler];
   if(!ruler||!api->Readable(ruler,0xe4)||field<WORD>(ruler,0x10)!=c.ruler)return false;
   int id=field<WORD>(ruler,0xe2);
   if(id<1||id>46)return false;
   P city=field<P>(c.world,0xdd38+8*id);
   if(!city||!api->Readable(city,0x50)||field<WORD>(city,0x4e)!=id)return false;
   int corps=field<BYTE>(city,0x30);
   if(corps<1||corps>=52)return false;
   auto army=field<P>(c.world,0xe0d0+8*corps);
   if(!valid(army)||field<BYTE>(army,0x10)!=c.fid)return false;
   if(reinterpret_cast<uintptr_t>(city+0x34)%alignof(LONG))return false;
   t.gold=field<LONG>(city,0x34);if(t.gold<0)return false;
   memcpy(t.name,city+0x12,4*sizeof(wchar_t));if(!t.name[0])return false;
   t.city=city;t.id=id;return true;
 }__except(EXCEPTION_EXECUTE_HANDLER){courtDiag::caught("caught-Runtime",GetExceptionCode());return false;}
}
#include "BaseStats.h"
#include "CourtTreasury.h"
#include "KingdomBridge.h"
struct ScanTimes{LONG64 begin{},session{},treasury{},setup{},people{},ready{};};
static bool readRoster(Book& b,Context& c,ScanTimes* times=nullptr){
 if(times)times->begin=perfTick();
 originalStats::Reader condition;
 if(!session(c))return false;
 S14_Limits lim{};
 if(!api->resolved->ReadLimits||api->resolved->ReadLimits(&lim)<0||lim.officer_max<=unsigned(c.ruler)||lim.officer_max>6001)return false;
 c.people=reinterpret_cast<P*>(c.world+lim.person_table);c.count=(int)lim.officer_max;
 if(!api->Readable(c.people,c.count*sizeof(P)))return false;
 auto ruler=c.people[c.ruler];
 if(!valid(ruler)||field<WORD>(ruler,0x10)!=c.ruler){note("ruler-mismatch");return false;}
 b.force=c.fid;b.ruler=c.ruler;b.king=nameOf(ruler);
 if(api->Readable(c.force,0x54))b.advisor=field<WORD>(c.force,0x52);
 b.date=dateAt(c);
 b.crownCost=crownPrice;
 if(times)times->session=perfTick();
 kingdomBridge::read(c,b);
 if(times)times->treasury=perfTick();
 readTreasury(c,b,times!=nullptr);
 // Read original rank as the starting minimum; native promotions do not grant mod ranks.
 b.native=field<BYTE>(c.force,0x47);b.floor=titles::base(b.native);b.initial=b.floor;b.crown=b.floor==4;
 bool ownCorps[52]{};
 b.cities=countOwned(c,ownCorps);
 b.men.reserve(std::min(128,c.count));
 originalStats::ReadSpan stats;
 if(times)times->setup=perfTick();
 for(int i=1;i<c.count;++i){
   auto p=c.people[i];
   if(!p||p==ruler||field<BYTE>(p,0xe6)<2||field<BYTE>(p,0xe6)>4)continue;
   int corps=field<BYTE>(p,0xe0);
   if(corps>=52||!ownCorps[corps]||!valid(p))continue;
   if(field<WORD>(p,0x10)!=i){note("officer-id-mismatch");return false;}
   Man m{i,0,field<short>(p,0x1BE),field<BYTE>(p,0xe8),true,nameOf(p)};
   // CE KO officer base abilities, byte fields in the same record as loyalty.
   if(stats.readable(p+0xEC,5))for(int z=0;z<5;++z)m.stats[z]=field<BYTE>(p,0xEC+z);
   if(!b.realm())condition.extract(m,p);
   if(!m.name.empty())b.men.push_back(std::move(m));
 }
 if(times)times->people=perfTick();
 if(b.cities<1||b.king.empty()){note("city-or-name-unavailable");return false;}
 b.unlock();b.sortList();b.ok=true;if(times)times->ready=perfTick();return true;
}
static bool guarded(Book& b,Context& c,ScanTimes* times=nullptr){
 __try{return readRoster(b,c,times);}__except(EXCEPTION_EXECUTE_HANDLER){note("roster-read-error");return false;}
}
static S legacyPath(int n,bool w=false){return root+(w?L"\\Wei":L"\\Shu")+std::to_wstring(n)+L".dat";}
static S v2Path(int n,bool w=false){return root+(w?L"\\Wei160_":L"\\Shu160_")+std::to_wstring(n)+L".dat";}
static S v3Path(int n,bool w=false){return root+(w?L"\\Wei161_":L"\\Shu161_")+std::to_wstring(n)+L".dat";}
static S pathC(int n,bool w=false){return root+(w?L"\\Wei100C_":L"\\Shu100C_")+std::to_wstring(n)+L".dat";}
static S oldBoardPath(int n,int w=0){return root+(w==3?L"\\Han100A_":w==2?L"\\Wu100A_":w?L"\\Wei100D_":L"\\Shu100D_")+std::to_wstring(n)+L".dat";}
static S path(int n,int w=0){return root+(w==3?L"\\Han100B_":w==2?L"\\Wu100B_":w?L"\\Wei100E_":L"\\Shu100F_")+std::to_wstring(n)+L".dat";}
static S shu061Path(int n){return root+L"\\Shu100E_"+std::to_wstring(n)+L".dat";}
static S secondHundredPath(int n){return root+L"\\Shu100B_"+std::to_wstring(n)+L".dat";}
static S firstHundredPath(int n){return root+L"\\Shu100_"+std::to_wstring(n)+L".dat";}
static S v4Path(int n,bool w=false){return root+(w?L"\\WeiDual_":L"\\ShuDual_")+std::to_wstring(n)+L".dat";}
static bool logDevelopment=true;
static void configure(){
 root=fileName;root.resize(root.find_last_of(L'\\'));root+=L"\\ShuCourt";
 const auto ini=root+L"\\Rules.ini";
 logDevelopment=GetPrivateProfileIntW(L"Han",L"DevelopmentLog",1,ini.c_str())!=0;
 auto get=[&](const wchar_t*k,int def){return int(GetPrivateProfileIntW(L"Cities",k,def,ini.c_str()));};
 if(!titles::configure(get(L"Marquis",3),get(L"Duke",6),get(L"King",10)))note("invalid-thresholds-defaults-used");
}
static bool loadRecord(int slot,Record& r,int w=0){
 if(slot<0||slot>5)return false;
 auto openFile=[](const S& p){return CreateFileW(p.c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);};
 auto f=openFile(path(slot,w));
 // No new save yet: read the previous 97-seat Shu slot without writing to it.
 if(f==INVALID_HANDLE_VALUE&&!w&&GetLastError()==ERROR_FILE_NOT_FOUND)
    f=openFile(shu061Path(slot));
 if(f!=INVALID_HANDLE_VALUE){
    Record data{};DWORD bytes=0;
    const bool ok=GetFileSize(f,nullptr)==sizeof(data)&&ReadFile(f,&data,sizeof(data),&bytes,nullptr)&&bytes==sizeof(data)&&normalizeBoard(data)&&nation(data.ruler)==w;
    CloseHandle(f);if(ok)r=data;else courtDiag::badSlot(slot,w);return ok;
 }
 if(GetLastError()!=ERROR_FILE_NOT_FOUND){if(GetLastError()!=ERROR_PATH_NOT_FOUND)note("court-record-access");return false;}
 f=openFile(oldBoardPath(slot,w));
 if(w>=2&&f==INVALID_HANDLE_VALUE)return false;
 bool oldC=false;
 if(f==INVALID_HANDLE_VALUE&&GetLastError()==ERROR_FILE_NOT_FOUND){
   f=openFile(pathC(slot,w));oldC=f!=INVALID_HANDLE_VALUE;
 }
 int version=5;bool firstHundred=false,secondHundred=false,oldWei=false,weiB=false;
 if(f==INVALID_HANDLE_VALUE&&GetLastError()==ERROR_FILE_NOT_FOUND&&w){
   f=openFile(root+L"\\Wei100B_"+std::to_wstring(slot)+L".dat");weiB=f!=INVALID_HANDLE_VALUE;
 }
 if(f==INVALID_HANDLE_VALUE&&GetLastError()==ERROR_FILE_NOT_FOUND&&w){
   f=openFile(root+L"\\Wei100_"+std::to_wstring(slot)+L".dat");oldWei=f!=INVALID_HANDLE_VALUE;
 }
 if(f==INVALID_HANDLE_VALUE&&GetLastError()==ERROR_FILE_NOT_FOUND&&!w){
   f=openFile(secondHundredPath(slot));secondHundred=f!=INVALID_HANDLE_VALUE;
 }
 if(f==INVALID_HANDLE_VALUE&&GetLastError()==ERROR_FILE_NOT_FOUND&&!w){
   f=openFile(firstHundredPath(slot));firstHundred=f!=INVALID_HANDLE_VALUE;
 }
 if(f==INVALID_HANDLE_VALUE&&GetLastError()==ERROR_FILE_NOT_FOUND){f=openFile(v4Path(slot,w));version=4;}
 if(f==INVALID_HANDLE_VALUE&&GetLastError()==ERROR_FILE_NOT_FOUND){f=openFile(v3Path(slot,w));version=3;}
 if(f==INVALID_HANDLE_VALUE&&GetLastError()==ERROR_FILE_NOT_FOUND){f=openFile(v2Path(slot,w));version=2;}
 if(f==INVALID_HANDLE_VALUE&&GetLastError()==ERROR_FILE_NOT_FOUND){f=openFile(legacyPath(slot,w));version=1;}
 if(f==INVALID_HANDLE_VALUE)return false;
 DWORD n=0;Record tmp{};bool ok=false;
 if(version==2){
   unsigned char bytes[v2Bytes]{};
   ok=GetFileSize(f,nullptr)==v2Bytes&&ReadFile(f,bytes,v2Bytes,&n,nullptr)&&n==v2Bytes&&decodeV2(bytes,tmp);
 }else if(version==1){
   unsigned char bytes[oldBytes]{};
   ok=GetFileSize(f,nullptr)==oldBytes&&ReadFile(f,bytes,oldBytes,&n,nullptr)&&n==oldBytes&&decodeLegacy(bytes,tmp);
 }else{
   ok=GetFileSize(f,nullptr)==sizeof(tmp)&&ReadFile(f,&tmp,sizeof(tmp),&n,nullptr)&&n==sizeof(tmp)&&(version==3?upgradeV3(tmp):version==4?upgradeV4(tmp):(firstHundred||secondHundred)?importFirstHundred(tmp,secondHundred):weiB?importWeiB(tmp):oldWei?importWeiHundred(tmp):oldC?importC(tmp):importBoard(tmp));
 }
 CloseHandle(f);
 if(!ok||nation(tmp.ruler)!=w){courtDiag::badSlot(slot,w);return false;}
 r=tmp;return true;
}
#include "Loyalty.h"
#ifdef COURT_FIXTURE
static bool simulateCommitFailure=false;
#endif
static bool storeRecord(int slot,const Record& r,CrownPayment* payment=nullptr,LoyaltyBatch* batch=nullptr,kingdomBridge::Change* title=nullptr){
 if(payment&&!title)return false;
 if(title&&(slot||batch||!r.declared||!title->request||title->request->ruler!=r.ruler||
    !kingdoms::action(title->request->event)||(payment!=nullptr)!=(title->request->event==1)||
    (payment&&(payment->order!=title->request||payment->ctx!=title->ctx||payment->shown!=title->shown))))return false;
 if(batch&&(payment||slot))return false;
 if(slot<0||slot>5||!intact(r))return false;
 if(payment&&(slot||!r.declared||r.ruler!=payment->order->ruler))return false;
 CreateDirectoryW(root.c_str(),nullptr);
 const int w=nation(r.ruler);const S file=path(slot,w);S tmp=file+L"."+std::to_wstring(GetCurrentProcessId())+L".tmp";
 if(GetFileAttributesW(file.c_str())!=INVALID_FILE_ATTRIBUTES){
    Record before{};if(!loadRecord(slot,before,w))return false;
 }
 // Stage and verify the whole mod record before changing a single unit of city gold.
 auto f=CreateFileW(tmp.c_str(),GENERIC_WRITE|GENERIC_READ,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
 if(f==INVALID_HANDLE_VALUE)return false;
 DWORD n=0;Record check{};
 bool ok=WriteFile(f,&r,sizeof(r),&n,nullptr)&&n==sizeof(r)&&FlushFileBuffers(f)&&
         SetFilePointer(f,0,nullptr,FILE_BEGIN)==0&&ReadFile(f,&check,sizeof(check),&n,nullptr)&&
         n==sizeof(check)&&intact(check)&&!memcmp(&r,&check,sizeof(r));
 CloseHandle(f);
 if(!ok){DeleteFileW(tmp.c_str());return false;}
 if(title&&!title->apply()){
    title->stale=true;title->revert();DeleteFileW(tmp.c_str());return false;
 }
 if(payment&&!payment->debit()){
    payment->stale=true;title->revert();DeleteFileW(tmp.c_str());return false;
 }
 if(batch&&!batch->apply()){
   batch->stale=true;batch->rollback();DeleteFileW(tmp.c_str());return false;
 }
 bool committed=
#ifdef COURT_FIXTURE
    !simulateCommitFailure&&
#endif
    MoveFileExW(tmp.c_str(),file.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)!=0;
 if(!committed){
   if(batch)batch->rollback();
   if(title)title->revert();
   if(payment&&!payment->refund()){payment->refundFailed=true;note("crown-refund-failed");}
   DeleteFileW(tmp.c_str());return false;
 }
 return true;
}
// Only automatic staffing needs the automatic slot. Manual slots are read
// on demand by the records dialog. Actual load/save always revalidates on disk.
static void automaticSummary(Book& b){
 if(!b.ok||b.filled())return;
 Record v{};b.logs[0]=loadRecord(0,v,b.realm())?summary(v):L"";
}
static void list(Book& b){
 for(int i=0;i<=5;++i){Record v{};b.logs[i]=loadRecord(i,v,b.realm())?summary(v):L"";}
}
static SRWLOCK lock=SRWLOCK_INIT;
// Publish the native-detail identity together with the roster under the same lock.
// Explicit new-scenario initialization can link an empty court. Never guess a disk slot.
static P detailWorld{},detailClock{},detailForce{};
static bool detailLinked=false;
static Book published;
// The native list may keep several returned pointers and repaint out of order.
// Intern only catalogue strings, never player names or per-save data. No erase.
// Both detail and list read the same committed, immutable labels by officer ID.
static std::set<S> officeLabels;
static const wchar_t* byOfficer[6001]{};
static int capacityById[6001]{};
static WORD payById[6001]{};
static BYTE sortGradeById[6001]{};
static bool bothById[6001]{};
#include "ListOrder.h"
static void indexTitles(const Book& b){
 std::fill_n(byOfficer,6001,nullptr);
 std::fill_n(sortGradeById,6001,0);
 std::fill_n(payById,6001,0);std::fill_n(capacityById,6001,0);std::fill_n(bothById,6001,false);
 if(!detailLinked)return;
 try{
    for(const auto& m:b.men)if(m.id>0&&m.id<6001&&m.id!=b.ruler){
       const int first=b.suspended(m.old)?0:m.old;
       const int second=b.suspended(m.extra)?0:m.extra;
       const int top=commandLimit::governs(b,first,second);
       const int grade=commandLimit::gradeFor(b.realm(),top);
       sortGradeById[m.id]=BYTE(grade);
       listOrder::player[m.id]=listOrder::pairKey(b.realm(),first,second);
       payById[m.id]=WORD(commandLimit::salary(b,first,second));
       capacityById[m.id]=commandLimit::seatLimit(b,top);
       bothById[m.id]=first&&second;
       byOfficer[m.id]=officeLabels.emplace(b.combined(first,second)).first->c_str();
    }
 }catch(...){std::fill_n(byOfficer,6001,nullptr);}
}
// Written only with the court lock held. The advisory bitset keeps unrelated
// officers out of the lookup. Validate the exact board and holders under the lock.
static headquarters::Staff teams[6]{};
static P* teamTable{};
static int teamLimit{};
static volatile LONG wuRecoveryActive{};
static volatile LONG teamBits[6001]{};
static headquarters::MarchPlan playerMarch{};
static commandStaff::Plan playerCommand{};
static void indexTeam(const Book& b,const Context& c){
 teamTable=c.people;teamLimit=c.count;
 BYTE bits[6001]{};
 playerMarch=detailLinked?headquarters::makeMarch(b):headquarters::MarchPlan{};
 playerCommand=detailLinked?commandStaff::make(b):commandStaff::Plan{};
 if(playerCommand.chief){
    if(b.ruler>0&&b.ruler<6001)bits[b.ruler]|=0x40;
    for(auto& m:b.men)if(m.id>0&&m.id<6001)bits[m.id]|=0x40;
 }
 if(playerMarch.chief||(detailLinked&&b.isWu()&&b.tier>=3)){
    if(b.ruler>0&&b.ruler<6001)bits[b.ruler]|=0x80;
    for(const auto& m:b.men)if(m.id>0&&m.id<6001)bits[m.id]|=0x80;
 }
 for(int t:headquarters::panels){
    auto& team=teams[t];
    team=detailLinked?headquarters::collect(b,t):headquarters::Staff{};
    if(team.level()&&teamTable&&teamLimit>0&&teamLimit<=6001)
       for(int id:team.id)if(id>0&&id<teamLimit)bits[id]|=BYTE(1u<<t);
 }
 const bool currentWu=detailLinked&&b.isWu()&&teamTable&&teamLimit>0&&teamLimit<=6001;
 InterlockedExchange(&wuRecoveryActive,currentWu&&b.tier>=3&&teams[0].id[0]!=0);
 for(int j=1;j<6001;j++)if(teamBits[j]!=bits[j])InterlockedExchange(teamBits+j,bits[j]);
}
static void publishBook(Book& b,const Context& c,bool committed){
 const bool continuing=detailLinked&&detailWorld==c.world&&detailClock==c.clock&&detailForce==c.force&&
                       published.force==b.force&&published.ruler==b.ruler&&published.date<=b.date;
 detailLinked=b.ok&&(committed||continuing||b.filled()>0);
 detailWorld=c.world;detailClock=c.clock;detailForce=c.force;
 indexTitles(b);indexTeam(b,c);
 // A change of seat alone cannot affect the name tiebreaker.
 if(b.men.size()!=published.men.size()||
    !std::equal(b.men.begin(),b.men.end(),published.men.begin(),[](const Man& a,const Man& z){
       return a.id==z.id&&a.name==z.name;
    }))listOrder::refreshNames(b);
 listOrder::refreshPositions(b);
 published=std::move(b);
}
static Request order{};static LONG serial{};
static bool pending=false,available=false,hasSession=false;static int originalTier=0;
#include "LoyaltyPreview.h"
static Record current{};
static P world{},clockPtr{};static int lastForce{};
static bool sameSession(const Context& c,int date){
 return hasSession&&world==c.world&&clockPtr==c.clock&&c.fid==lastForce&&date>=current.date&&
                    (c.ruler==current.ruler||(nation(c.ruler)==3&&nation(current.ruler)==3)||(isShu(current.ruler)&&isShu(c.ruler))||(wei::applies(c.ruler)&&wei::applies(current.ruler))||(wu::applies(c.ruler)&&wu::applies(current.ruler)));
}
#include "Scenario.h"
#include "HanDevelopment.h"
#include "Watch.h"
#include "CityRanks.h"
#include "AccessionQueue.h"
#include "AutoCrown.h"
#include "ForceCourts.h"
// Called under the exclusive publication lock, never in a table comparison.
// Include AI and player names in the same ordinal space for mixed lists.
static void listOrder::refreshNames(const Book& user){
 static const Man* rows[6001]{};
 std::fill_n(names,6001,0);
 int n=0;
 auto add=[&](const Book& b){
    for(auto& m:b.men)if(m.id>0&&m.id<=6000&&!names[m.id]){
       names[m.id]=1;rows[n++]=&m;
    }
 };
 add(user);
 if(courts::live)for(auto& h:courts::live->houses)if(h.book.ok)add(h.book);
 std::sort(rows,rows+n,[](const Man* a,const Man* b){
    const int d=a->name.compare(b->name);
    return d?d<0:a->id<b->id;
 });
 for(int i=0;i<n;++i){names[rows[i]->id]=WORD(i+1);rows[i]=nullptr;}
}
static void listOrder::refreshPositions(const Book& user){
 struct Row {unsigned key;int id;};
 static Row rows[6001];static unsigned seen[6001];static unsigned rev=0;
 ++rev;if(!rev){std::fill_n(seen,6001,0);++rev;}
 int n=0;
 auto add=[&](const Book& b,bool ai){
  for(auto& m:b.men)if(m.id>0&&m.id<=6000&&seen[m.id]!=rev){
   unsigned pos=ai?courts::live->index[m.id].position:player[m.id];
   if(!pos)continue;
   seen[m.id]=rev;rows[n++]={pos*nameStride+names[m.id],m.id};
  }
 };
 if(detailLinked)add(user,false);
 if(courts::live)for(auto& h:courts::live->houses)if(h.book.ok)add(h.book,true);
 std::sort(rows,rows+n,[](const Row& a,const Row& b){return a.key<b.key;});
 hasRows=n>0;std::fill_n(ordinal,6001,0);
 for(int j=0;j<n;j++)ordinal[rows[j].id]=WORD(j+1);
}
static Book fetch(Context& c,ScanTimes* times=nullptr){
 Book b;
 if(!guarded(b,c,times)){b=Book{};b.info=L"세력 정보 확인 실패 · 변경 잠금";return b;}
 if(b.isHan()){b.hanOpening=cityRanks::firstDay(c,b.date);b.unlock();}
 const bool same=sameSession(c,b.date);
 if(same){b.initial=originalTier;restore(b,current);}
 else {
   if(last.continues(c,b.date)){
     b.floor=b.initial=baseTier;b.crown=baseTier==4;b.unlock();
   }
   b.info=L"기존 인사는 관제 기록에서 불러오십시오.";}
 return b;
}
namespace saveLink {static void sample(const Record* update=nullptr,bool baseline=false);}
static void keep(const Book& b,const Context& c){
 if(!b.ok)return;
 baseline(b,c);current=snapshot(b);saveLink::sample(&current);hasSession=true;world=c.world;clockPtr=c.clock;lastForce=c.fid;originalTier=b.initial;
}
static void report(const Book& b,const char* action=nullptr,CourtLog* deferred=nullptr){
 CourtLog local;CourtLog& log=deferred?*deferred:local;if(action)log.add(action);
 if(b.ok&&supported(b.ruler)){
    if(b.hasHead()){
       const auto h=commandStaff::make(b);const auto p=h.nominal();
       char text[146]{};
       std::snprintf(text,sizeof text,"command-plan base=%d radius=%d army=%d admin=%d eff=%d",h.base,p.range,p.military,p.admin,p.eff);
       log.add(text);
    }
    if(!b.realm()&&!b.locked()){
       char text[90]{};std::snprintf(text,sizeof text,"strategy-plan bp=%d",headquarters::makeMarch(b).nominal());log.add(text);
    }
    for(int t:headquarters::panels){
       if(t==5||!headquarters::capacity(t,b.realm()))continue;
       const auto staff=headquarters::collect(b,t);char line[144]{};
       std::snprintf(line,sizeof(line),"court-buff tab=%d filled=%d seats=%d chief=%d level=%d",
             t,staff.count,headquarters::capacity(t,b.realm()),headquarters::needsChief(t)?staff.id[0]:0,staff.level());
       log.add(line);
    }
 }
 int ratings=0;for(const auto& m:b.men)ratings+=m.measured();
 char buf[220]{};std::snprintf(buf,sizeof(buf),"%s-roster ruler=%d native=%d floor=%d cities=%d tier=%d open=%d people=%zu filled=%d ready=%d ratings=%d employed=%d",b.isHan()?"han":b.isWu()?"wu":b.isWei()?"wei":"shu",b.ruler,b.native,b.floor,b.cities,b.tier,b.capacity(),b.men.size(),b.filled(),int(b.ok),ratings,b.people());log.add(buf);if(!deferred)log.flush();
}
// This callback runs before the native strategy UI, never on a detail/list read.
// A fresh court starts in memory only. Preserve the user's previous automatic slot.
static volatile LONG warmSignal{},warmEpoch{};
static int startupNotice=-1,startupAttempts=0;
static S scenarioCaption(int count){
 return L"시나리오 자동임명 "+std::to_wstring(count)+L"명 완료  ·  겸직은 수동 임명";
}
static StatusSample startupBoard{};
static void resetBoard(){
 cityRanks::reset();courts::publish(nullptr);ceremonies::clear();
 publishAccess({},0,false);
 last={};baseTier=lastTier=0;hasSession=false;current={};
 world=clockPtr=nullptr;lastForce=originalTier=0;startupNotice=-1;startupAttempts=0;startupBoard={};
 AcquireSRWLockExclusive(&mailLock);head=used=0;ReleaseSRWLockExclusive(&mailLock);
 AcquireSRWLockExclusive(&lock);
 InterlockedIncrement(&warmEpoch);InterlockedExchange(&warmSignal,0);estimateBox.clear();pending=available=detailLinked=false;detailWorld=detailClock=detailForce=nullptr;
 published=Book{};indexTeam(published,{});
 ReleaseSRWLockExclusive(&lock);
}
// Refresh appointments when the turn, ownership count or ruler changes. The
// scenario and save-load signals reset the session before this runs.
static void familySuccession(const Context& context,const StatusSample& sample){
 if(!hasSession||(current.ruler==context.ruler&&current.date==sample.date&&current.cities==sample.cities)||
    !sameSession(context,sample.date)||context.force!=detailForce)return;
 Context c{};Book b;
 if(!guarded(b,c)||!sample.continues(c,b.date)||b.date!=sample.date||b.cities!=sample.cities||
    !sameSession(c,b.date))return;
 b.initial=originalTier;
 if(b.isHan())b.hanOpening=cityRanks::firstDay(c,b.date);
 if(!restore(b,current))return;
 const int old=current.ruler;
 AcquireSRWLockExclusive(&lock);
 if(pending||available||!detailLinked||published.ruler!=old||published.force!=c.fid){
    ReleaseSRWLockExclusive(&lock);return;
 }
 // Leave promotion announcements to observe() after this refresh.
 if(old!=c.ruler)keep(b,c);else {current=snapshot(b);saveLink::sample(&current);}
 publishBook(b,c,true);
 ReleaseSRWLockExclusive(&lock);
 if(old==c.ruler)return;
 char log[96];std::snprintf(log,sizeof(log),"%s-succession previous=%d ruler=%d",nation(c.ruler)==3?"han":isShu(c.ruler)?"shu":wu::applies(c.ruler)?"wu":"wei",old,c.ruler);
 note(log);
}
#include "SaveLink.h"
static void onBoard(const Context& context,const StatusSample& sample){
 using scenario::Signal;
 const auto signal=scenario::journal.poll();
 saveLink::sample(nullptr,signal!=Signal::none);
 if(signal!=Signal::none){
   resetBoard();
 }
 cityRanks::observe(context,sample.date,signal);
 courts::observe(context,sample.date);
 development::sample(context,sample.date,signal);
 if(signal!=Signal::none){
   if(signal==Signal::load){if(!saveLink::recover(context,sample))note("scenario-save-manual");return;}
   if(!supported(context.ruler)){note("scenario-original-ruler");return;}
   startupBoard=sample;startupAttempts=4;
 }
 if(!startupAttempts){familySuccession(context,sample);return;}
 if(!startupBoard.continues(context,sample.date)||startupBoard.date!=sample.date){
   startupAttempts=0;note("scenario-board-changed");return;
 }
 --startupAttempts;
 Context c{};Book b;
 if(!guarded(b,c)||!b.ok||!sample.continues(c,b.date)||b.date!=sample.date||b.cities!=sample.cities){
    if(!startupAttempts)note("scenario-roster-unavailable");
    return;
 }
 if(b.isHan()){b.hanOpening=cityRanks::firstDay(c,b.date);b.unlock();}
 const auto plan=planStaff(b,0,2);
 const int count=staffCount(plan);
 if((count&&!staffApply(b,plan))||b.filled()!=count||b.people()!=count||!intact(snapshot(b))){
   startupAttempts=0;note("scenario-staff-invalid");return;
 }
 startupAttempts=0;startupNotice=count;
 keep(b,c);report(b);
 char msg[160]{};
 std::snprintf(msg,sizeof(msg),"scenario-auto ruler=%d tier=%d open=%d people=%zu assigned=%d",b.ruler,b.tier,b.capacity(),b.men.size(),count);
 AcquireSRWLockExclusive(&lock);publishBook(b,c,true);
 InterlockedExchange(&warmSignal,1);ReleaseSRWLockExclusive(&lock);
 if(wake)SetEvent(wake);
 note(msg);
}
static void start(LONG gen,CourtLog* deferred=nullptr){
 ScanTimes scan{};
 InterlockedExchange64(&beginRead,perfTick());
 Context c{};Book b=fetch(c,&scan);
 const auto fetched=perfTick();InterlockedExchange64(&endRead,fetched);
 if(deferred&&scan.ready){
    char msg[232]{};
    std::snprintf(msg,sizeof msg,"court-scan setup_ms=%.2f officers_ms=%.2f sort_ms=%.2f restore_ms=%.2f base_ms=%.2f kingdom_ms=%.2f cities_ms=%.2f",
       courtTiming::ms(scan.setup-scan.begin),courtTiming::ms(scan.people-scan.setup),
       courtTiming::ms(scan.ready-scan.people),courtTiming::ms(fetched-scan.ready),courtTiming::ms(scan.session-scan.begin),
       courtTiming::ms(scan.treasury-scan.session),courtTiming::ms(scan.setup-scan.treasury));
    deferred->add(msg);
 }
 if(b.ok&&startupNotice>=0){
   if(sameSession(c,b.date))b.info=scenarioCaption(startupNotice);
   startupNotice=-1;
 }
 startupAttempts=0;
 if(sameSession(c,b.date)||b.filled())keep(b,c);
 automaticSummary(b);report(b,nullptr,deferred);
 InterlockedExchange64(&endPrep,perfTick());
 AcquireSRWLockExclusive(&lock);serial=gen;estimateBox.clear();pending=false;available=true;publishBook(b,c,false);ReleaseSRWLockExclusive(&lock);
}
static bool send(LONG gen,const Request& r){
 AcquireSRWLockExclusive(&lock);
 bool yes=gen==serial&&!available&&!pending&&published.ok&&!published.readOnly&&r.force==published.force&&r.ruler==published.ruler&&
     (r.event? (r.event==army::event&&r.armyProof&&army::matches(published,r))||(kingdoms::action(r.event)&&legalName(published,r))||(r.event>=2&&r.event<=4)||releaseMatches(published,r)||canOpen(published,r)||(r.event==5&&staffCount(r)>0&&r.basis==staffingBasis(published)):permitted(published,r));
 if(yes){estimateBox.clear();order=r;pending=true;}
 ReleaseSRWLockExclusive(&lock);return yes;
}
static LONG playerCeremony=0;
static bool receive(LONG gen,Book& out,bool* ceremony=nullptr){
 AcquireSRWLockExclusive(&lock);
 bool yes=gen==serial&&available;
 if(yes){
    out=published;available=false;
    if(ceremony)*ceremony=gen!=0&&playerCeremony==gen;
    playerCeremony=0;
 }
 ReleaseSRWLockExclusive(&lock);return yes;
}
static bool tick(LONG gen){
 AcquireSRWLockExclusive(&lock);
 if(!pending&&serial==gen&&estimateBox.queued)return calculateEstimate(gen);
 if(!pending||serial!=gen){ReleaseSRWLockExclusive(&lock);return false;}
 Request x=order;pending=false;
 ReleaseSRWLockExclusive(&lock);
 Context c{};Book b=fetch(c);bool ok=false;
 if(b.ok&&x.force==b.force&&x.ruler==b.ruler){
   Book next=b;int dest=0,removedStaff=0;
   if(x.event==2&&x.slot>=1&&x.slot<=5){dest=x.slot;ok=true;}
   if(x.event==3&&x.slot>=0&&x.slot<=5){
      Record rec{};ok=loadRecord(x.slot,rec,b.realm())&&restore(next,rec,&removedStaff);
   }
   if(x.event==4){Record rec{};rec.ruler=b.ruler;rec.date=b.date;rec.floor=b.initial;next.floor=b.initial;rec.checksum=digest(rec);ok=restore(next,rec);}
   if(x.event==han::openEvent)ok=designate(next,x);
   if(x.event==5)ok=staffApply(next,x);
   if(x.event==army::event)ok=army::build(b,x,next);
   if(isRelease(x.event))ok=releaseAll(next,x);
   if(x.event<2||x.event==kingdoms::grant)ok=change(next,x);
   if(ok){
     CrownPayment payment{&c,&b,&x};
     kingdomBridge::Change nameChange{&c,&b,&x};
     LoyaltyBatch edits{};
     const bool staffing=x.event==0||x.event==5||isRelease(x.event)||x.event==army::event;
     if(staffing&&!edits.prepare(c,b,next)){
        note("loyalty-prepare-rejected");ok=false;b.info=L"충성도 계산 확인 실패 · 인사 취소";
     }else if(x.event==army::event&&(!x.armyProof||armyQuote(edits).proof!=x.armyProof)){
       ok=false;b.info=L"충성 예상값 변경 · 인사 취소";
     }else if(storeRecord(dest,snapshot(next),x.event==1?&payment:nullptr,staffing?&edits:nullptr,kingdoms::action(x.event)?&nameChange:nullptr)){
       if(x.nameAfter)note("kingdom-deferred");
       else if(kingdoms::action(x.event)){
          char msg[100]{};
          std::snprintf(msg,sizeof msg,"kingdom-selected ruler=%d kingdom=%d cost=%d",b.ruler,x.country,x.quoteCost);
          note(msg);
       }
       if(x.event==1){
          char receipt[160]{};
          std::snprintf(receipt,sizeof(receipt),"crown-paid ruler=%d home=%d cities=%d gold=%d cost=%d left=%d",b.ruler,b.homeId,payment.paid,b.gold,x.quoteCost,next.gold);
          note(receipt);ceremonies::push(next,false);
       }
       b=std::move(next);
       b.info=x.event==han::openEvent?b.hanName()+L"부 개부 완료  ·  자동 저장":x.event==releaseTabEvent?S(departmentName(b,x.slot))+L" 해임 완료  ·  자동 저장":x.event==releaseEvent?L"전체해임 완료  ·  자동 저장":x.event==5?L"자동임명 "+std::to_wstring(staffCount(x))+L"명 완료 · 자동 저장":x.event==1?L"황제로 즉위했습니다.  ·  세력 금 "+digits(x.quoteCost)+L" 지출":x.event==2?L"관제 기록 저장 완료":x.event==3?L"관제 기록 불러오기 완료":x.event==4?L"새 관제 시작":x.to==0?L"해임 완료 · 자동 저장":x.incumbent?L"교체 완료 · 자동 저장":L"임명 완료 · 자동 저장";
       if(x.event==5&&!b.realm()&&(x.slot==4||x.slot==5))b.info.clear();
       if(x.event==kingdoms::grant)b.info=L"국호 "+kingdoms::label(x.country)+L"  ·  추가 지출 없음";
       if(x.event==army::event)b.info=L"군부 인사 완료 · 자동 저장";
       if(removedStaff)b.info=L"기록 불러오기 완료 · 군직 유지 · 위계 충돌 속관 "+std::to_wstring(removedStaff)+L"석 해임";
       if(staffing)edits.complete(b);
     }else{
       ok=false;
       if(nameChange.stale)note("kingdom-choice-stale");
       else if(!edits.failed&&!edits.stale&&!payment.refundFailed&&!payment.stale)note("court-store-failed");
       b.info=nameChange.failed?L"국호 복구 오류 · 저장 전 세력 정보 확인":nameChange.stale?L"국호 사용 상태 변경 · 취소됨":edits.failed?L"충성도 복구 오류 · 저장 전 확인 필요":edits.stale?L"무장 정보 변경 · 인사 취소":payment.refundFailed?L"금 복구 실패 · 도시별 잔액 확인":payment.stale?L"보유 도시나 금액 변경 · 칭제 취소":L"기록 저장 실패 · 변경 취소";
     }
   }else b.info=x.event==han::openEvent?L"명부 변경 또는 기록 오류 · 개부 취소":isRelease(x.event)?L"명부가 변경되어 해임 취소":kingdoms::action(x.event)?L"국호 또는 즉위 조건 변경 · 금 차감 없음":L"조건 변경 또는 기록 오류 · 적용 취소";
 }else if(b.ok)b.info=L"다른 세력이어서 취소했어.";
 char log[140]{};std::snprintf(log,sizeof(log),"%s-action type=%d person=%d from=%d to=%d result=%d replaced=%d",b.isHan()?"han":b.isWu()?"wu":b.isWei()?"wei":"shu",x.event,x.person,x.from,x.to,int(ok),x.incumbent);
 automaticSummary(b);keep(b,c);report(b,log);
 AcquireSRWLockExclusive(&lock);
 const bool deliver=serial==gen;
 if(deliver){publishBook(b,c,ok);playerCeremony=ok&&x.event==1?gen:0;available=true;}
 ReleaseSRWLockExclusive(&lock);return deliver;
}
}
