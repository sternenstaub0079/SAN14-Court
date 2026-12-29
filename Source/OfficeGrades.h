#pragma once
namespace loyalty {
struct Post{int id,rank;};
// The lowest grade and vacant service are equal for loyalty. Both offices
// use mod grades, including Shu. Only active appointments count.
inline int effective(const Book& b,const Man& m){
 const int a=band(b.realm(),m.old),z=band(b.realm(),m.extra);
 return std::min(a&&!b.suspended(m.old)?a:10,z&&!b.suspended(m.extra)?z:10);
}
// The game supplies one promotion/demotion step, not the officer's grade.
constexpr Post stepHigh{63,8},stepLow{65,9};
constexpr int adjusted(int raw,int delta,bool fixed){
 if(!delta)return raw;
 if(fixed)return 255;
 return delta>0?raw+std::min(delta,std::max(0,100-raw)):std::max(0,raw+delta);
}
}
