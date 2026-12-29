#pragma once
// Only a department request may move full-time incumbents. Manual dual jobs
// and the separate military commander are never included in the movable pool.
namespace optimal {
inline int scopeOf(const Book& b,int group,int scope){
 if(scope==5&&supported(b.ruler)&&group==4&&b.hasHead())return 5;
 if(scope==4&&supported(b.ruler)&&group>=0&&group<groupCount(b))return 6;
 if(scope<0||scope>1||group<0||group>=groupCount(b))return -1;
 int t=groupList(b)[group].tab;
 return t==5&&b.hasHead()?5:b.realm()==0&&((t==0&&!b.locked())||(t==2&&b.tier>=3))?0:-1;
}
inline bool inside(const Book& b,int k,int tab){
 int t=courtTab(b.realm(),k);return tab==6?t!=5&&k!=b.head&&listed(b.realm(),k):t==tab||(!tab&&!b.realm()&&t==2);
}
inline int raw(const Book& b,int k,const Man& m){
 return aide(b.realm(),k)?commandStaff::job(b,k).fit(m):fitOf(b,k,m);
}
struct Row {int key;bool admin;int weight;};
struct Option {int gain=0,raw=0,merit=0,keep=0;};
struct Pick {
 int who[N+1]{},mask=0;
 int army=0,desk=0,fit=0,merit=0,keep=0,value=-1;
};
struct Matcher {
 const Book& b;int tab;
 commandStaff::Totals fixed{};
 std::vector<Row> rows;
 std::vector<const Man*> pool;
 std::vector<std::vector<Option>> options;
 std::vector<int> rule;
 Pick best{};
 int calls=0;
 Matcher(const Book& book,int t):b(book),tab(t){}
 void setup(bool vacancies=false){
   bool movable[N+1]{};
   for(int part:{tab,2})if(part==tab||!tab)for(int k:headquarters::panel(part,b.realm()).seats)if(k&&b.office[k].open&&!b.suspended(k)){
      const auto* p=b.get(b.office[k].who);
      bool admin=tab&&commandStaff::job(b,k).admin;
      if(tab){if(admin)++fixed.m;else ++fixed.n;}
      bool pin=b.office[k].who&&((vacancies)||!p||p->extra||!p->eligible||!p->measured()||!p->holds(k));
      if(pin){
        if(tab&&p&&p->eligible&&p->holds(k)){
           int pts=std::min(8500,raw(b,k,*p))*(p->other(k)&&!commandStaff::fullDual(b,k)?1:2);
           (admin?fixed.desk:fixed.army)+=pts;
        }
        continue;
      }
      rows.push_back({k,admin,1});
      movable[k]=true;
   }
   for(auto& p:b.men)if(p.id!=b.ruler&&p.id>0&&p.eligible&&p.measured()&&!p.extra&&
       (p.idle()||(p.old>0&&p.old<=N&&movable[p.old]&&b.office[p.old].who==p.id)))pool.push_back(&p);
   std::sort(pool.begin(),pool.end(),[](auto a,auto b){return a->id<b->id;});
   rule.resize(pool.size());
   for(auto row:rows){
      options.emplace_back();
      for(const auto* p:pool){
        int r=raw(b,row.key,*p);
        options.back().push_back({tab?2*std::min(8500,r):civilShu::contribution(row.key,r),r,std::clamp(p->merit,0,30000),p->old==row.key});
      }
   }
 }
 // Rectangular maximum weight matching. One zero-valued vacancy per seat.
 // Signed rules separate required and forbidden administrative candidates.
 Pick solve(int mode,int skip=-1){
   ++calls;
   const int n=int(rows.size()),c=int(pool.size()),w=c+n;
   using I=long long;constexpr I inf=1LL<<61;
   std::vector<I> v(w+1),dist(w+1);
   std::vector<int> owner(w+1),prev(w+1);
   std::vector<BYTE> used(w+1);
   I u[N+1]{};
   for(int i=1;i<=n;++i){
     owner[0]=i;int j0=0;
     std::fill(dist.begin(),dist.end(),inf);std::fill(used.begin(),used.end(),0);
     do{
       used[j0]=1;int i0=owner[j0],j1=0;I delta=inf;
       auto& row=rows[i0-1];
       for(int j=1;j<=w;++j)if(!used[j]){
          I weight=0;
          if(j<=c){
             const int f=rule[j-1];const auto& e=options[i0-1][j-1];
             if(mode==7){
               weight=I(e.gain)*1000000LL+e.keep*10000+std::min(e.merit,19000)/2+1;
               if(priority(row.key,pool[j-1]->id))weight+=1000000000000000LL;
             }else if(skip==j-1||(f<0&&row.admin)||(tab&&f>0&&!row.admin))weight=-inf/2;
             else{
               int gain=tab?e.gain*(row.admin?fixed.n:mode==1?0:fixed.m):e.gain;
               weight=I(gain)*200000000000LL+I(e.raw)*6000000+I(e.merit)*16+e.keep+1;
               if(!tab){
                 // Lexicographic: pinned chief, activation when feasible, then weighted efficiency, then fit and continuity.
                 weight=I(gain)*300000000LL+I(e.raw)*1000+e.keep*50+e.merit/1000+1;
                 if(courtTab(0,row.key)==2&&mode==2)weight+=40000000000000000LL;
                 if(row.key==14)weight+=60000000000000000LL;
                 if(row.key==14&&f==2)weight+=80000000000000000LL;
               }
               if(tab&&f>0)weight+=100000000000000000LL;
             }
          }
          I cost=-weight-u[i0]-v[j];
          if(cost<dist[j]){dist[j]=cost;prev[j]=j0;}
          if(dist[j]<delta){delta=dist[j];j1=j;}
       }
       for(int j=0;j<=w;++j)if(used[j]){u[owner[j]]+=delta;v[j]-=delta;}else dist[j]-=delta;
       j0=j1;
     }while(owner[j0]);
     do{int j1=prev[j0];owner[j0]=owner[j1];j0=j1;}while(j0);
   }
   Pick p{};p.army=fixed.army;p.desk=fixed.desk;
   for(int j=0;j<c;++j){
     if(!owner[j+1]){if(tab&&rule[j]>0)return Pick{};continue;}
     int i=owner[j+1]-1;
     auto& e=options[i][j];
     p.who[i]=pool[j]->id;p.fit+=e.raw;p.merit+=e.merit;p.keep+=e.keep;
     (rows[i].admin?p.desk:p.army)+=e.gain;
   }
   p.value=tab?std::min(2*p.desk*fixed.n,p.army*fixed.m+p.desk*fixed.n):p.army;
   return p;
 }
 void accept(const Pick& p){
    if(std::tie(p.value,p.fit,p.merit,p.keep)>std::tie(best.value,best.fit,best.merit,best.keep))best=p;
 }
 // The lower of administration and the two-role average is the objective.
 // Solve for both upper bounds. If they disagree, split on one administrative
 // candidate. Every feasible assignment belongs to exactly one child.
 void search(){
    auto sum=solve(0);if(sum.value<0)return;
    accept(sum);
    int bound=sum.army*fixed.m+sum.desk*fixed.n;
    if(bound<=best.value)return;
    auto desk=solve(1);if(desk.value<0)return;
    accept(desk);
    if(2*desk.desk*fixed.n<=best.value||bound<=best.value)return;
    int candidate=-1,largest=-1;
    for(int i=0;i<int(rows.size());++i)if(rows[i].admin&&desk.who[i]){
      int id=desk.who[i];bool used=false;
      for(int j=0;j<int(rows.size());++j)if(rows[j].admin&&sum.who[j]==id)used=true;
      if(!used){
         int j=int(std::lower_bound(pool.begin(),pool.end(),id,[](const Man* p,int x){return p->id<x;})-pool.begin());
         if(!rule[j]&&options[i][j].gain>largest){candidate=j;largest=options[i][j].gain;}
      }
    }
    if(candidate<0)return;
    rule[candidate]=1;search();
    if(best.value<bound){rule[candidate]=-1;search();}
    rule[candidate]=0;
 }
 void prime(bool prefer){
   int need=0;
   for(auto row:rows)if(row.key==14||courtTab(0,row.key)==2)++need;
   for(int j=0;j<int(pool.size());j++)if(pool[j]->id==liangId&&(prefer||pool[j]->old==14))rule[j]=2;
   accept(solve(int(pool.size())>=need?2:0));
 }
 // Joint player request. The head is an occupied military seat, not a second job.
 bool priority(int k,int id)const{
    if(!b.realm())return k==14&&id==liangId;
    if(b.isWu())return k==wu::marshal&&id==wu::zhangZhao;
    if(b.isWei())for(auto c:weiChiefs)if(k==c.seat&&id==c.person)return true;
    return false;
 }
 void joint(Request& r){
   bool movable[N+1]{};
   for(int g=0;g<4;++g)for(int k:groupList(b)[g].seats){
     if(!k||k==b.head||!b.office[k].open||b.suspended(k))continue;
     auto p=b.get(b.office[k].who);
     if(b.office[k].who&&(!p||p->extra||!p->eligible||!p->measured()||p->old!=k))continue;
     movable[k]=true;rows.push_back({k,false,precedence::level(b,k)});
   }
   for(auto& m:b.men)if(m.id>0&&m.id!=b.ruler&&m.measured()&&m.eligible&&!m.extra&&
     (m.idle()||(m.old>0&&m.old<=N&&movable[m.old]&&b.office[m.old].who==m.id)))pool.push_back(&m);
   if(pool.empty()||rows.empty())return;
   std::sort(pool.begin(),pool.end(),[](auto x,auto y){return x->id<y->id;});
   rule.resize(pool.size());
   int need=0;
   const int w=b.realm(),chief=!w?14:b.isWu()?1:0;
   for(auto row:rows)if(row.key==chief||courtTab(w,row.key)==2)++need;
   for(auto row:rows){
     int k=row.key,t=courtTab(w,k);options.emplace_back();
     for(auto p:pool){
       auto a=p->stats;int score;
       if(t==4)score=(a[0]+a[1])*201+a[2];
       else if(t==1||t==3)score=a[3]*100+std::clamp(p->merit,0,30000)/310;
       else score=fitOf(b,k,*p);
       int gain=t==4?score*(30+row.weight):
          (t==1||t==3)?score*(4+row.weight):
          score*(80+row.weight*4);
       if(!w&&(t==0||t==2))gain+=civilShu::contribution(k,score)/40;
       if(b.isWu()&&(t==0||t==2))gain+=headquarters::effort(k,score)/40;
       if(k==chief)gain+=20000000;
       if(chief&&t==2&&int(pool.size())>=need)gain+=10000000;
       
       options.back().push_back({gain,score,std::clamp(p->merit,0,30000),p->old==k});
     }
   }
   auto result=solve(7);
   for(int i=0;i<int(rows.size());i++)if(result.who[i]&&result.who[i]!=b.office[rows[i].key].who)
     r.plan[rows[i].key]=result.who[i];
 }
 void plan(Request& r){
   if(tab==6){joint(r);return;}
   setup(r.slot==5);if(rows.empty()||pool.empty())return;
   if(tab==5)search();else prime(r.preferLiang);
   for(int i=0;i<int(rows.size());++i)if(best.who[i]&&best.who[i]!=b.office[rows[i].key].who)
      r.plan[rows[i].key]=best.who[i];
 }
};
inline bool apply(Book& b,const Request& r,int t){
 Book next=b;
 for(int k=1;k<=N;k++)if(int id=r.plan[k]){
   auto p=b.get(id);if(!p||p->extra||!p->eligible||!p->measured()||!inside(b,k,t)||
      !b.office[k].open||b.suspended(k)||(p->old&&!inside(b,p->old,t)))return false;
   if(p->old)next.office[p->old].who=0;
   next.office[k].who=0;
 }
 for(auto& m:next.men)if(m.old&&b.office[m.old].who==m.id&&!next.office[m.old].who){
   if(m.extra||!m.eligible||!inside(b,m.old,t))return false;
   m.old=0;
 }
 for(int k=1;k<=N;k++)if(int id=r.plan[k]){
   auto p=next.get(id);
   if(!p||!p->idle()||!permitted(next,{next.force,next.ruler,0,k,id}))return false;
   for(auto& m:next.men)if(m.id==id){if(!next.attach(m,k))return false;break;}
 }
 next.sortList();b=std::move(next);return true;
}
inline S preview(const Book& b,const Request& r,int t){
 Book d=b;if(!apply(d,r,t))return L"명단을 다시 확인하십시오";
 if(t==6)return L"군부 통솔·무력 우선    ·    제갈량 승상 우선    ·    개부 및 겸직 유지";
 if(t==5){
   auto a=commandStaff::make(b).nominal(),v=commandStaff::make(d).nominal();
   return L"운영 "+std::to_wstring(a.eff)+L" → "+std::to_wstring(v.eff)+L"%    지휘 "+std::to_wstring(a.range)+L" → "+std::to_wstring(v.range)+L"칸    주변 공방 +"+commandStaff::percent(v.eff*5);
 }
 if(b.locked())return L"상서대 13직   ·   승상부는 황제부터 통합";
 auto x=headquarters::makeMarch(b),y=headquarters::makeMarch(d);
 return L"통합 효율 "+commandStaff::percent(x.efficiency())+L" → "+commandStaff::percent(y.efficiency())+L"   전투 기동 +"+commandStaff::percent(y.nominal())+L"   수송 +"+commandStaff::percent(y.truck());

}
}
