#pragma once
// Information > Other > Titles. Retain native dialog, list navigation, help, sort and
// all four stock permission columns. Only this dialog receives our persistent descriptors.
namespace rankList {
using shu::P;
using Display=uintptr_t(__fastcall*)(P,P*);
using Render=const wchar_t*(__fastcall*)(P);
constexpr unsigned vt=0x14b0e80,slot=vt+0x250,renderer=0x8da060,filterSite=0x8eb17b;
constexpr unsigned table=0x1a3f1d0,groups=0x1a3f7d0;
struct Column{
 int number,reserved;uint64_t padding;
 int width;unsigned type;Render text;uint64_t style;
 P compare;uint64_t copy[3];int heading;unsigned zero;uint64_t tail[2];
};
struct Tab{const int* columns;P padding;int name,zero;};
static_assert(sizeof(Column)==0x60&&offsetof(Column,text)==0x18&&offsetof(Column,heading)==0x48&&sizeof(Tab)==24);
static Display original{};
static int ticket{};
static volatile LONG routed{},online{};
static S rule[5],positions[4][5];
static Column fields[4][17]{};
static Tab pages[4]{};
static constexpr int basics[]={0,15,1,2,3,4,5,6,-1};
static constexpr int options[]={0,15,8,13,14,9,10,11,12,-1};
static constexpr int rules[]={0,7,-1};
static int identify(P row){
 __try{
    if(row&&shu::image){
       auto w=shu::field<P>(shu::image,0x2780f60);
       if(w)for(int t=0;t<=4;++t)if(rankAccess::record(w,rankAccess::byTier[t])==row)return t;
    }
 }__except(EXCEPTION_EXECUTE_HANDLER){courtDiag::caught("caught-RankList",GetExceptionCode());}
 return -1;
}
static const wchar_t* __fastcall name(P row){
 const int t=identify(row);return t<0?L"":titles::title[t];
}
static const wchar_t* __fastcall condition(P row){
 const int t=identify(row);return t<0?L"":rule[t].c_str();
}
template<int W>static const wchar_t* __fastcall capacity(P row){
 const int t=identify(row);return t<0?L"":positions[W][t].c_str();
}
static bool prepare(){
 using namespace shu;
 if(!api||!api->Readable||!image||!api->Readable(image+table,16*sizeof(Column))||
    !api->Readable(image+groups,4*sizeof(Tab))||!api->Readable(image+slot,8)||
    field<Display>(image,slot)!=fn<Display>(renderer))return false;
 const Column* stock=reinterpret_cast<const Column*>(image+table);
 const Tab* tabs=reinterpret_cast<const Tab*>(image+groups);
 if(tabs[0].name!=0x2dc||tabs[1].name!=0x3ca||tabs[2].name!=0x3c9||tabs[3].name!=-1||
    stock[0].text!=fn<Render>(0x363720)||stock[7].text!=fn<Render>(0x364190)||
    stock[7].heading!=0x3c9||stock[7].compare||stock[15].width!=-1||stock[15].heading!=-1)return false;
 for(int i=0;i<15;++i)if(stock[i].number!=i||stock[i].width<1)return false;
 memcpy(pages,tabs,sizeof pages);
 pages[0].columns=basics;pages[1].columns=options;pages[2].columns=rules;
 auto threshold=[](int t){return std::to_wstring(titles::threshold[t])+L"곳";};
 rule[0]=L"시작 작위가 없고 도시 "+threshold(1)+L" 미만  ·  군부 8직 임명 가능";
 rule[1]=L"도시 "+threshold(1)+L" 이상  ·  주자사~대사마는 후로 시작  ·  포위점령·공격요청·항복권고 가능 (출정 제외)";
 rule[2]=L"도시 "+threshold(2)+L" 이상  ·  출정 개방  ·  군부의 고위 장군을 개부하면 속관 임명 가능";
 rule[3]=L"도시 "+threshold(3)+L" 이상  ·  관직 화면에서 왕이나 군주 이름에 마우스를 올리면 칭제 가능";
 rule[4]=L"왕이 금 "+digits(crownPrice)+L"을 내고 칭제  ·  도시별 금 1만 보존  ·  군주 도시부터 금이 많은 순으로 차감";
 for(int w=0;w<4;w++){
    
    Book board{};board.ruler=w==3?553:w==2?599:w?521:952;
    auto* f=fields[w];memcpy(f,stock,16*sizeof(Column));
    f[0].text=name;f[7].text=condition;
    f[0].width=140;f[7].width=1140;f[8].width=132;f[13].width=166;
    f[16]=stock[15];f[16].number=16;
    f[15]=stock[7];f[15].number=15;f[15].width=236;f[15].heading=0x21c;
    f[15].text=w==3?capacity<3>:w==2?capacity<2>:w?capacity<1>:capacity<0>;
    for(int t=0;t<=4;++t){
      board.floor=t;board.cities=1;board.crown=t==4;board.unlock();
      const int aides=t>=2?headquarters::capacity(5,board.realm())-1:0;
      positions[w][t]=std::to_wstring(board.capacity()+aides)+L"직";
      if(aides)positions[w][t]+=L" (개부 "+std::to_wstring(aides)+L"직 포함)";
    }
    for(const Tab& tab:pages)if(tab.columns){
      int width=0;for(auto p=tab.columns;*p!=-1;++p)width+=f[*p].width;
      if(width>1300)return false;
    }
 }
 return true;
}
static int group(){
 if(!readInt(&ready)||!readInt(&online)||!readInt(&rankAccess::connected))return -1;
 __try{
   shu::Context c{};
   if(!shu::session(c,false))return -1;
   if(!supported(c.ruler))return -1;
   if(nation(c.ruler)==3)return c.force[0x47]>=1&&c.force[0x47]<=9?2:-1;
   return wu::applies(c.ruler)?3:isShu(c.ruler)?0:1;
 }__except(EXCEPTION_EXECUTE_HANDLER){courtDiag::caught("caught-RankList",GetExceptionCode());return -1;}
}
static int __fastcall include(P row){
 if(!shu::valid(row))return 0;
 if(group()<0)return 1;
 return identify(row)>=0;
}
static uintptr_t __fastcall display(P dialog,P* args){
 const int w=group();
 if(!original)return 0;
 if(w<0||!dialog||!args||args[1]!=shu::image+groups||args[2]!=shu::image+table)return original(dialog,args);
 auto oldTabs=args[1],oldFields=args[2];
 __try{
    args[1]=reinterpret_cast<P>(pages);
    args[2]=reinterpret_cast<P>(fields[w]);
    note(w==3?"rank-list-five-wu":w==2?"rank-list-five-common":w?"rank-list-five-wei":"rank-list-five-shu");
    return original(dialog,args);
 }__finally{args[1]=oldTabs;args[2]=oldFields;}
}
constexpr BYTE rowBefore[]={0x48,0x8b,0x3b,0x48,0x8b,0xcf};
constexpr BYTE rowCall[]={0xe8,0,0x66,0xa4,0xff};
constexpr BYTE rowAfter[]={0x85,0xc0,0x74,0x2b,0x85,0xf6};
constexpr BYTE dialogCall[]={0x48,0x8b,6,0x48,0x8d,0x55,0xe0,0x48,0x8b,0xce,0xff,0x90,0x50,2,0,0};
static bool route(){
 using courtCommand::match;
 if(!secretariat::supported()||readInt(&routed)||!readInt(&rankAccess::connected)||
    !match(filterSite-6,rowBefore)||!match(filterSite,rowCall)||!match(filterSite+5,rowAfter)||!match(0x8b89df,dialogCall))return false;
 auto core=shu::api;
 S14_Hook h{};h.target=shu::image+filterSite;h.length=5;memcpy(h.expected,rowCall,5);
 auto r=core->MakeRelay(h.target,(const void*)&include);if(!r)return false;
 auto d=intptr_t(r)-intptr_t(h.target+5);
 if(d<INT32_MIN||d>INT32_MAX){core->FreeRelay(r);return false;}
 int32_t rel=int32_t(d);h.replacement[0]=0xe8;memcpy(h.replacement+1,&rel,4);
 if(!core->InstallHooks("SAN14CE.CourtView.RankList",&h,1)){core->FreeRelay(r);return false;}
 if(memcmp(h.target,h.replacement,5))return false;
 InterlockedExchange(&routed,1);return true;
}
static void attach(rankScenes::Register bind){
 if(bind&&readInt(&routed)&&prepare())ticket=bind("HanCourtRankList",slot,renderer,(void*)&display,(void**)&original,r43::refuseForeign);
}
static void activate(rankScenes::StatusFn status){
 bool ok=status&&ticket>0&&status(ticket)==1&&original==shu::fn<Display>(renderer);
 InterlockedExchange(&online,ok?1:0);note(ok?"rank-list-ready":"rank-list-original");
}
}
