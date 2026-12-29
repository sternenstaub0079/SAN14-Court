#pragma once
// The active military post supplies rank. No office effects feed back into base stats.
namespace commandStaff {
struct Job {
 bool admin;
 int lead,war,intel,politics;
 int fit(const Man& m)const{
   return lead*m.stats[0]+war*m.stats[1]+intel*m.stats[2]+politics*m.stats[3];
 }
};
inline bool fullDual(const Book& b,int k){
 if(!b.realm())return k==159;
 const wchar_t* title=b.isHan()?han::posts[k].title:b.isWu()?wu::posts[k].title:wei::posts[k].title;
 return !wcscmp(title,L"사마");
}
inline Job job(const Book& b,int k){
 if(!b.realm()){
   const auto w=civilShu::profile(k);
   return {k!=159&&k!=150&&k!=152&&k!=158,w.t,w.w,w.i,w.p};
 }
 const wchar_t* n=b.isHan()?han::posts[k].title:b.isWu()?wu::posts[k].title:b.isWei()?wei::posts[k].title:seats[k];
 int ref=!wcscmp(n,L"사마")?159:!wcscmp(n,L"종사중랑")?152:!wcscmp(n,L"참군")?158:
   !wcscmp(n,L"장사")?160:!wcscmp(n,L"군정")?149:!wcscmp(n,L"주부")?154:145;
 if(!wcscmp(n,L"군사"))return {false,20,0,80,0};
 if(!wcscmp(n,L"중호군"))return {false,70,30,0,0};
 auto w=civilShu::profile(ref);
 return {ref!=159&&ref!=152&&ref!=158,w.t,w.w,w.i,w.p};
}
constexpr int radius(int lead,int charm,int rank){
 int v=(lead*7+charm*3)/10+(4-rank)*2;
 return v>=90?3:v>=80?2:1;
}
constexpr int distance(int a,int b){
 int dx=b%220-a%220;if(dx<0)dx=-dx;
 int dy=2*(b/220-a/220)+int(!(b&1))-int(!(a&1));if(dy<0)dy=-dy;
 return dx>=dy?dx:(dx+dy)/2;
}
struct Result {int military=0,admin=0,eff=0,range=0;};
struct Totals {
 int army=0,desk=0,n=0,m=0;
 // Common denominator is 17000 per office. Round down only the final efficiency.
 int numerator()const{return std::min(2*desk*n,army*m+desk*n);}
 Result result(int base)const{
   if(!n||!m||!base)return {};
   int effect=numerator()/(340*n*m);
   return {army/(170*n),desk/(170*m),effect,base+effect/30};
 }
};
struct Aide {int who=0,points=0;bool admin=false;};
struct Plan {
 int chief=0,base=0,count=0;
 Aide posts[13]{};
 template<class Present> Result evaluate(Present present)const{
   if(!chief||!present(chief))return {};
   Totals t{};
   for(int i=0;i<count;i++){
     const auto& a=posts[i];int v=a.who&&present(a.who)?a.points:0;
     if(a.admin){++t.m;t.desk+=v;}else{++t.n;t.army+=v;}
   }
   return t.result(base);
 }
 Result nominal()const{return evaluate([](int){return true;});}
};
inline Plan make(const Book& b){
 Plan p{};
 if(!b.ok||!b.hasHead())return p;
 auto h=b.get(b.office[b.head].who);
 if(!h||!h->eligible||!h->holds(b.head)||b.suspended(b.head))return p;
 p.chief=h->id;p.base=radius(h->stats[0],h->stats[4],12-precedence::level(b,b.head));
 const Group& g=b.isHan()?hanViews[4]:b.isWu()?wuViews[4]:b.isWei()?weiViews[4]:shuViews[4];
 for(int k:g.seats)if(k&&p.count<13){
    const auto j=job(b,k);
    auto& a=p.posts[p.count++];a.admin=j.admin;
    const auto* m=b.get(b.office[k].who);
    if(!m||!m->eligible||!m->holds(k)||b.suspended(k))continue;
    a.who=m->id;
    a.points=std::clamp(j.fit(*m),0,8500)*(m->other(k)&&!fullDual(b,k)?1:2);
 }
 return p;
}
inline S percent(int bp){
 S x=std::to_wstring(bp/100);
 if(bp%100){x+=L".";x+=wchar_t('0'+bp/10%10);if(bp%10)x+=wchar_t('0'+bp%10);}
 return x+L"%";
}
inline S summary(Result r){
 if(!r.range)return L"개부할 장군을 선택하십시오";
 return L"출진 시 "+std::to_wstring(r.range)+L"칸   운영 "+std::to_wstring(r.eff)+L"%   군무 "+std::to_wstring(r.military)+L"%   행정 "+std::to_wstring(r.admin)+L"%   공방  본인 +"+percent(r.eff*10)+L"  주변 +"+percent(r.eff*5);
}
}
