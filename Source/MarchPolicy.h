#pragma once
inline volatile LONG marchOnline=0;
struct CouncilEffect {
 int united=0,home=0;bool full=false;
 int battle()const{return full?(united+5)/10:0;}
 int relief()const{return battle();}
 int transport()const{return (home+2)/5;}

};
struct MarchPlan {
 int chief=0,who[28]{},points[28]{};
 template<class Present> CouncilEffect evaluate(Present present)const{
   if(!chief||!present(chief))return {};
   int all=0,own=0,n=0;
   for(int j=0;j<28;++j)if(who[j]&&(j==0||present(who[j]))){
     all+=points[j];if(j<15)own+=points[j];else ++n;
   }
   // Home: chief, three senior, three main and eight ordinary seats.
   constexpr int homeTotal=3510+3*819+3*325+8*90;
   return {(all+5850)/11700,(own+homeTotal/2)/homeTotal,n==13};
 }
 CouncilEffect view()const{return evaluate([](int){return true;});}
 int nominal()const{return view().battle();}
 int truck()const{return view().transport();}
 int efficiency()const{return view().united;}
};
inline MarchPlan makeMarch(const Book& b){
 MarchPlan p{};
 if(!b.ok||b.realm()!=0||b.locked())return p;
 int j=0;
 for(int t:{0,2}){
   const auto team=collect(b,t);
   int idx=0;
   for(int k:panel(t,0).seats)if(k){
      const auto* m=b.get(team.id[idx++]);
      if(m&&m->eligible&&m->holds(k)&&m->measured()){
         p.who[j]=m->id;
         p.points[j]=civilShu::contribution(k,civilShu::profile(k).fit(*m),m->extra!=0);
      }
      ++j;
   }
 }
 p.chief=p.who[0];return p;
}
inline S marchText(const Book& b){
 auto a=makeMarch(b).view();
 const bool move=b.preview||InterlockedCompareExchange(&marchOnline,0,0);

 S text=L"목우유마  ";
 text+=move?L"수송 기동 +"+commandStaff::percent(a.transport()):S(L"기동 미연결");

 if(!a.full)return text+L"   |   전투·내정 중단 (상서대 전원 필요)";
 if(move)text+=L"   |   전투 기동 +"+commandStaff::percent(a.battle());
 if(b.preview||InterlockedCompareExchange(&absenceOnline,0,0))text+=L"   부재 감점 완화 "+commandStaff::percent(a.relief());
 return text;
}
