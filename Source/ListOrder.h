#pragma once
// Included inside shu. Only the numeric cell of the information list uses
// these keys. Do not reuse them as office IDs, grades, or command limits.
namespace listOrder {
constexpr unsigned nameStride=6001, seatsPerBand=320;
constexpr WORD vacant=11*16*seatsPerBand;
static_assert(unsigned(vacant)*nameStride+6000<0x7fffffff);
constexpr const wchar_t* stem(int w,int k){
 return w==3?han::posts[k].title:w==2?wu::posts[k].title:w?wei::posts[k].title:seats[k];
}
constexpr bool same(const wchar_t* a,const wchar_t* b){
 while(*a&&*a==*b){++a;++b;}
 return *a==*b;
}
// A shared first grade also keeps the same titles together in mixed lists.
constexpr const wchar_t* first[]={L"승상",L"태부",L"대사마",L"좌대사마",L"우대사마",
 L"태위",L"사도",L"사공",L"상대장군",L"대장군",L"표기장군",L"거기장군",L"위장군"};
struct Table {WORD key[N+1]{};bool valid=true;};
constexpr Table make(int w,const Group (&views)[5]){
 Table t{};int n=0;
 for(int i=0;i<5;++i){
    int prev=0,positions[11][2]{};
    for(int k:views[i].seats){
       if(!k)break;
       const int grade=commandLimit::gradeFor(w,k),cap=commandLimit::defaultCap(w,k);
       if(!grade||grade>10||cap%1000||t.key[k]){t.valid=false;return t;}
       const unsigned gap=grade==1?0:(20000-cap)/1000;
       unsigned slot=0;
       if(grade==1){
          while(slot<std::size(first)&&!same(first[slot],stem(w,k)))++slot;
          if(slot==std::size(first))t.valid=false;
       }else{
          // Ignore other grades when counting seats. Two identical titles in
          // one department (e.g. 종사중랑) share a position before name order.
          auto& pos=positions[grade][martial(w,k)?1:0];
          if(!prev||!same(stem(w,prev),stem(w,k))||commandLimit::gradeFor(w,prev)!=grade||
             commandLimit::defaultCap(w,prev)!=cap)++pos;
          slot=64*i+pos-1;
       }
       t.key[k]=WORD((grade*16+gap)*seatsPerBand+slot);
       prev=k;++n;
    }
 }
 t.valid=t.valid&&n==100;return t;
}
constexpr Table tables[]={make(0,shuViews),make(1,weiViews),make(2,wuViews),make(3,hanViews)};
static_assert(tables[0].valid&&tables[1].valid&&tables[2].valid&&tables[3].valid);
inline WORD post(int w,int k){
 if(k<=0||k>N||!tables[w].key[k])return vacant;
 const int g=commandLimit::gradeFor(w,k);
 if(g==1)return tables[w].key[k];
 // Two adjustable caps per grade. Preserve seat order on ties.
 const int type=martial(w,k)?1:0;
 const int gap=commandLimit::caps.value[type][g]<commandLimit::caps.value[1-type][g]?1:0;
 return WORD((g*16+gap)*seatsPerBand+tables[w].key[k]%seatsPerBand);
}
inline WORD pairKey(int w,int a,int b){
 return std::min(post(w,a),post(w,b));
}
static WORD player[6001]{},names[6001]{};
static void refreshNames(const Book& user);
static void refreshPositions(const Book& user);
static WORD ordinal[6001]{}; static bool hasRows=false;
}