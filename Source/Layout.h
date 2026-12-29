#pragma once
enum class Form { List, Tree, Index, Shared };
struct Group {int tab;const wchar_t* label; Form form;int seats[maxCards];};
static constexpr const wchar_t* tabs[]={L"승상부",L"상공·구경",L"상서대",L"구경",L"군부",L"개부"};
namespace wei{
constexpr int order[]={0,1,2,4,5};
constexpr const wchar_t* tabs[]={L"중서성",L"삼공·구경",L"상서대",L"구경",L"군부",L"개부"};
}
constexpr Group shuViews[]={
 {0,tabs[0],Form::Tree,{14,15,16,19,26,27,17,22,23,18,20,21,91,28,38}},
 {1,tabs[1],Form::List,{78,116,39,40,41,42,43,44,45,46,47,113,97}},
 {2,tabs[2],Form::Tree,{29,30,34,84,33,35,82,83,31,32,4,98,9}},
 {4,tabs[4],Form::List,{52,53,54,55,56,58,59,57,120,121,125,122,126,117,118,119,124,24,127,128,123,62,130,131,129,136,133,132,140,66,65,64,106,107,108,109,110,157,155,156,153,61,115,25,63,141,67,68}},
 {5,tabs[5],Form::Tree,{160,159,152,150,158,154,145,146,147,148,149}},
};
constexpr Group weiViews[]={
 {1,wei::tabs[1],Form::List,{11,116,1,2,3,39,40,41,42,43,44,45,46,47,103,96}},
 {0,wei::tabs[0],Form::Tree,{20,21,22,7,8,12,14,15,19,88,23}},
 {2,wei::tabs[2],Form::Tree,{29,30,31,34,36,35,37,38,32,33,9,85,10}},
 {4,wei::tabs[4],Form::List,{52,53,54,55,56,57,58,59,122,123,124,125,60,62,63,61,137,25,128,130,138,139,136,133,140,135,120,121,100,131,69,70,108,102,105,106,107,109,110,112,113,114,97,98,99,95,87,90}},
 {5,wei::tabs[5],Form::Tree,{161,141,160,151,150,144,145,156,157,158,154,159}},
};
struct Catalogue{
 bool listed[N+1]{};
 int tab[N+1]{};
 int size=0;
 template<size_t J> constexpr Catalogue(const Group(&groups)[J]){
   for(const auto& group:groups)for(int k:group.seats)if(k&&!listed[k]){listed[k]=true;tab[k]=group.tab;++size;}
 }
};
constexpr Catalogue shuList(shuViews),weiList(weiViews);
static_assert(!shuList.listed[37]&&!shuList.listed[69]&&!shuList.listed[70]);
static_assert(shuList.listed[24]&&shuList.listed[25]&&shuList.listed[157]&&shuList.listed[116]);
static_assert(shuList.size==100&&weiList.size==100);
#include "Wu.h"
#include "Han.h"
constexpr bool listed(int w,int k){return k>0&&k<=N&&(w==3?hanList:w==2?wuList:w?weiList:shuList).listed[k];}
constexpr bool inactiveShu(int k){return !listed(false,k);}

constexpr bool heldShu(int k,int tier){return listed(0,k)&&gates[k]>tier;}
constexpr bool fieldStaff(int k){
 return (k>=145&&k<=149)||k==152||k==154||(k>=158&&k<=161);
}
constexpr bool addedShu(int k){return k==156||fieldStaff(k);}
constexpr bool previousShu(int k){
 if(k==11||k==48||k==49||(k>=73&&k<=77)||k==85||k==92||k==94||k==95)return true;
 return listed(false,k)&&!addedShu(k);
}


constexpr bool previousWei(int k){switch(k){
 case 1:case 2:case 3:case 4:case 5:case 6:case 9:case 10:case 11:case 19:case 20:case 21:case 22:case 23:case 24:case 25:case 28:case 29:case 30:case 31:case 32:case 33:case 34:case 35:case 36:case 37:case 38:case 39:case 40:case 41:case 42:case 43:case 44:case 45:case 46:case 47:case 48:case 49:case 52:case 53:case 54:case 55:case 56:case 57:case 58:case 59:case 60:case 61:case 62:case 63:case 64:case 65:case 66:case 67:case 68:case 69:case 70:case 71:case 72:case 73:case 74:case 75:case 76:case 77:case 78:case 82:case 83:case 84:case 86:case 88:case 89:case 91:case 93:case 94:case 96:case 101:case 103:case 104:case 108:case 111:case 115:case 116:case 117:case 118:case 119:case 122:case 123:case 124:case 125:case 126:case 127:case 128:case 129:case 130:case 131:case 132:case 133:case 134:case 135:case 136:return true;
 default:return false;}}
constexpr bool weiGeneral[N+1]={0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,1,1,1,1,1,1,1,0,0,0,0,0,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,1,1,1,0,0,1,0,1,1,0,1,0,1,1,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0};
inline constexpr int shuBands[N+1]={0,0,0,0,4,0,0,0,0,4,0,0,0,0,1,5,5,7,7,5,8,8,7,7,5,10,6,6,8,3,5,7,7,6,6,6,0,0,8,2,2,2,2,2,2,2,2,2,0,0,0,0,1,1,1,1,2,2,2,2,0,10,6,10,8,8,8,10,10,0,0,0,0,0,0,0,0,0,1,0,0,0,6,6,6,0,0,0,0,0,0,8,0,0,0,0,0,3,4,0,0,0,0,0,0,0,9,9,9,9,9,0,0,3,0,10,1,4,4,4,3,3,3,6,5,3,4,5,5,7,6,6,7,7,0,0,7,0,0,0,8,10,0,0,0,9,9,9,9,9,7,0,7,10,8,9,9,9,8,6,6,0};
inline constexpr int weiBands[N+1]={0,1,1,1,0,0,0,5,7,4,7,1,7,0,9,9,0,0,0,4,2,2,5,8,0,5,0,0,0,3,5,5,7,7,5,6,6,6,6,2,2,2,2,2,2,2,2,2,0,0,0,0,1,1,1,1,2,2,2,2,4,4,4,4,0,0,0,0,0,8,8,0,0,0,0,0,0,0,0,0,0,0,0,0,0,6,0,10,6,0,10,0,0,0,0,10,3,10,10,10,8,0,9,3,0,9,9,9,9,9,9,0,9,10,10,0,1,0,0,0,7,7,3,3,3,3,0,0,5,0,5,8,0,6,0,7,6,5,6,6,7,6,0,0,8,8,0,0,0,0,7,7,0,0,9,0,9,9,9,9,6,5};

constexpr const Catalogue& rosterFor(int w){return w==3?hanList:w==2?wuList:w?weiList:shuList;}
constexpr int band(int w,int k){return !listed(w,k)?0:w==3?han::posts[k].grade:w==2?wu::posts[k].grade:w?weiBands[k]:shuBands[k];}
constexpr int courtTab(int w,int k){return listed(w,k)?rosterFor(w).tab[k]:-1;}
constexpr int headCount(int w){return w==2?20:16;}
constexpr const Group& troops(int w){return w==3?hanViews[3]:w==2?wuViews[3]:w?weiViews[3]:shuViews[3];}
constexpr int generalAt(int w,int i){return i>=0&&i<headCount(w)?troops(w).seats[i]:0;}
constexpr bool commander(int w,int k){
 if(courtTab(w,k)!=4)return false;
 for(int j=0;j<headCount(w);++j)if(generalAt(w,j)==k)return true;
 return false;
}
constexpr bool aide(int w,int k){return courtTab(w,k)==5;}
constexpr bool conflicts(int w,int chief,int army){
 return commander(w,chief)&&courtTab(w,army)==4&&band(w,army)<=band(w,chief);
}
