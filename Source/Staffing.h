#pragma once
// Base LDR / WAR / INT / POL / CHA. All five weights add up to 100.
struct Profile {const wchar_t* title;int w[5];};
static constexpr Profile duties[]={
 {L"국정",{20,0,25,35,20}},
 {L"지휘",{60,20,15,0,5}},
 {L"무용",{30,60,10,0,0}},
 {L"군략",{30,5,55,10,0}},
 {L"행정",{0,0,25,60,15}},
 {L"군수",{20,0,30,50,0}},
 {L"외교",{0,0,25,20,55}},
 {L"학술",{0,0,60,30,10}},
 {L"수비",{50,30,15,5,0}},
 {L"군정",{45,10,30,15,0}}
};
static constexpr int assignments[2][N+1]={
{0,1,0,4,0,6,6,6,6,4,4,7,6,6,0,4,9,3,4,4,4,4,3,3,3,1,3,3,5,4,4,4,4,4,4,4,4,4,9,6,6,8,5,4,6,6,5,5,5,5,5,5,1,1,1,1,1,1,1,1,1,8,1,1,2,2,2,2,2,2,2,2,2,7,7,6,6,6,0,6,7,7,4,4,4,7,7,7,5,6,6,4,7,5,4,7,5,4,0,4,4,2,2,2,2,2,9,3,5,2,1,2,2,8,5,2,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,2,2,1,1,3,1,1,1,1,1,2,1,1,1,4,4,9,5,9,3,3,3,3,4,2,2,2,3,9,4,3},
{0,1,0,4,0,0,0,7,6,4,4,0,7,4,4,7,0,0,0,7,7,7,4,7,0,9,0,0,0,4,4,4,4,4,4,4,6,9,5,6,6,8,5,4,6,6,5,5,0,0,0,0,1,1,1,8,1,1,1,1,1,1,1,1,0,0,0,0,0,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,4,0,1,7,0,1,0,0,0,0,2,4,9,2,2,1,0,1,8,0,2,1,1,2,1,1,0,8,9,1,0,1,0,0,9,1,2,8,8,8,8,0,0,8,0,2,2,0,1,0,1,2,9,1,2,1,4,0,0,3,4,0,0,0,0,3,3,0,0,5,0,4,4,9,9,9,3}};
inline Profile roleOf(const Book& b,int k){
 if(aide(b.realm(),k)){
    const auto r=commandStaff::job(b,k);
    return {r.admin?L"행정":L"군무",{r.lead,r.war,r.intel,r.politics,0}};
 }
 if(b.realm()==0&&!martial(0,k)){
   const auto w=civilShu::profile(k);return {w.t?L"국정":w.i>w.p?L"책략":L"행정",{w.t,w.w,w.i,w.p,w.c}};
 }
 if(!martial(b.realm(),k)){
    int t=courtTab(b.realm(),k);
    int ref=b.isWu()&&(t==0||t==2)?headquarters::wuRef(k):0;
    const wchar_t* n=b.isHan()?han::posts[k].title:b.isWu()?wu::posts[k].title:wei::posts[k].title;
    if(!ref)for(int g:{0,1,2,4}){
       for(int j:shuViews[g].seats)if(j&&n&&seats[j]&&!wcscmp(n,seats[j])){ref=j;break;}
       if(ref)break;
    }
    if(!ref)ref=t==0?27:t==2?30:18;
    const auto w=civilShu::profile(ref);
    return {w.t?L"국정":w.i>w.p?L"책략":L"행정",{w.t,w.w,w.i,w.p,w.c}};
 }
 if(b.isHan())return duties[han::posts[k].role];
 if(b.isWu())return duties[wu::posts[k].role];return duties[assignments[b.isWei()?1:0][k]];}
inline S civilWeights(const Book& b,int k){
 auto r=roleOf(b,k);S out;const wchar_t* names[]={L"통",L"무",L"지",L"정",L"매"};
 for(int i=0;i<5;++i)if(r.w[i]){if(!out.empty())out+=L"  ";out+=names[i];out+=std::to_wstring(r.w[i]);}
 return out;
}
inline int fitOf(const Book& b,int k,const Man& m){
 const auto& d=roleOf(b,k);int total=0;
 for(int j=0;j<5;++j)total+=d.w[j]*m.stats[j];
 return total;
}
inline S points(int value){
 const int tenths=(value+5)/10;return std::to_wstring(tenths/10)+L"."+std::to_wstring(tenths%10);
}
inline int staffCount(const Request& req){
 int n=0;for(int k=1;k<=N;k++)if(req.plan[k])++n;return n;
}
inline int groupCount(const Book& b){return b.isHan()?5:b.isWei()?int(sizeof(weiViews)/sizeof(Group)):int(sizeof(shuViews)/sizeof(Group));}
inline const Group* groupList(const Book& b){return b.isHan()?hanViews:b.isWu()?wuViews:b.isWei()?weiViews:shuViews;}
inline unsigned staffingBasis(const Book& b){
 unsigned h=2166136261u;
 auto add=[&](int v){h=(h^unsigned(v))*16777619u;};
 add(b.ruler);add(b.force);add(b.date);add(b.tier);add(b.head);
 for(int k=1;k<=N;++k){add(b.office[k].who);add(b.office[k].open);}
 for(auto& m:b.men){add(m.id);add(m.eligible);add(m.merit);for(int v:m.stats)add(v);}
 return h;
}
// CE KO's officer 440 is Zhuge Liang. The same numeric seat is unrelated in Wei.
constexpr int liangId=440,chancellor=14;
inline bool includesChancellery(const Book& b,int group,int scope){
 return b.ok&&isShu(b.ruler)&&scope>=0&&scope<=2&&group>=0&&group<groupCount(b)&&
        b.tier==4&&b.office[chancellor].open&&(scope==2||groupList(b)[group].tab==0||(!b.realm()&&groupList(b)[group].tab==2));
}
inline bool canPrioritize(const Book& b,int group,int scope){
 if(!includesChancellery(b,group,scope))return false;
 const auto z=b.get(liangId);
 if(b.vacanciesOnly&&((z&&!z->idle())||b.office[chancellor].who))return false;
 if(!z||!z->eligible||!z->measured()||z->extra||z->holds(chancellor))return false;
 // Do not touch manual dual posts, generals or unrelated appointments outside the scope.
 if(z->old&&!inChancellery(z->old)&&courtTab(0,z->old)!=2&&(scope!=2||martial(false,z->old)||!b.office[z->old].open))return false;
 const auto current=b.get(b.office[chancellor].who);
 return !b.office[chancellor].who||(current&&current->eligible&&!current->extra);
}
inline bool reserveLiang(const Book& b,int group,int scope){
 if(scope==2||!isShu(b.ruler)||b.tier!=4||b.office[chancellor].who||includesChancellery(b,group,scope))return false;
 auto z=b.get(liangId);return z&&z->idle()&&z->eligible&&z->measured();
}
inline const Man* bestIdle(const Book& b,int k,bool reserve=false){
 const Man* best=nullptr;
 for(const auto& p:b.men){
   if(!p.eligible||!p.idle()||p.id<=0||p.id==b.ruler||!p.measured()||(reserve&&p.id==liangId))continue;
   int score=fitOf(b,k,p),prior=best?fitOf(b,k,*best):-1;
   if(!best||score>prior||(score==prior&&(p.merit>best->merit||(p.merit==best->merit&&p.id<best->id))))best=&p;
 }
 return best;
}
inline bool placeChancellor(Book& b,Request& r){
 if(!includesChancellery(b,r.from,r.slot))return true;
 const int previous=b.office[chancellor].who;
 const Man* best=nullptr;
 if(r.preferLiang&&canPrioritize(b,r.from,r.slot))best=b.get(liangId);
 else if(!previous)best=bestIdle(b,chancellor);
 if(!best)return true;
 const int from=best->old,person=best->id; // change() may reorder b.men
 Request move{b.force,b.ruler,from,chancellor,person};move.incumbent=previous;
 if(!change(b,move))return false;
 r.plan[chancellor]=person;
 if(previous&&from){
   // Preserve both incumbents and never create an additional post for either.
   if(!change(b,{b.force,b.ruler,0,from,previous}))return false;
   r.plan[from]=previous;
 }
 return true;
}
// Wei central secretariat. Use roster IDs, never displayed names (e.g. Liu Bang).
struct WeiChief {int seat,person;};
constexpr WeiChief weiChiefs[]={{20,960},{21,559}}; // Liu Fang, Sun Zi
inline bool weiChiefScope(const Book& b,int group,int scope){
 return b.ok&&b.isWei()&&b.office[20].open&&b.office[21].open&&scope>=0&&scope<=2&&group>=0&&group<groupCount(b)&&
        (scope==2||groupList(b)[group].tab==0||(!b.realm()&&groupList(b)[group].tab==2));
}
inline bool availableChief(const Book& b,WeiChief c){
 const auto* p=b.get(c.person);
 return b.office[c.seat].open&&p&&p->eligible&&p->id!=b.ruler;
}
inline bool placeWeiChiefs(Book& b,Request& r){
 const bool zhao=b.isWu()&&b.office[wu::marshal].open&&
    (r.slot==2||groupList(b)[r.from].tab==4);
 if(!zhao&&!weiChiefScope(b,r.from,r.slot))return true;
 struct Move {int id,to,from,previous;};
 Move todo[2]{};int count=0;
 for(int j=0;j<(zhao?1:2);++j){
   auto c=zhao?WeiChief{wu::marshal,wu::zhangZhao}:weiChiefs[j];
   const Man* p=b.get(c.person);
   if(!availableChief(b,c)||p->holds(c.seat))continue;
   if(b.vacanciesOnly&&(b.office[c.seat].who||!p->idle()))continue;
   // A single appointment moves, never becomes a new dual. Retain an existing military half.
   const int source=p->extra?b.replaceFor(*p,c.seat):p->old;
   todo[count++]={p->id,c.seat,source,0};
 }
 // Release both sources before either target: handles reversed appointments and chains.
 for(int i=0;i<count;i++){
   auto x=todo[i];
   if(x.from&&!change(b,{b.force,b.ruler,x.from,0,x.id}))return false;
 }
 for(int i=0;i<count;i++){
   auto& x=todo[i];
   x.previous=b.office[x.to].who;
   Request move{b.force,b.ruler,0,x.to,x.id};move.incumbent=x.previous;
   if(!change(b,move))return false;
   r.plan[x.to]=x.id;
 }
 // Move a replaced incumbent to the vacated seat where possible. Never displace a third party.
 for(int i=0;i<count;i++){
   auto x=todo[i];if(!x.previous)continue;
   int k=x.from;
   if(count==2&&k==todo[1-i].to)k=todo[1-i].from;
   if(!k||!b.office[k].open||b.office[k].who)continue;
   Request swap{b.force,b.ruler,0,k,x.previous};
   if(!permitted(b,swap))continue;
   if(!change(b,swap))return false;
   r.plan[k]=x.previous;
 }
 return true;
}
inline bool placeChiefs(Book& b,Request& r){
 if(!placeWeiChiefs(b,r))return false;
 if(!placeChancellor(b,r))return false;
 return true;
}
#include "OptimalStaff.h"
// Scope 0 = selected group, 1 = tab, 2 = entire court.
// Only the remaining vacancies and unassigned candidates enter the ranked queue.
inline Request planStaff(const Book& source,int group,int scope,bool prefer=true){
 Request result{source.force,source.ruler,0,0,0,5,scope};
 if(!source.ok||group<0||group>=groupCount(source)||scope<0||(scope>2&&optimal::scopeOf(source,group,scope)<0))return result;
 result.from=group;result.basis=staffingBasis(source);
 result.preferLiang=prefer&&canPrioritize(source,group,scope);
 const int t=optimal::scopeOf(source,group,scope);
 if(t>=0){optimal::Matcher(source,t).plan(result);return result;}
 Book b=source;
 if(!placeChiefs(b,result))return Request{};
 const Group* views=groupList(b);
 std::vector<int> seats;std::vector<const Man*> roster;bool seen[N+1]{};
 for(int j=0;j<groupCount(b);++j){
   if((scope==0&&j!=group)||(scope==1&&views[group].tab!=views[j].tab))continue;
   for(int k:views[j].seats)if(k&&!seen[k]&&b.office[k].open&&!b.office[k].who&&!b.suspended(k)){
     seen[k]=true;seats.push_back(k);
   }
 }
 const bool reserve=reserveLiang(b,group,scope);
 for(auto& m:b.men)if((!reserve||m.id!=liangId)&&m.eligible&&m.id>0&&m.id!=b.ruler&&m.idle()&&m.measured())roster.push_back(&m);
 if(seats.empty()||roster.empty())return result;
 // Equal grades keep screen order. Only break equal scores by merit and then ID.
 std::stable_sort(seats.begin(),seats.end(),[&](int a,int c){
   return precedence::level(b,a)>precedence::level(b,c);
 });
 for(int k:seats){
   auto best=roster.begin();
   int high=-1;
   for(auto it=roster.begin();it!=roster.end();++it){
     const auto& person=**it;
     const int score=fitOf(b,k,person);
     if(score>high||(score==high&&(person.merit>(*best)->merit||
        (person.merit==(*best)->merit&&person.id<(*best)->id)))){
       best=it;high=score;
     }
   }
   result.plan[k]=(*best)->id;
   *best=roster.back();roster.pop_back();
   if(roster.empty())break;
 }
 return result;
}
inline bool staffApply(Book& b,const Request& r){
 if(!b.ok||r.event!=5||r.force!=b.force||r.ruler!=b.ruler||staffCount(r)<1||r.basis!=staffingBasis(b))return false;
 auto fresh=planStaff(b,r.from,r.slot,r.preferLiang);
 if(fresh.preferLiang!=r.preferLiang||r.from<0||r.from>=groupCount(b)||r.slot<0||(r.slot>2&&optimal::scopeOf(b,r.from,r.slot)<0))return false;
 if(memcmp(r.plan,fresh.plan,sizeof(r.plan))!=0)return false;
 const int t=optimal::scopeOf(b,r.from,r.slot);
 if(t>=0)return optimal::apply(b,r,t);
 Book next=b;
 Request chief{b.force,b.ruler,r.from,0,0,5,r.slot};chief.preferLiang=r.preferLiang;
 if(!placeChiefs(next,chief))return false;
 for(int k=1;k<=N;k++)if(int id=r.plan[k]){
   if(chief.plan[k]){if(chief.plan[k]!=id||next.office[k].who!=id)return false;continue;}
   auto m=next.get(id);
   if(!m||!m->idle()||!m->measured()||!permitted(next,{next.force,next.ruler,0,k,id}))return false;
   for(auto& candidate:next.men)if(candidate.id==id){if(!next.attach(candidate,k))return false;break;}
 }
 next.sortList();b=std::move(next);return true;
}