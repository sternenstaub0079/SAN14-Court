#pragma once
namespace precedence {
struct ShuBands{int grade[N+1]{}; constexpr ShuBands(){for(int i=0;i<=N;i++)grade[i]=shuBands[i];}};
constexpr ShuBands shuRanks{};
constexpr int weiBand(int k){return band(1,k);}
inline int level(const Book& b,int id){
 if(!listed(b.realm(),id))return 0;
 if(b.suspended(id))return 1;
 if(b.isHan())return 12-han::posts[id].grade;
 if(b.isWu())return 12-wu::posts[id].grade;
 if(!b.isWei())return 12-shuRanks.grade[id];
 return 12-weiBand(id);
}
inline int highest(const Book& b,const Man& m){
 return std::max(level(b,m.old),level(b,m.extra));
}
}

