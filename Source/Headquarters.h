#pragma once
// Share the panel seat catalogs. Wei includes the three archive seats in its 11-person roster.
namespace headquarters {
inline volatile LONG payOnline=0,spyOnline=0,orderOnline=0,attackOnline=0;
inline volatile LONG absenceOnline=0;
inline volatile LONG recoveryOnline=0;
inline volatile LONG defenseOnline=0,online=0,limitOnline=0,policyOnline=0,foodOnline=0;
constexpr int military=5,civil=0,maxStaff=18;
constexpr int panels[]={civil,1,2,3,military};
constexpr bool validTab(int t){return t==military||(t>=0&&t<=3);}
constexpr const Group& panel(int t,int w){
 if(w==3)return hanViews[t?t-1:0];
 int j=t==5?4:t==4?3:t==3?1:t;
 return w==2?wuViews[j]:w==1?weiViews[j<2?1-j:j]:shuViews[j];
}
constexpr int skip(int t,int w){return w==3?(t==3?2:0):t==1?(w==1?5:w==2?3:2):0;}
constexpr int capacity(int t,int w=0){
 if(!validTab(t)||(w!=3&&t==3)||(t==0&&w==3))return 0;
 int n=0;for(int k:panel(t,w).seats)n+=k!=0;
 return n-skip(t,w)+(t==military);
}
static_assert(capacity(1)==11&&capacity(1,1)==11&&capacity(1,2)==11&&capacity(1,3)==15);
static_assert(capacity(5)==12&&capacity(5,1)==13&&capacity(5,2)==14&&capacity(5,3)==11);
static_assert(capacity(0,0)==15);
static_assert(capacity(2)==13&&capacity(2,1)==13&&capacity(2,2)==8&&capacity(2,3)==14);
constexpr bool needsChief(int t){return t==civil||t==military;}
// The first appointment starts level one. The next cutoffs are 25/50/75/100%.
constexpr int grade(int t,int n,bool chief,int wei=0){
 if(wei==2&&t==military)return chief&&n>0?5:0;
 const int total=capacity(t,wei);
 return !total||n<=0||(needsChief(t)&&!(t==civil&&wei==1)&&!chief)?0:n>=total?5:1+4*n/total;
}
constexpr int ability(int t){return t==military?0:t==civil?2:3;}
constexpr unsigned mask(int kind){
 return kind==0?(1u<<military):kind==2?1u:kind==3?14u:kind==1?((1u<<military)|1u):0u;
}
struct Staff{
 int id[maxStaff]{};
 int count=0,tab=military;
 int wei=0;
 int level()const{return grade(tab,count,id[0]!=0,wei);}
 bool includes(int who)const{return who>0&&std::find(id,id+maxStaff,who)!=id+maxStaff;}
};
constexpr int centralSeats=11;
struct CentralRoster{int count=0;};
inline CentralRoster centralRoster(const Book& b){
 CentralRoster result{};
 if(!b.ok||!b.isWei()||b.suspended(20))return result;
 for(int j=0;j<centralSeats;j++){
   const int k=weiViews[1].seats[j],id=b.office[k].who;
   if(id<=0||id==b.ruler||b.suspended(k))continue;
   if(const auto* m=b.get(id);m&&m->holds(k))++result.count;
 }
 return result;
}
inline Staff collect(const Book& b,int t=military){
 Staff s{};s.tab=t;s.wei=b.realm();
 if(!b.ok||!supported(b.ruler)||!validTab(t)||(t==civil&&s.wei!=1&&b.locked()))return s;
 const auto& group=panel(t,s.wei);
 const int total=capacity(t,s.wei);
 for(int i=0;i<total;++i){
    const int k=t==military?(i?group.seats[i-1]:(b.hasHead()?b.head:0)):group.seats[i+skip(t,s.wei)];
    if(!k)continue;
    const int id=b.office[k].who;
    if(id<=0||id>=6001||id==b.ruler||b.suspended(k))continue;
    const auto* m=b.get(id);if(!m||!m->holds(k)||s.includes(id))continue;
    s.id[i]=id;++s.count;
 }
 return s;
}
inline bool enabled(const Book& b){return b.preview||InterlockedCompareExchange(&online,0,0);}
inline bool limitEnabled(const Book& b){return b.preview||InterlockedCompareExchange(&limitOnline,0,0);}
constexpr int healPct(int n,bool chief){return chief?(10*std::clamp(n,0,13)+6)/13:0;}
#include "MarchPolicy.h"
// Wu preview only. Recruitment and display share one capped contribution.
inline int wuRef(int k){
 switch(k){
 case 1:return 14;case 4:return 9;case 3:return 15;case 101:return 16;
 case 102:case 103:return 27;case 104:return 17;case 8:return 18;
 case 21:return 29;case 22:return 30;case 23:return 34;case 24:return 33;
 case 25:return 82;case 26:return 83;case 27:return 31;case 28:return 32;
 default:return 20;
 }
}
inline int councilFit(int k,const Man& m){return civilShu::profile(wuRef(k)).fit(m);}
inline int groupOf(int k){
 if(k==1)return 0;
 if(k==4||k==3||k==101||k==21||k==22)return 1;
 if(k==102||k==103||k==104||(k>=23&&k<=26))return 2;
 return 3;
}
// Same group shares as Shu, divided among Wu's 1,5,7,8 officials.
inline int workShare(int k){constexpr int shares[]={3360,784,400,140};return shares[groupOf(k)];}
inline int effort(int k,int score){
 int target=9000-1000*groupOf(k);
 return workShare(k)*(std::clamp(score,0,target)*10000/target);
}
struct Council{
 int n=0,secret=0,eff=0;bool chief=false;
 int bonus(int bp)const{return chief&&secret==8?(eff*bp+5000)/10000:0;}
};
template<class Present> inline Council councilLive(const Book& b,Present present){
 Council v;int earned=0,weight=0;
 for(int t:{0,2})for(int k:wuViews[t].seats)if(k){
   weight+=workShare(k);
   auto m=b.get(b.office[k].who);
   if(!b.office[k].open||b.suspended(k)||!m||!m->eligible||!m->holds(k)||!present(m->id))continue;
   v.n++;v.secret+=t==2;v.chief|=k==1;
   earned+=effort(k,councilFit(k,*m))/(m->other(k)&&wuRef(k)!=16?2:1);
 }
 v.eff=weight?(earned+weight/2)/weight:0;
 return v;
}
inline Council council(const Book& b){return councilLive(b,[](int){return true;});}
constexpr int hanBonus(int tier,int sum,int count,int scale){
 return count>0?tier*scale*std::min(sum,count*120)/(count*120):0;
}
static_assert(hanBonus(5,1800,15,10)==50&&hanBonus(5,1500,15,10)==41&&hanBonus(4,2100,14,1)==4&&hanBonus(0,0,0,1)==0);
inline S caption(const Book& b,int t=military){
 const auto team=collect(b,t);
 if(b.isHan()&&t>=1&&t<=3){
   int sum=0;
   for(int id:team.id)if(id>0)if(auto m=b.get(id))sum+=m->stats[2]+m->stats[3];
   auto n=[&](int scale){return std::to_wstring(hanBonus(team.level(),sum,team.count,scale));};
   S a=L"지·정 "+std::to_wstring(team.count?sum/(2*team.count):0)+L"/60   ";
   if(t==1)return a+L"전군 출진 사기 +"+n(1)+L"   부재 시 개발·치안 감점 "+n(10)+L"% 완화";
   if(t==2)return a+L"시정 상한 +"+n(1)+L"   전군 병량 −"+n(1)+L"%";
   return a+L"매 턴 명령서 +"+n(2);
 }
 if(t==military){
   if(!b.preview&&(!InterlockedCompareExchange(&attackOnline,0,0)||!InterlockedCompareExchange(&defenseOnline,0,0)))return L"야전 지휘 미연결";
   return commandStaff::summary(commandStaff::make(b).nominal());
 }
 if(b.isWei()&&t==civil){
   const auto lv=team.level();
   return L"첩보·정찰 군정 획득량 +"+std::to_wstring(lv*5)+L"%   강등·해임 충성 하락 "+std::to_wstring(lv*10)+L"% 완화";
 }
 if(b.isWu()&&t==0){
    auto v=council(b);
    if(!v.chief)return L"승상 공석  ·  연동 효과 중단";
    if(v.secret<8)return L"상서대 "+std::to_wstring(v.secret)+L" / 8   ·   전원 충원 시 수상 기동·공방과 부상 회복 발동";
    const S ten=commandStaff::percent(v.bonus(1000));
    return L"수상 기동 +"+commandStaff::percent(v.bonus(2000))+L"     수상 공격 +"+ten+L"     수상 방어 +"+ten+L"     세력 부상 회복 +"+ten;
 }
 if(b.isHan()&&t==1){
    S s;
    s+=(b.preview||InterlockedCompareExchange(&absenceOnline,0,0))?
        L"   담당관 부재 시 개발·치안 감점 "+std::to_wstring(team.level()*10)+L"% 완화":S(L"   담당관 부재 완화 미연결");
    return s;
 }
 if(t==2){
    S s;
    const S n=std::to_wstring(team.level());
    s+=(b.preview||InterlockedCompareExchange(&policyOnline,0,0))?L"   시정 상한 +"+n:L"   시정 미연결";
    s+=(b.preview||InterlockedCompareExchange(&foodOnline,0,0))?L"   모든 출진부대 병량 소비 −"+n+L"%":L"   병량 미연결";
    return s;
 }
 if(!enabled(b))return L"효과 연결 안 됨";
 if(needsChief(t)&&!team.id[0])return L"승상 공석  ·  효과 없음";
 const auto amount=std::to_wstring(team.level());
 if(b.realm()==0&&t==civil){
    return marchText(b);
 }
 if(t==1)return (b.preview||InterlockedCompareExchange(&orderOnline,0,0))?L"매 턴 명령서 +"+std::to_wstring(team.count*10/11):S(L"명령서 미연결");
 return S();
}
}

namespace headquarters {
constexpr int easeLoss(int delta,int level){return delta<0?delta+(-delta*level/10):delta;}
static_assert(easeLoss(-1,5)==-1&&easeLoss(-10,5)==-5&&easeLoss(4,5)==4&&easeLoss(-9,0)==-9);
inline int forecastDelta(const Book& before,int delta){
 return before.isWei()?easeLoss(delta,collect(before,civil).level()):delta;
}
}
