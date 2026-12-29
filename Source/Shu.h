#pragma once
// UI state, copied onto the display thread. No game pointers here.

#include "OfficeWork.h"
constexpr bool martial(int w,int k){
 return courtTab(w,k)==4;
}
constexpr bool compatible(int w,int a,int b){
 if(!listed(w,a)||!listed(w,b))return false;
 const auto& roster=w==3?hanList:w==2?wuList:w?weiList:shuList;
 return martial(w,a)!=martial(w,b)&&roster.tab[a]!=roster.tab[b];
}
static_assert(martial(0,52)&&martial(0,67)&&martial(2,47)&&compatible(1,52,29)&&!compatible(2,41,47));
constexpr bool isShu(int id);
inline int nation(int i){return wu::applies(i)?2:wei::applies(i)?1:i>0&&i<=6000&&!isShu(i)?han::realm:0;}
struct Man {
 int id=0,old=0,merit=0,loyal=0;bool eligible=false; S name;
 int extra=0;int stats[5]{};
 bool measured()const{int sum=0;for(int v:stats){if(v<0||v>200)return false;sum+=v;}return sum>0;}
 bool holds(int k)const{return k>0&&(old==k||extra==k);}
 int other(int k)const{return old==k?extra:old;}
 bool idle()const{return !old&&!extra;}
};

struct Seat {int who=0;bool open=false;};
struct Record{
 unsigned magic=0x53485534,version=6;int ruler=0,date=0,cities=0,floor=0,declared=0;
 int posts[N+1]{}; unsigned checksum=0;
};
constexpr int defaultCrownCost=1000000;
inline S digits(int value){
 S result=std::to_wstring(value);
 for(int i=int(result.size())-3;i>0;i-=3)result.insert(size_t(i),1,L',');
 return result;
}
inline S crownLabel(int cost){
 return L"칭제 금 "+(cost>=10000&&cost%10000==0?digits(cost/10000)+L"만":digits(cost));
}
constexpr int crownReserve=10000;
struct CityFunds {
 unsigned long long mask=0;
 int amount[47]{};
 bool has(int id)const{return id>=1&&id<=46&&(mask&(1ull<<id));}
 bool operator==(const CityFunds& other)const{return mask==other.mask&&!memcmp(amount,other.amount,sizeof amount);}
 int spendable(int id)const{return has(id)?std::max(0,amount[id]-crownReserve):0;}
 int available()const{
    int total=0;
    for(int id=1;id<=46;id++)total+=spendable(id);
    return total;
 }
 int next(int home)const{
    if(spendable(home))return home;
    int best=0;
    for(int i=1;i<=46;i++)if(spendable(i)>spendable(best))best=i;
    return best;
 }
};
#include "KingdomNames.h"
struct Book {
 kingdoms::Choices country{};
 int advisor=0; // CE live force +0x52. Never serialized in a court record.
 CityFunds funds{};
 bool ok=false,preview=false;int force=-1,ruler=0,tier=0,floor=0,cities=0,date=0;bool crown=false;int initial=0,native=0;
 S king,info,logs[6];
 S homeName;
 int homeId=0,gold=-1,crownCost=defaultCrownCost;
 bool hasTreasury()const{return homeId>=1&&homeId<=46&&gold>=0&&!homeName.empty();}
 int usableGold()const{return funds.mask?funds.available():std::max(0,gold-crownReserve);}
 int homeShare()const{return std::min(crownCost,funds.has(homeId)?funds.spendable(homeId):usableGold());}
 bool canCrown()const{return !readOnly&&ok&&tier==3&&!crown&&hasTreasury()&&crownCost>0&&gold>=crownCost&&usableGold()>=crownCost;}

 Seat office[N+1];std::vector<Man> men;
 bool readOnly=false,vacanciesOnly=false;
 bool hanOpening=false;
 int head=0; // Army seat, never a second appointment.
 bool isHan()const{return realm()==han::realm;}
 unsigned long long allowedNames()const{return kingdoms::full&~(isHan()?kingdoms::dynasties:0ull);}
 bool reservedName(int n)const{return isHan()&&(kingdoms::dynasties&kingdoms::bit(n));}
 bool canChooseName(int n)const{return !reservedName(n)&&country.allows(n);}
 bool hasHead()const{return commander(realm(),head)&&office[head].who>0&&tier>=need(head);}
 int hanBlocker(int chief,int displaced=0)const{
   const int w=realm();
   if(!commander(w,chief))return 0;
   for(int k:troops(w).seats){
     if(!k)break;
     const int id=office[k].who;
     if(!id||id==displaced||!conflicts(w,chief,k))continue;
     const auto* p=get(id);if(p&&aide(w,p->other(k)))return p->other(k);
   }
   return 0;
 }
 S hanName()const{return hasHead()?title(head):S();}
 S hanWork(int k)const{return (han::staff(k)?(hasHead()?hanName():S(L"장군")):S())+han::posts[k].work;}
 bool isWu()const{return wu::applies(ruler);}
 int realm()const{return nation(ruler);}
 bool isWei()const{return wei::applies(ruler);}
 int total()const{return isHan()?hanList.size:isWu()?wuList.size:isWei()?weiList.size:shuList.size;}
 int need(int i)const{return isHan()?han::posts[i].tier:isWu()?wu::posts[i].tier:isWei()?wei::posts[i].tier:titles::need(i);}
 int capacity()const{int n=0;for(int i=1;i<=N;++i)n+=office[i].open;return n;}
 S title(int i)const{
   if(i<1||i>N)return L"무관직";
   if(!listed(realm(),i))return L"무관직";
   const S stem=isHan()?han::posts[i].title:isWu()?wu::posts[i].title:isWei()?wei::posts[i].title:seats[i];
   if(aide(realm(),i)&&hasHead())return hanName()+(isWu()?L" ":L"")+stem;
   return stem;
 }
 void unlock(){tier=hanOpening&&!crown?floor:std::max(floor,titles::level(cities,crown));for(int i=1;i<=N;i++)office[i].open=listed(realm(),i)&&need(i)<=tier&&(!aide(realm(),i)||hasHead());}
 const Man* get(int id)const{if(id>0)for(auto& m:men)if(m.id==id)return &m;return nullptr;}
 bool locked()const{return isWu()?tier<3:!isWei()&&tier<4;}
 bool suspended(int id)const{return listed(realm(),id)&&(need(id)>tier||(aide(realm(),id)&&!hasHead()));}
 bool firstTabVisible()const{return readOnly||realm()||tier>=1;}
 S position(int id)const{return title(id)+(suspended(id)?L" (보류)":L"");}
 S combined(int a,int c)const{
   if(!a||!c)return position(a?a:c);
   if(!martial(realm(),a))std::swap(a,c);
   return position(a)+L" 겸 "+position(c);
 }
 S label(const Man& m)const{return combined(m.old,m.extra);}
 int replaceFor(const Man& m,int to)const{
   if(!to||m.idle())return 0;
   if(martial(realm(),to)==martial(realm(),m.old))return m.old;
   return m.extra;
 }
 int people()const{int n=0;for(auto& m:men)n+=(!m.idle()&&(!suspended(m.old)||m.extra));return n;}
 bool attach(Man& m,int k){
   if(!listed(realm(),k)||office[k].who)return false;
   if(!m.old)m.old=k;
   else if(!m.extra&&compatible(realm(),m.old,k)){
      if(martial(realm(),k)){m.extra=m.old;m.old=k;}else m.extra=k;
   }else return false;
   office[k].who=m.id;return true;
 }


 int filled()const{int x=0;for(int i=1;i<=N;i++)x+=office[i].who>0&&!suspended(i);return x;}
 void sortList(){std::sort(men.begin(),men.end(),[this](const Man&a,const Man&b){
    const bool first=a.old==0||suspended(a.old),second=b.old==0||suspended(b.old);
    if(first!=second)return first;
    return a.merit==b.merit?a.id<b.id:a.merit>b.merit;
 });}
};
// Historical Shu line present in the CE roster. 943 is the crown prince,
// 944 is Liu Xian (劉先), and 945 is the second emperor. Never match by surname.
namespace shuFamily {
struct Member {int id;const wchar_t* name;};
constexpr Member rulers[]={
 {952,L"유비"},{945,L"유선"},{959,L"유봉"},{924,L"유영"},{964,L"유리"},
 {943,L"유선(劉璿)"},{941,L"유심"}
};
constexpr const wchar_t* name(int id){
 if(id>=924&&id<=964)for(auto& r:rulers)if(r.id==id)return r.name;
 return nullptr;
}
}
constexpr bool isShu(int id){return shuFamily::name(id)!=nullptr;}
static_assert(isShu(943)&&isShu(945)&&!isShu(944)&&!isShu(938)&&!isShu(953));
inline const wchar_t* courtRulerName(int id){
 if(auto n=shuFamily::name(id))return n;
 if(wei::applies(id))return wei::name(id);
 if(auto n=wu::name(id))return n;
 return L"군주";
}
inline bool supported(int id){return isShu(id)||nation(id)!=0;}
struct Request {
 int force,ruler,from,to,person;int event=0,slot=0;
 int plan[N+1]{};unsigned basis=0;
 bool preferLiang=false;
 int quoteCity=0,quoteGold=-1,quoteCost=0,quoteDay=0;
 CityFunds funds{};
 int country=0;
 bool nameAfter=false;
 unsigned armyProof=0;
 int incumbent=0; // zero always requires a vacant target, including automatic appointments
};
inline Request crownRequest(const Book& b,int chosen=0){
 Request x{b.force,b.ruler,0,0,0,1,0};
 x.country=chosen;
 if(b.tier==4&&b.crown){x.event=kingdoms::grant;x.quoteDay=b.date;return x;}
 x.quoteDay=b.date;x.quoteCity=b.homeId;x.quoteGold=b.gold;x.quoteCost=b.crownCost;x.funds=b.funds;
 return x;
}
inline bool currentQuote(const Book& b,const Request& x){
 return x.event==1&&b.canCrown()&&x.ruler==b.ruler&&x.force==b.force&&supported(b.ruler)&&
        x.quoteDay==b.date&&x.quoteCity==b.homeId&&x.quoteGold==b.gold&&x.quoteCost==b.crownCost&&x.funds==b.funds;
}
inline int dynasty(const Book& b){return b.isHan()?0:b.isWei()?1:b.isWu()?2:3;}
inline Request playerCrown(const Book& b){
 if(b.crown&&b.tier==4)return crownRequest(b);
 const int n=dynasty(b);
 auto x=crownRequest(b,n);
 // A dynasty already in use stays with its owner. Only in this case does
 // a player in one of the three dynasties also name the realm afterwards.
 x.nameAfter=!n||(b.country.busy&kingdoms::bit(n))!=0;
 if(x.nameAfter)x.country=0;
 return x;
}
inline bool legalName(const Book& b,const Request& x){
 if(x.nameAfter){
    const auto pref=dynasty(b);
    return !x.country&&!b.country.id&&currentQuote(b,x)&&
           (!pref||(b.country.busy&kingdoms::bit(pref)))&&
           (b.country.available&~b.country.busy&b.allowedNames())!=0;
 }
 if(!b.ok||b.readOnly||x.ruler!=b.ruler||x.force!=b.force||!b.canChooseName(x.country)||x.quoteDay!=b.date)return false;
 return x.event==kingdoms::grant?b.crown&&b.tier==4&&x.quoteCost==0&&supported(b.ruler):currentQuote(b,x);
}
// The list already has the candidate and incumbent. Avoid two linear
// lookups per row, while commit continues to resolve both against live data.
inline bool permittedPair(const Book& b,const Request& x,const Man* m,const Man* current){
 if(x.event||!b.ok||!supported(b.ruler)||b.force!=x.force||b.ruler!=x.ruler||x.person<=0||x.person==b.ruler||
    x.from<0||x.from>N||x.to<0||x.to>N||x.to==x.from)return false;
 if(!m||m->id!=x.person||!m->eligible)return false;
 if(x.from&&(!m->holds(x.from)||b.office[x.from].who!=x.person))return false;
 if(b.hasHead()&&aide(b.realm(),x.to)&&b.office[b.head].who==x.person)return false;
 if(!x.to)return !x.incumbent&&x.from>0;
 if(!listed(b.realm(),x.to)||b.suspended(x.to)||!b.office[x.to].open||b.office[x.to].who!=x.incumbent)return false;
 if(x.incumbent){
    if(!current||current->id!=x.incumbent||!current->eligible||current==m||!current->holds(x.to)||current->id==b.ruler)return false;
 }
 if(b.replaceFor(*m,x.to)!=x.from)return false;
 const int keep=m->other(x.from);
 if(keep&&!compatible(b.realm(),keep,x.to))return false;
 if(b.head){
    if(aide(b.realm(),keep)&&conflicts(b.realm(),b.head,x.to))return false;
    if(aide(b.realm(),x.to)&&conflicts(b.realm(),b.head,keep))return false;
    // A commander can also change rank by moving inside the army tab.
    // The displaced officer loses this army post as part of the same transaction.
    if(x.from&&x.from==b.head&&b.hanBlocker(x.to,x.incumbent))return false;
 }
 return true;
}
inline bool permitted(const Book& b,const Request& x){
 return permittedPair(b,x,b.get(x.person),x.incumbent?b.get(x.incumbent):nullptr);
}
inline bool change(Book& b,const Request& x){
 if(!b.ok||x.ruler!=b.ruler||x.force!=b.force)return false;
 if(kingdoms::action(x.event)){
   if(!legalName(b,x))return false;
   if(x.event==kingdoms::grant){b.country.id=x.country;return true;}
   auto balances=b.funds;
   if(balances.mask){
     int left=x.quoteCost;
     while(left){
       int id=balances.next(b.homeId);if(!id)return false;
       int take=std::min(left,balances.spendable(id));balances.amount[id]-=take;left-=take;
     }
   }
   b.country.id=x.country;b.funds=balances;b.gold-=x.quoteCost;b.crown=true;b.unlock();b.sortList();return true;
 }
 if(!permitted(b,x))return false;
 // Validate both sides first. Vacate only the superseded seats. No implicit swap.
 auto detach=[&](int who,int k){
   for(auto& m:b.men)if(m.id==who){b.office[k].who=0;m.old=m.other(k);m.extra=0;break;}
 };
 if(x.incumbent)detach(x.incumbent,x.to);
 if(x.from)detach(x.person,x.from);
 if(x.to)for(auto& m:b.men)if(m.id==x.person){if(!b.attach(m,x.to))return false;break;}
 if(b.head){
   if(x.from==b.head)b.head=commander(b.realm(),x.to)?x.to:0;
   else if(x.to==b.head&&x.incumbent)b.head=0;
   b.unlock();
 }
 b.sortList();return true;
}
#include "OfficeOrder.h"
#include "CommandLimits.h"
#include "OfficeGrades.h"
#include "CivilShu.h"
#include "CommandPolicy.h"
#include "Headquarters.h"
#include "Staffing.h"
// This operation is distinct from starting a new court. Retain the ruler, crown,
// minimum rank, treasury and manual saves. Include dormant and secondary seats.
inline bool mayOpen(const Book& b,int k){
 if(!b.ok||!commander(b.realm(),k)||!b.office[k].open||!b.office[k].who)return false;
 auto m=b.get(b.office[k].who);
 return m&&m->eligible&&m->holds(k)&&!aide(b.realm(),m->other(k))&&!b.hanBlocker(k);
}
inline Request openRequest(const Book& b,int k){
 Request r{b.force,b.ruler,b.head,k,0,han::openEvent};
 if(mayOpen(b,k))r.person=b.office[k].who;
 r.basis=staffingBasis(b);r.quoteDay=b.date;
 return r;
}
inline bool canOpen(const Book& b,const Request& r){
 return r.event==han::openEvent&&r.ruler==b.ruler&&r.force==b.force&&r.from==b.head&&
  r.to!=r.from&&r.person>0&&mayOpen(b,r.to)&&b.office[r.to].who==r.person&&
  r.quoteDay==b.date&&r.basis==staffingBasis(b);
}
inline bool designate(Book& b,const Request& r){
 if(!canOpen(b,r))return false;
 b.head=r.to;b.unlock();b.sortList();return true;
}
constexpr int releaseEvent=6,releaseTabEvent=8;
inline bool isRelease(int event){return event==releaseEvent||event==releaseTabEvent;}
inline const wchar_t* departmentName(const Book& b,int tab){
 if(tab<0||tab>5||(b.isHan()&&!tab))return L"";
 return b.isHan()?han::tabs[tab]:b.isWu()?wu::tabs[tab]:b.isWei()?wei::tabs[tab]:tabs[tab];
}
// Membership is based on the whole tab, including rows outside the visible scroll area.
// The Han chief is an army post. Only staff seats belong to the opening tab.
struct ReleaseArea{
 bool seat[N+1]{};
 ReleaseArea(const Book& b,int tab){
    if(tab==-1){std::fill_n(seat+1,N,true);return;}
    const Group* views=groupList(b);
    for(int j=0;j<groupCount(b);++j)if(views[j].tab==tab)
       for(int k:views[j].seats)if(k>0&&k<=N)seat[k]=true;
 }
};
struct PostsHeld {int seats=0,people=0,dual=0,held=0;};
inline PostsHeld countHeld(const Book& b,int tab=-1){
 const ReleaseArea area(b,tab);
 PostsHeld h;
 for(int k=1;k<=N;++k)if(area.seat[k]&&b.office[k].who){++h.seats;h.held+=b.suspended(k);}
 for(const auto& m:b.men)if(area.seat[m.old]||area.seat[m.extra]){++h.people;h.dual+=m.extra!=0;}
 return h;
}
inline Request releaseRequest(const Book& b,int tab=-1){
 Request x{b.force,b.ruler,0,0,0,tab==-1?releaseEvent:releaseTabEvent,tab==-1?0:tab};
 x.quoteDay=b.date;x.basis=staffingBasis(b);
 const ReleaseArea area(b,tab);
 for(int k=1;k<=N;++k)if(area.seat[k])x.plan[k]=b.office[k].who;
 return x;
}
inline bool releaseMatches(const Book& b,const Request& x){
 if(!b.ok||!supported(b.ruler)||!isRelease(x.event)||x.force!=b.force||x.ruler!=b.ruler||
    x.quoteDay!=b.date||x.basis!=staffingBasis(b)||x.from||x.to||x.person||x.incumbent||x.plan[0])return false;
 if(x.event==releaseEvent?x.slot!=0:!departmentName(b,x.slot)[0])return false;
 const ReleaseArea area(b,x.event==releaseEvent?-1:x.slot);
 bool any=false;
 for(int k=1;k<=N;++k){
   if(x.plan[k]!=(area.seat[k]?b.office[k].who:0))return false;
   if(x.plan[k])any=true;
 }
 return any||(x.event==releaseTabEvent&&x.slot==5&&b.head);
}
inline bool releaseAll(Book& b,const Request& x){
 if(!releaseMatches(b,x))return false;
 for(int k=1;k<=N;++k)if(x.plan[k])b.office[k].who=0;
 for(auto& m:b.men){
    if(x.plan[m.extra])m.extra=0;
    if(x.plan[m.old]){m.old=m.extra;m.extra=0;}
 }
 if(b.head){
    if(x.plan[b.head]||(x.event==releaseTabEvent&&x.slot==5))b.head=0;
    b.unlock();
 }
 b.sortList();return true;
}
enum {Back=1,Reset=2,Tab=10,RankHelp=18,RankBody=19,Post=200,Appoint=30,Release=31,Recommend=32,Apply=33,Undo=34,Left=35,Right=36,Choose=60,Cancel=100,King=103,Records=104,Yes=105,Save=110,Load=120,Clear=130,TestRank=132,Section=300,Automatic=140,Scope=141,Directory=144,OnlyDual=145,OnlyIdle=146,AllPeople=147,ScrollBar=148,LiangToggle=149,ReleaseAll=150,ReleaseTab=153,Diagnostics=154,ForceMenu=155,ForceDismiss=156,ForceRow=400,SortHeader=160,HanChoose=350,HanSelect=360};
constexpr RectI kingPanel{343,79,408,234},crownButton{366,238,362,55},crownCancel{447,579,221,58},crownConfirm{685,579,308,58};
constexpr int candidateRows=12;
enum CandidateColumn {NameCol,OfficeCol,MethodCol,FitCol,LeadCol,WarCol,IntCol,PolCol,CharmCol,MeritCol,CandidateColumns};
constexpr const wchar_t* columnText[]={L"무장",L"현재 관직",L"방식",L"적합도",L"통솔",L"무력",L"지력",L"정치",L"매력",L"공적"};
constexpr RectI columnBox(int j){
 constexpr int boundary[]={145,286,612,705,825,889,953,1017,1081,1145,1261};
 return {boundary[j],135,boundary[j+1]-boundary[j],47};
}
inline bool koreanLess(const S& a,const S& b){
 const int cmp=CompareStringEx(L"ko-KR",SORT_STRINGSORT,a.c_str(),-1,b.c_str(),-1,nullptr,nullptr,0);
 return cmp?cmp==CSTR_LESS_THAN:a<b;
}
static_assert(SortHeader+CandidateColumns<=Post);

constexpr RectI allButton{789,55,138,47},idleButton{936,55,143,47},filterButton{1088,55,196,47};
constexpr RectI pickRelease{840,689,107,55};
constexpr RectI pickCancel{960,689,107,55},pickConfirm{1080,689,204,55};
constexpr RectI automatic{580,18,206,54},releaseTabBtn{786,18,206,54},releaseBtn{992,18,206,54},recordsBtn{1198,18,122,54};
constexpr RectI topActions{578,12,828,68};
constexpr RectI releaseCancel{502,478,200,56},releaseYes{738,478,200,56};
constexpr RectI scopeButton(int i){return {210+205*i,153,196,44};}
constexpr RectI liangToggle{1000,78,224,52};
constexpr RectI staffExit{862,660,143,48},staffConfirm{1017,660,207,48};
constexpr RectI diagButton{450,732,92,42};
constexpr RectI back{1320,18,80,54},rankBox{378,12,194,67};
constexpr RectI forceButton{378,18,190,54};
constexpr int forceRows=9;
constexpr int actionCount=4;
constexpr RectI act(int i){return {1085+(i%2)*164,728,151,50};}
constexpr RectI candidate(int i){return {145,184+i*40,1116,40};}
constexpr RectI hanLeader{350,223,378,77},hanExit{1130,110,118,48};
constexpr RectI hanRow(int i){return {192+266*(i%4),184+94*(i/4),253,83};}
#include "Chart.h"
#include "ArmyEdit.h"
#include "ShuRoster.h"
struct LoyaltyView{int selected=-1,incumbent=-1;army::Quote quote{};};
#include "Accession.h"
struct Model{
 army::Editor editor;
 shuRoster::List roll;
 RectI inkButton(int i)const{
   static constexpr RectI spots[]={{894,24,111,42},{1010,24,111,42},{1126,24,111,42},{1242,24,76,42},{1323,24,76,42}};
   const RectI classic[]={automatic,releaseTabBtn,releaseBtn,recordsBtn,back};
   return shuUI()&&!b.readOnly?spots[i]:classic[i];
 }
 bool shuUI()const{return b.ok&&supported(b.ruler);}
 bool shuList()const{return shuUI()&&military();}
 bool shuChief()const{return mode==5&&shuUI();}
 RectI candidateHeader(int col)const{
    if(shuUI()){
       if(col==MethodCol)return {};
       if(col==OfficeCol){auto r=columnBox(col);r.w+=columnBox(MethodCol).w;return r;}
    }
    return columnBox(col);
 }
 bool hasRow()const{return !shuList()||roll.visible(index);}
 bool canEditArmy()const{return !shuUI()&&!b.readOnly&&b.ok&&military()&&!pending()&&!wait;}
 void showRoll(int f,bool keep){
    roll.build(b,f,index,keep);wheelDelta=0;hover=-1;
 }
 accession::Scene ceremony{};
 void present(const accession::Scene& e){
    ceremony=e;mode=accession::mode;hover=-1;wait=rankPinned=forceMenu=false;
 }
 LoyaltyView estimate{};
 unsigned estimateTicket=0;
 bool rankPinned=false;
 // Immutable copies from a single strategy turn. The player is always first.
 std::vector<Book> directoryBooks;
 bool forceMenu=false;
 int selectedForce=0;
 bool canBrowse()const{return b.readOnly&&!directoryBooks.empty();}
 RectI forcePanel()const{return {378,78,514,66+54*std::min(forceRows,int(directoryBooks.size()))};}
 RectI forceRow(int j)const{return {389,132+54*j,limit()?472:492,53};}
 void dismissForces(){forceMenu=false;offset=wheelDelta=0;hover=-1;}
 void forgetForces(){directoryBooks.clear();selectedForce=0;dismissForces();}
 bool chooseForce(int slot){
    if(!canBrowse()||slot<0||slot>=int(directoryBooks.size()))return false;
    const auto& next=directoryBooks[slot];
    if(!next.ok||!next.readOnly)return false;
    int t=tab();
    dismissForces();
    if(selectedForce==slot)return true;
    // The Han tabs for the Three Excellencies and Nine Ministers are separate.
    if(t==3&&!next.isHan())t=1;
    if(t==0&&next.isHan())t=1;
    b=next;selectedForce=slot;
    for(int j=0;j<viewCount();j++)if(views()[j].tab==t){selectGroup(j);break;}
    note=b.info;return true;
 }
 bool openDirectory(std::vector<Book>&& roster){
    if(roster.empty()||!roster.front().ok||!roster.front().readOnly)return false;
    receive(roster.front(),true);
    directoryBooks=std::move(roster);return true;
 }

 Book b;int group=0,index=0,mode=0,offset=0,wheelDelta=0,hover=-1;bool wait=false;Request req{};
 S note;std::vector<int> pool;
 const Group* views()const{return b.isHan()?hanViews:b.isWu()?wuViews:b.isWei()?weiViews:shuViews;}
 int viewCount()const{return b.isHan()?5:b.isWei()?int(sizeof(weiViews)/sizeof(Group)):int(sizeof(shuViews)/sizeof(Group));}
 int tabCount()const{return 5;}
 int nav(int pos)const{return b.isHan()?pos+1:pos<3?pos:pos+1;}
 RectI navRect(int pos)const{return {41+pos*272,91,267,66};}
 int tab()const{return views()[group].tab;}
 int seat()const{return views()[group].seats[index];}
 int first()const{int p=group;while(p>0&&views()[p-1].tab==tab())--p;return p;}
 int last()const{int p=group;while(p+1<viewCount()&&views()[p+1].tab==tab())++p;return p;}
 bool hasRail()const{return first()!=last();}
 bool tree()const{return views()[group].form==Form::Tree;}
 bool isIndex()const{return views()[group].form==Form::Index;}
 const wchar_t* section()const{return views()[group].label;}
 int count()const{int n=0;for(int id:views()[group].seats)n+=id!=0;return n;}
 int origin()const{return hasRail()?258:44;}
 bool fourRows()const{return (!b.isWei()&&tab()==0)||tab()==5;}
 bool generalOffice()const{return tab()==5;}
 bool ministers()const{return tab()==3;}
 bool gradeRail()const{return b.isHan()&&tab()==2;}
 bool upperCourt()const{return b.isHan()?tab()==3:tab()==1;}
 bool splitWei()const{return (b.isHan()&&tab()==2)||(b.isWei()&&(tab()==2||tab()==0));}
 bool secretariat()const{return !b.realm()&&tab()==2;}
 bool isChief(int j)const{
   if(tab()==5||military())return false;
   if(b.isHan())return tab()==1?(j==0||j==5||j==10):tab()==2&&(j==0||j==11);
   if(upperCourt()||ministers())return false;
   if(b.isWei())return tab()==0?(j==0||j==1||j==8):(j==0||j==10);
   return j==0;
 }
 int treeSize()const{return secretariat()?10:count();}
 // Detail is a view only. No selection change, re-sorting or request on hover.
 int detailIndex()const{
   const int j=hover-Post;
   return !mode&&!wait&&j>=0&&j<maxCards&&views()[group].seats[j]?j:index;
 }
 bool headDetail()const{return hover==HanChoose&&!mode&&!wait&&tab()==5&&b.hasHead();}
 int detailSeat()const{return headDetail()?b.head:views()[group].seats[detailIndex()];}
 bool separateAt(int j)const{return secretariat()&&j>=treeSize();}
 bool separate()const{return separateAt(index);}
 int superiorAt(int j)const{
   if(tab()==5)return b.hasHead()?b.head:0;
   if(!tree()||isChief(j)||separateAt(j))return 0;
   if(b.isHan()){
     if(tab()==1)return j<5?3:j<10?9:15;
     if(tab()==2)return j<11?21:j==13?31:30;
   }
   if(b.isWei()){
     if(!tab())return j>=8?19:0;
     if(tab()==2&&j>=10)return j==12?85:9;
   }
   return views()[group].seats[0];
 }
 const wchar_t* divisionAt(int j)const{
   if(b.isHan()&&tab()==1)return j<5?L"태위부":j<10?L"사도부":L"사공부";
   if(splitWei())return tab()==0?(j>=8?L"비서대":L"중서성"):(j>=(b.isHan()?11:10)?L"어사대":L"상서대");
   if(upperCourt())return j>=headquarters::skip(tab(),b.realm())?L"구경":!b.isWei()||j<2?L"상공":L"삼공";
   if(separateAt(j))return views()[group].seats[j]==9?L"감찰":L"궁중";
   return section();
 }
 const wchar_t* division()const{return divisionAt(index);}
 bool military()const{return tab()==4;}
 int span()const{return 1032-origin();}
 int center()const{return origin()+span()/2;}
 RectI rail(int j)const{
   const int step=std::min(68,437/(last()-first()+1));
   return {44,183+(j-first())*step,200,step-5};
 }
 int columns()const{
   int n=count()-(tree()?1:0);
   if(fourRows())return 3;
   if(secretariat())return 5;
   if(isIndex())return 3;
   if(military())return 4;
   return n<=4?n:n<=6?3:n<=8?4:n<=9?3:n<=12?4:5;
 }
 bool armyScroll()const{return !forceMenu&&military()&&!mode&&!pending();}
 int armyPage(int i)const{return i<16+(b.isWu()?4:0)?0:(i-(b.isWu()?4:0))/16;}
 int pageStart(int page)const{return page*16+(page&&b.isWu()?4:0);}
 int firstArmy()const{return b.tier>=3?0:(b.tier==2?8:b.tier==1?16:40)+(b.isWu()?4:0);}
 int scrollPosition()const{return armyScroll()?(shuList()?roll.start:armyPage(index)):offset;}
 RectI cardRect(int i)const{
   if(i<0||i>=count())return {};
   if(!military())return chartBox(b.realm(),tab(),i);
   if(shuList())return roll.bounds(i);
   const int pg=armyPage(index);
   if(armyPage(i)!=pg)return {};
   const int row=(i-pageStart(pg))/4;
   if(!pg&&b.isWu())return {113+i%4*225,row<3?212+81*row:496+81*(row-3),216,74};
   return {46+(i%4)*242,pg==1?225+110*row:220+255*(row/2)+100*(row%2),232,pg==1?97:88};
 }

 int autoScope=0;
 std::vector<int> staffRows;
 S optimizerNote;
 int visibleRows()const{return shuChief()?shuRoster::rows:forceMenu?forceRows:armyScroll()?(shuList()?shuRoster::rows:1):mode==4?9:candidateRows;}
 bool scrollable()const{return shuChief()||forceMenu||armyScroll()||mode==1||mode==4;}
 int rowCount()const{return shuChief()?roll.size:forceMenu?int(directoryBooks.size()):armyScroll()?(shuList()?roll.size:3):mode==4?int(staffRows.size()):int(pool.size());}
 int limit()const{return std::max(0,rowCount()-visibleRows());}
 RectI track()const{return shuChief()?shuRoster::rail:forceMenu?RectI{862,132,20,54*forceRows}:armyScroll()?(shuList()?shuRoster::rail:RectI{1009,220,22,444}):mode==4?RectI{1220,248,22,369}:RectI{1267,184,24,480};}
 RectI thumb()const{
   if(armyScroll()&&!shuList())return {1016,220+148*(armyPage(index)),7,148};
   RectI r=track();int len=std::max(38,r.h*visibleRows()/std::max(visibleRows(),rowCount()));
   int top=limit()?(scrollPosition()*(r.h-len)+limit()/2)/limit():0;
   return {r.x,r.y+top,r.w,len};
 }
 bool scrollTo(int pos){
   if(!scrollable()||wait)return false;
   int next=std::clamp(pos,0,limit());if(armyScroll()){
     if(shuList()){
        if(next==roll.start)return false;
        roll.start=next;hover=-1;note.clear();
        if(!roll.visible(index)){
           index=roll.row[next].idx;
           if(!b.readOnly)sortCandidates(FitCol);
        }
        return true;
     }
     if(next==armyPage(index))return false;
     index=pageStart(next)+(next==2&&!b.tier?8:0);hover=-1;note.clear();sortCandidates(FitCol);return true;
   }
   if(next==offset)return false;
   offset=next;hover=-1;return true;
 }
 bool wheel(int delta){
   if(!scrollable()||wait)return false;
   wheelDelta+=delta;int ticks=wheelDelta/WHEEL_DELTA;wheelDelta%=WHEEL_DELTA;
   return scrollTo(scrollPosition()-(armyScroll()&&!shuList()?1:3)*ticks);
 }
 bool dragTo(int y,int grip){
   int distance=track().h-thumb().h;
   if(distance<=0)return false;
   int pixel=std::clamp(y-grip-track().y,0,distance);
   return scrollTo((pixel*limit()+distance/2)/distance);
 }
 S rangeText()const{
   if(!rowCount())return L"0명";
   return std::to_wstring(offset+1)+L"–"+std::to_wstring(std::min(offset+visibleRows(),rowCount()))+L" / "+std::to_wstring(rowCount())+L"명";
 }
 bool joining()const{
   auto p=b.get(req.person);return p&&req.to&&p->other(req.from);
 }
 bool canToggleLiang()const{return autoScope!=3&&canPrioritize(b,group,autoScope);}
 void previewStaff(int which,bool prefer=true){
   cancel();mode=4;autoScope=which;staffRows.clear();optimizerNote.clear();
   if(which==3){
     for(auto& m:b.men)if(!m.idle())staffRows.push_back(m.id);
     return;
   }
   req=planStaff(b,group,which,prefer);
   int aim=optimal::scopeOf(b,group,which);
   if(aim>=0)optimizerNote=optimal::preview(b,req,aim);
   bool seen[N+1]{};
   for(int j=0;j<viewCount();++j)for(int k:views()[j].seats)
     if(k&&req.plan[k]&&!seen[k]){seen[k]=true;staffRows.push_back(k);}
 }

 bool canReleaseAll()const{
   if(!b.ok||wait||!supported(b.ruler)||pending())return false;
   for(const auto& seat:b.office)if(seat.who)return true;
   return false;
 }
 bool canReleaseTab()const{
   if(!b.ok||wait||!supported(b.ruler)||pending())return false;
   if(tab()==5&&b.head)return true;
   for(int j=first();j<=last();++j)for(int k:views()[j].seats)if(k&&b.office[k].who)return true;
   return false;
 }
 bool pending()const{return permitted(b,req);}
 bool canRemove()const{if(!hasRow())return false;auto m=b.get(b.office[seat()].who);return m&&m->eligible;}
 void cancel(){req={};estimate={};estimateTicket=0;mode=offset=wheelDelta=0;note.clear();}
 void focus(int keep=0){
   const int initialSeat=troops(b.realm()).seats[firstArmy()];
   if(!keep)keep=initialSeat;
   const int previous=group;
   for(int pass=0;pass<2;++pass)for(int j=0;j<viewCount();++j){
     if((pass==0)!=(j==previous))continue;
     if(!views()[j].tab&&!b.firstTabVisible())continue;
     for(int k=0;k<maxCards;k++)if(views()[j].seats[k]==keep){group=j;index=k;if(shuList())showRoll(roll.filter,true);return;}
   }
   if(keep!=initialSeat)focus(initialSeat);
 }
 bool onlyDual=false,onlyIdle=false;
 Request propose(const Man& m,bool remove=false)const{
   Request x{b.force,b.ruler,remove?seat():b.replaceFor(m,seat()),remove?0:seat(),m.id};
   if(!remove)x.incumbent=b.office[seat()].who;
   return x;
 }
 bool canChoose()const{
   return !b.readOnly&&b.ok&&hasRow()&&b.office[seat()].open&&(!b.office[seat()].who||canRemove());
 }
 int sortColumn=FitCol;
 bool nameDescending=false;
 int sortKey()const{return nameDescending?CandidateColumns:sortColumn;}
 const wchar_t* methodOf(const Man& m)const{
   return m.idle()?L"신규":b.replaceFor(m,seat())?L"이동":L"겸직";
 }
 // Rebuild from the committed roster so ties always retain the same order.
 // A header click only changes the displayed IDs, never the pending appointment.
 void sortCandidates(int column,bool header=false){
   if(b.readOnly){pool.clear();offset=wheelDelta=0;return;}
   if(column<0||column>=CandidateColumns||(column==MethodCol&&shuList()))return;
   offset=wheelDelta=0;
   if(header&&column==NameCol&&sortColumn==NameCol){
      nameDescending=!nameDescending;
      std::reverse(pool.begin(),pool.end());
      return;
   }
   if(column!=NameCol||sortColumn!=NameCol)nameDescending=false;
   sortColumn=column;
   struct Row{int id,value;bool missing;S text;};
   const int k=seat();
   const auto* incumbent=b.get(b.office[k].who);
   std::vector<Row> rows;rows.reserve(b.men.size());
   for(const auto& m:b.men){
     if((onlyIdle&&!m.idle())||(onlyDual&&(m.idle()||m.extra||b.replaceFor(m,k)))||!permittedPair(b,propose(m),&m,incumbent))continue;
     Row row{m.id,0,false,{}};
     if(column==NameCol)row.text=m.name;
     else if(column==OfficeCol)row.value=precedence::highest(b,m);
     else if(column==MethodCol)row.text=methodOf(m);
     else if(column==MeritCol)row.value=m.merit;
     else if(!m.measured())row.missing=true;
     else row.value=column==FitCol?fitOf(b,k,m):m.stats[column-LeadCol];
     rows.push_back(std::move(row));
   }
   std::stable_sort(rows.begin(),rows.end(),[column](const Row& a,const Row& z){
     if(column==NameCol||column==MethodCol)return koreanLess(a.text,z.text);
     if(a.missing!=z.missing)return !a.missing;
     return a.value>z.value;
   });
   pool.clear();pool.reserve(rows.size());
   for(const auto& row:rows)pool.push_back(row.id);
   if(nameDescending)std::reverse(pool.begin(),pool.end());
 }
 void refresh(bool filter=false,bool idle=false,int column=FitCol){
   onlyDual=filter;onlyIdle=idle;
   if(!tab()&&!b.firstTabVisible())focus();
   cancel();sortCandidates(column);
 }
 void selectGroup(int j){
   group=j;index=military()?firstArmy():0;if(shuList())showRoll(0,false);note.clear();refresh();
 }
 void receive(const Book& value,bool fresh){
       editor={};forgetForces();rankPinned=false;
   fresh=fresh||b.realm()!=value.realm();
   int keep=fresh?0:seat();b=value;
#ifdef PREVIEW
   if(b.preview)b.country.available=kingdoms::full;
#endif
   if(fresh){group=0;roll={};}
   focus(keep);wait=false;hover=-1;refresh();note=b.info;
 }

 bool chooseAfter(){
    if(!canName()||!b.crown||b.tier!=4)return false;
    cancel();req=playerCrown(b);mode=6;hover=-1;return true;
 }
 S commandHover()const{
   const int j=hover-Choose;
   if(tab()!=5||j<0||j>=candidateRows||offset+j>=int(pool.size())||!b.hasHead())return {};
   auto p=b.get(pool[offset+j]);if(!p)return {};
   const auto x=propose(*p);
   if(!x.to||!permitted(b,x))return {};
   auto plan=commandStaff::make(b);auto prev=plan.nominal();
   int a=0;
   for(int k:headquarters::panel(5,b.realm()).seats)if(k&&a<plan.count){
      auto& slot=plan.posts[a++];
      if(k==x.from)slot.points=slot.who=0;
      if(k==x.to){
         slot.who=p->id;
         slot.points=std::min(8500,optimal::raw(b,k,*p))*(slot.admin&&p->other(x.from)?1:2);
      }
   }
   auto next=plan.nominal();
   return L"운영 "+std::to_wstring(prev.eff)+L" → "+std::to_wstring(next.eff)+L"%    지휘 "+std::to_wstring(prev.range)+L" → "+std::to_wstring(next.range)+L"칸";
 }
 void pick(int who,bool remove=false){
    const auto* m=b.get(who);if(!m)return;
    auto x=propose(*m,remove);
    if(permitted(b,x)){
      req=x;
      note=m->name+L"   "+b.combined(m->other(x.from),x.to);
    }
 }
 int recommend()const{
   if(!hasRow()||(shuList()&&!b.office[seat()].open))return 0;
   if(!b.realm()&&seat()==chancellor){
     for(int id:pool)if(id==liangId&&b.get(id)->idle()&&b.get(id)->measured())return id;
   }
   for(int id:pool){auto m=b.get(id);if(m&&m->idle()&&m->measured())return id;}
   return 0;
 }
 bool canName()const{
    return !b.readOnly&&b.ok&&!b.country.id&&((b.tier==3&&!b.crown)||(b.tier==4&&b.crown));
 }
 bool rankVisible()const{
    return !b.readOnly&&!mode&&!wait&&b.ok&&(rankPinned||hover==RankHelp||(canName()&&(hover==RankBody||hover==King)));
 }
 bool crownVisible()const{return canName()&&rankVisible()&&!pending();}
 int hit(int x,int y)const{
    if(mode==accession::mode)return accession::next.has(x,y)?accession::advance:-1;
    if(mode==army::mode)return wait?-1:editor.hit(x,y);
    if(!mode&&canEditArmy()&&army::launch.has(x,y))return army::Enter;
    if(wait)return -1;
    if(canBrowse()&&!mode){
       if(forceButton.has(x,y))return ForceMenu;
       if(forceMenu){
          if(inkButton(4).has(x,y))return Back;
          if(limit()&&track().has(x,y))return ScrollBar;
          for(int j=0;j<forceRows&&offset+j<rowCount();j++)
             if(forceRow(j).has(x,y))return ForceRow+offset+j;
          return ForceDismiss;
       }
    }
    if(!mode&&!shuUI()&&diagButton.has(x,y))return Diagnostics;
    if(canName()&&rankVisible()){
       // Keep the hover menu open even across the small gap below the title bar.
       if(rankBox.has(x,y))return RankHelp;
       if(kingPanel.has(x,y)){
           if(crownButton.has(x,y)&&crownVisible())return King;
           return RankBody;
       }
       if(y>=automatic.y+automatic.h&&y<kingPanel.y&&x>=kingPanel.x&&x<kingPanel.x+kingPanel.w)return RankBody;
    }
    if(mode==6){
      if(kingdoms::close.has(x,y))return Cancel;
      if(kingdoms::next.has(x,y)&&b.canChooseName(req.country))return kingdoms::nextAction;
      for(int id=1;id<=kingdoms::count;id++)if(kingdoms::row(id).has(x,y))return kingdoms::rowAction+id;
      return -1;
    }
    if(mode==5){
      if(shuChief()){
         if(shuRoster::dismiss.has(x,y))return Cancel;
         if(limit()&&track().has(x,y))return ScrollBar;
         if(!shuRoster::lineBox(0).has(x,shuRoster::top)||y<shuRoster::top)return -1;
         const int j=(y-shuRoster::top)/shuRoster::step;
         return j<visibleRows()&&offset+j<roll.size?HanSelect+roll.row[offset+j].idx:-1;
      }
      if(hanExit.has(x,y))return Cancel;
      for(int i=0;i<headCount(b.realm());i++)if(hanRow(i).has(x,y))return HanSelect+i;
      return -1;
    }
    if(!b.readOnly&&!mode&&tab()==5&&!pending()&&hanLeader.has(x,y))return HanChoose;
    if(armyScroll()&&shuList()){
       for(int j=0;j<3;j++)if(shuRoster::chip(j).has(x,y))return shuRoster::firstFilter+j;
    }
    if(armyScroll()&&(!shuList()||limit())&&track().has(x,y))return ScrollBar;
    if(scrollable()&&limit()&&track().has(x,y))return ScrollBar;
    if(mode==4){
      if(canToggleLiang()&&liangToggle.has(x,y))return LiangToggle;
      for(int j=0;j<4;j++)if(scopeButton(j).has(x,y))return Scope+j;
      if(staffExit.has(x,y))return Cancel;
      if(staffConfirm.has(x,y)&&autoScope!=3&&staffCount(req))return Yes;
      return -1;
    }
    if(mode==2){
      for(int j=0;j<6;j++){
        if(j&&RectI{835,194+60*j,116,46}.has(x,y))return Save+j;
        if(RectI{961,194+60*j,136,46}.has(x,y))return Load+j;
      }
      if(RectI{335,581,179,52}.has(x,y))return Clear;
      if(RectI{920,581,177,52}.has(x,y))return Cancel;
      return -1;
    }
    if(mode==3){
      if(kingdoms::action(req.event)){
        if(crownCancel.has(x,y))return Cancel;
        if(legalName(b,req)&&crownConfirm.has(x,y))return Yes;
        return -1;
      }
      if(releaseYes.has(x,y)&&(!isRelease(req.event)||releaseMatches(b,req)))return Yes;
      if(releaseCancel.has(x,y))return Cancel;
      return -1;
    }
    if(mode){
      for(int j=0;j<CandidateColumns;++j)if(candidateHeader(j).has(x,y))return SortHeader+j;
      if(filterButton.has(x,y))return OnlyDual;
      if(allButton.has(x,y))return AllPeople;
      if(idleButton.has(x,y))return OnlyIdle;
      for(int j=0;j<candidateRows&&offset+j<int(pool.size());j++)if(candidate(j).has(x,y))return Choose+j;
      if(pickRelease.has(x,y)&&canRemove())return Release;
      if(pickCancel.has(x,y))return Cancel;
      if(pickConfirm.has(x,y)&&pending())return Apply;
      return -1;
    }
    if(b.readOnly){
      if(inkButton(4).has(x,y))return Back;
      if(y<88||y>=698)return -1;
    }
    if(!shuList()&&RectI{1052,159,385,538}.has(x,y)&&canChoose())return Appoint;
    if(inkButton(1).has(x,y)&&canReleaseTab())return ReleaseTab;
    if(inkButton(2).has(x,y)&&canReleaseAll())return ReleaseAll;
    
    if(inkButton(0).has(x,y)&&b.ok&&!pending())return Automatic;
    if(inkButton(3).has(x,y))return Records;
    if(rankBox.has(x,y)&&b.ok)return RankHelp;
    if(b.preview&&RectI{39,718,417,66}.has(x,y))return TestRank;
    if(inkButton(4).has(x,y))return Back;
    if(hasRail())for(int i=first();i<=last();++i)if(rail(i).has(x,y))return Section+i;
    for(int i=0;i<tabCount();i++)if(navRect(i).has(x,y))return Tab+nav(i);
    for(int i=0;i<maxCards;i++)
      if(views()[group].seats[i]&&cardRect(i).has(x,y))return Post+i;
    const int action=pending()?2:0;
    for(int i=action;i<action+2;i++)if(act(i).has(x,y))return Release+i;
    return -1;
 }
 bool press(int a){
   if(armyScroll()&&shuList()&&!wait&&a>=shuRoster::firstFilter&&a<shuRoster::firstFilter+3){
      showRoll(a-shuRoster::firstFilter,false);note.clear();refresh();return false;
   }
   if(b.readOnly){
      if(canBrowse()&&a==ForceMenu){
         if(forceMenu)dismissForces();
         else{forceMenu=true;offset=std::clamp(selectedForce-forceRows/2,0,limit());wheelDelta=0;hover=-1;}
         return false;
      }
      if(forceMenu){
         if(a>=ForceRow&&a<ForceRow+int(directoryBooks.size()))chooseForce(a-ForceRow);
         else if(a==Back||a==ForceDismiss)dismissForces();
         return false;
      }
      if(a==Back)return true;
      if(armyScroll()&&!shuList()&&(a==151||a==152))scrollTo(armyPage(index)+(a==151?-1:1));
      if(a>=Tab&&a<Tab+7){
        for(int j=0;j<viewCount();j++)if(views()[j].tab==a-Tab){selectGroup(j);break;}
      }else if(a>=Section+first()&&a<=Section+last())selectGroup(a-Section);
      else if(a>=Post&&a<Post+maxCards&&views()[group].seats[a-Post])index=a-Post;
      return false;
   }
   if(!mode&&a==army::Enter&&canEditArmy()){
      cancel();rankPinned=false;editor.begin(b,seat());mode=army::mode;return false;
   }
   if(mode==army::mode){
      if(wait)return false;
      auto& e=editor;
      if(e.discard){
         if(a==army::Discard){e={};cancel();}
         else e.discard=false;
      }else if(a==Back||a==army::Exit||a==army::Return){
         if(e.review){e.review=false;estimateTicket=0;estimate={};req={};e.hint.clear();}
         else if(!e.changes.empty())e.discard=true;
         else{e={};cancel();}
      }else if(!e.review&&a==army::Review&&!e.changes.empty()){
         if(!e.marked.empty()){e.hint=L"체크한 무장을 배치하거나 체크를 해제하세요.";return false;}
         req=e.plan;e.review=true;e.reviewPos=0;e.hint.clear();estimate={};estimateTicket=0;
      }else if(e.review&&a==army::Commit&&estimate.quote.proof){
         req.armyProof=estimate.quote.proof;wait=true;mode=0;note=L"군부 인사 확인 중";
      }else if(!e.review)e.act(b,a);
      return false;
   }
   if(!mode&&!wait&&a==RankHelp){rankPinned=!rankPinned;return false;}
   if(a==RankBody||(a==King&&!crownVisible()))return false;
   if(rankPinned){rankPinned=false;if(a==Back)return false;}
   if(armyScroll()&&!shuList()&&(a==151||a==152)){scrollTo(armyPage(index)+(a==151?-1:1));return false;}
   if(wait)return false;
   if(mode==5){
     if(a==Back||a==Cancel)cancel();
     else if(a>=HanSelect&&a<HanSelect+headCount(b.realm())){
       const int k=generalAt(b.realm(),a-HanSelect);
       if(k==b.head){cancel();return false;}
       if(!mayOpen(b,k)){
          const auto* chief=b.get(b.office[k].who);
          if(!b.office[k].open||!chief||!chief->eligible)note=L"군부에 임명된 장군을 선택하십시오.";
          else if(aide(b.realm(),chief->other(k)))note=chief->name+L"의 개부 속관직을 먼저 해임하십시오.";
          else if(int s=b.hanBlocker(k)){
             const auto* p=b.get(b.office[s].who);
             const int army=p->other(s);
             note=p->name+L"의 "+b.title(army)+L"("+std::to_wstring(band(b.realm(),army))+L"위계) 겸직을 먼저 정리하십시오.  ·  "
                 +b.title(k)+L" 개부 시 "+std::to_wstring(band(b.realm(),k)+1)+L"~10위계만 겸직 가능";
          }else note=L"개부할 수 없는 장군입니다.";
          return false;
       }
       req=openRequest(b,k);mode=0;wait=true;note=L"개부 확인 중";
     }
     return false;
   }
   if(!mode&&a==Automatic&&shuUI()&&tab()==5&&!b.hasHead())a=HanChoose;
   if(!mode&&a==HanChoose&&b.ok&&tab()==5&&!pending()){
     cancel();mode=5;
      if(shuChief()){
         // Keep the selected aide in index. The table stores the original general id for each sorted row.
         int unused=0;roll.build(b,0,unused,false,true);offset=roll.start;hover=-1;
         if(b.hasHead())for(int j=0;j<roll.size;++j)if(roll.row[j].k==b.head){
            offset=std::clamp(j-visibleRows()+1,0,limit());break;
         }
      }
      return false;
   }
   if(mode==4){
      if(a==LiangToggle&&canToggleLiang()){previewStaff(autoScope,!req.preferLiang);return false;}
      if(a>=Scope&&a<=Directory)previewStaff(!b.realm()&&a==Scope+2?4:a-Scope,a==Directory||autoScope==3||!canToggleLiang()||req.preferLiang);
      if(a==Back||a==Cancel)cancel();
      if(a==Yes&&autoScope!=3&&staffCount(req)>0){mode=0;wait=true;note=b.realm()?L"자동임명 확인 중":autoScope==4?L"전체임명 확인 중":L"관부임명 확인 중";}
      return false;
   }
   if(mode==6){
      if(a==Cancel||a==Back){cancel();return false;}
      if(a>kingdoms::rowAction&&a<=kingdoms::rowAction+kingdoms::count){
         const int id=a-kingdoms::rowAction;
         if(b.canChooseName(id))req.country=id;
      }
      if(a==kingdoms::nextAction&&b.canChooseName(req.country))mode=3;
      return false;
   }
   if(mode==3){
      if(a==Cancel&&req.event==kingdoms::grant){mode=6;return false;}
      if(a==Cancel||a==Back)cancel();
      else if(a==Yes&&(!kingdoms::action(req.event)||legalName(b,req))&&(!isRelease(req.event)||releaseMatches(b,req))){mode=0;wait=true;}
      return false;
   }
   if(mode==2){
      if(a==Back||a==Cancel)cancel();
      if(a>Save&&a<Save+6){req={b.force,b.ruler,0,0,0,2,a-Save};mode=3;}
      if(a>=Load&&a<Load+6&&!b.logs[a-Load].empty()){req={b.force,b.ruler,0,0,0,3,a-Load};mode=3;}
      if(a==Clear){req={b.force,b.ruler,0,0,0,4,0};mode=3;}
      return false;
   }
   if(mode){
      if(a>=SortHeader&&a<SortHeader+CandidateColumns){sortCandidates(a-SortHeader,true);return false;}
      if(a==OnlyDual||a==AllPeople||a==OnlyIdle){refresh(a==OnlyDual,a==OnlyIdle,sortColumn);mode=1;return false;}
      if(a==Back||a==Cancel){refresh();return false;}
      if(a==Release&&canRemove())pick(b.office[seat()].who,true);
      if(a>=Choose&&a<Choose+candidateRows&&offset+a-Choose<int(pool.size()))pick(pool[offset+a-Choose]);
      if(a==Apply&&pending()){wait=true;mode=0;note=L"임명 조건 확인 중";}
      return false;
   }
   if(a==ReleaseTab&&canReleaseTab()){cancel();req=releaseRequest(b,tab());mode=3;return false;}
   if(a==ReleaseAll&&canReleaseAll()){cancel();req=releaseRequest(b);mode=3;return false;}
   if(a==Automatic&&shuUI()&&b.ok&&!pending()){
      const bool aides=tab()==5;cancel();
      req=planStaff(b,group,aides?5:4);
      if(!staffCount(req)){
         note=aides?(countHeld(b,5).seats>=headquarters::capacity(5,b.realm())-1?L"개부 속관이 모두 임명되었습니다.":L"임명 가능한 무관직자가 없습니다."):L"변경할 인사가 없습니다.";
      }else{wait=true;note=L"자동임명 중";}
      return false;
   }
   if(a==Automatic&&b.ok&&!pending()){previewStaff(b.realm()?1:4);return false;}
   if(a==Records&&b.ok){cancel();mode=2;return false;}
   if(a==King&&canName()&&!pending()){cancel();req=playerCrown(b);mode=req.event==kingdoms::grant?6:3;return false;}
   if(a==TestRank&&b.preview){const int keep=seat();b.crown=false;b.cities=b.tier>=3?1:titles::threshold[b.tier+1];b.unlock();b.sortList();focus(keep);refresh();return false;}
   if(a==Back){if(pending()){refresh();return false;}return true;}
   if(a==Tab&&!b.firstTabVisible()){if(!pending())note=L"후부터 승상부를 볼 수 있습니다.";return false;}
   if(a>=Tab&&a<Tab+7){
     for(int j=0;j<viewCount();++j)if(views()[j].tab==a-Tab){selectGroup(j);break;}
   }
   if(a>=Section+first()&&a<=Section+last())selectGroup(a-Section);
   if(a>=Post&&a<Post+maxCards&&views()[group].seats[a-Post]){
     index=a-Post;refresh();if(canChoose())mode=1;
   }
   if(a==Undo)refresh();
   if(a==Appoint&&canChoose()){refresh();mode=1;}
   if(a==Recommend&&recommend())pick(recommend());
   if(a==Release&&canRemove())pick(b.office[seat()].who,true);
   if(a==Apply&&pending()){wait=true;note=L"임명 조건 확인 중";}
   return false;
 }
};

