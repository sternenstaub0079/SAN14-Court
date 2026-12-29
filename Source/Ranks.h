#pragma once
namespace titles {
static int threshold[4]={0,3,6,10};
static const wchar_t* title[5]={L"작위 없음",L"후",L"공",L"왕",L"황제"};
inline bool configure(int h,int d,int k){
 if(h<2||h>=d||d>=k||k>46)return false;
 threshold[1]=h;threshold[2]=d;threshold[3]=k;return true;
}
inline int base(int rank){return rank==1?4:rank==2?3:rank==3?2:rank>=4&&rank<=8?1:0;}
inline int level(int cities,bool crowned){
 if(crowned)return 4;
 for(int i=3;i>0;--i)if(cities>=threshold[i])return i;
 return 0;
}
inline int need(int id){return gates[id];}
inline int capacity(int tier){int count=0;for(int i=1;i<=N;++i)if(!inactiveShu(i)&&gates[i]<=tier)++count;return count;}
inline S next(int tier,int cities){
 if(tier==4)return L"황제  ·  전 관직 개방";
 if(tier==3)return L"다음  황제    |    칭제 필요";
 return S(L"다음  ")+title[tier+1]+L"    |    "+std::to_wstring(threshold[tier+1])+L"도시까지 "+std::to_wstring(threshold[tier+1]-cities)+L"곳";
}
}
