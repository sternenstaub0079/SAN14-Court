#pragma once
namespace civilShu {
struct Weights {int t,w,i,p,c; int fit(const Man& m) const {
 int z[]={t,w,i,p,c}; int sum=0;
 for(int j=0;j<5;j++)sum+=z[j]*std::clamp(m.stats[j],0,100);
 return sum;
}};
constexpr Weights profile(int k){
 switch(k){
 case 14:return {20,0,50,30,0};
 case 15: case 19: case 45: case 30: case 34: case 33: case 82: case 83: case 160:return {0,0,40,60,0};
 case 16: case 116: case 159:return {20,0,45,35,0};
 case 26: case 17: case 22: case 23: case 158:return {0,0,70,30,0};
 case 27: case 78: case 39: case 9: case 152: case 150:return {0,0,60,40,0};
 case 18: case 20: case 21: case 91: case 28: case 38: case 42: case 46: case 47: case 97: case 31: case 32: case 154: case 145: case 146: case 147: case 148:return {0,0,30,70,0};
 case 40: case 41: case 43: case 113: case 29: case 84: case 149:return {0,0,50,50,0};
 case 44: case 35: case 4: case 98:return {0,0,45,40,15};
 default:return {};
 }
}
// Shares 30/35/25/10 divided among 1, 5, 9, 13 seats. The denominator is 11700.
constexpr int category(int k){
 switch(k){
 case 14:return 0;
 case 15:case 16:case 19:case 29:case 30:return 1;
 case 26:case 27:case 17:case 34:case 84:case 33:case 35:case 82:case 83:return 2;
 default:return 3;
 }
}
constexpr int share(int k){constexpr int a[]={3510,819,325,90};return a[category(k)];}
constexpr int target(int k){return 9000-1000*category(k);}
constexpr int contribution(int k,int fit,bool dual=false){
 int fraction=std::clamp(fit,0,target(k))*10000/target(k);
 return (dual&&k!=16?fraction/2:fraction)*share(k);
}
inline S weights(int k){
 auto w=profile(k);S r;
 auto add=[&](const wchar_t* name,int n){if(n){if(!r.empty())r+=L"  ";r+=name;r+=std::to_wstring(n);}};
 add(L"통",w.t);add(L"지",w.i);add(L"정",w.p);add(L"매",w.c);return r;
}
}
