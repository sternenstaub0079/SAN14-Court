#pragma once
// Force titles only. Some strategy views call the force getter directly; the
// scenario picker instead passes a rank-name pointer to the layout. Neither the
// office-name getter nor the shared title table is modified.
namespace rankLabel {
using shu::P;
using Get=const wchar_t*(__fastcall*)(P);
using Put=personTitle::PutText;
constexpr unsigned getter=0x3636b0,forceColumn=0x1a3a8b8;
static Get stock{},oldColumn{};
static Put putText{};
static int ticket{};
static volatile LONG hooked{},columnReady{},seen{};
constexpr bool marquis(int raw){return raw>=4&&raw<=8;}
static const wchar_t* title(int raw,const wchar_t* fallback){
 if(!marquis(raw))return fallback;
 const LONG bit=1L<<raw;
 if(!(seen&bit)&&!(InterlockedOr(&seen,bit)&bit)){
   char line[68]{};std::snprintf(line,sizeof line,"marquis-title raw=%d",raw);note(line);
 }
 return titles::title[1];
}
static const wchar_t* forForce(P force,Get previous){
 if(!force)return L"";
 const auto* base=previous?previous(force):L"";
 if(!readInt(&ready)||!readInt(&hooked))return base;
 const int raw=force[0x47];
 if(raw<1||raw>9)return base;
 // If a Wei/Shu player already holds a higher title, a low native entry must
 // not overwrite the title earned by city ownership or manual accession.
 const int effective=rankAccess::mapped(force,-1);
 if(effective!=raw&&effective>=1&&effective<=3)return titles::title[5-effective];
 return title(effective,base);
}
static const wchar_t* __fastcall display(P force){return forForce(force,stock);}
static const wchar_t* __fastcall column(P force){
 if(!readInt(&columnReady))return oldColumn&&force?oldColumn(force):L"";
 return forForce(force,oldColumn);
}
static const wchar_t* fromTable(const wchar_t* text){
 if(!text||!readInt(&hooked)||!readInt(&ready))return text;
 __try{
    P world=shu::field<P>(shu::image,0x2780f60);
    if(world)for(int raw=4;raw<=8;raw++){
       P row=rankAccess::record(world,raw);
       if(row&&reinterpret_cast<const wchar_t*>(row+0x10)==text)return title(raw,text);
    }
 }__except(EXCEPTION_EXECUTE_HANDLER){courtDiag::caught("caught-RankLabel",GetExceptionCode());}
 return text;
}
template<int Control>static void __fastcall scene(P layout,int id,const wchar_t* text,int mode){
 putText(layout,id,id==Control?fromTable(text):text,mode);
}
struct Point{unsigned at,fn;};
constexpr Point points[]={
 {0x5d3ede,getter},{0x655f68,getter},{0x89f33f,getter},{0x90819d,getter},{0x92a39d,getter},
 {0x522564,0x9332b0},{0x61df55,0x9332b0}
};
constexpr BYTE start[]={0x40,0x53,0x48,0x83,0xec,0x20,0x0f,0xb6,0x41,0x47,0x83,0xf8};
constexpr BYTE control44[]={0xba,0x44,0,0,0,0x44,0x8d,0x4a,0xbd};
constexpr BYTE control20[]={0xba,0x20,0,0,0,0x49,0x8b,0xcc,0x44,0x8d,0x4a,0xe1};
static bool install(){
 using courtCommand::match;
 if(!secretariat::supported()||readInt(&hooked)||!match(getter,start)||
    !match(0x522549,control44)||!match(0x61df49,control20))return false;
 const auto* core=shu::api;
 constexpr int count=sizeof points/sizeof points[0];
 S14_Hook changes[count]{};P relays[count]{};
 for(int j=0;j<count;++j){
    auto& h=changes[j];const auto& site=points[j];
    h.target=shu::image+site.at;h.length=5;
    const int32_t d=int32_t(site.fn)-int32_t(site.at+5);h.expected[0]=0xe8;memcpy(h.expected+1,&d,4);
    if(!core->Readable(h.target,5)||memcmp(h.target,h.expected,5))return false;
 }
 stock=shu::fn<Get>(getter);putText=shu::fn<Put>(personTitle::textFn);
 bool ok=true;
 for(int j=0;j<count;++j){
    auto& h=changes[j];
    const void* dest=j==5?(const void*)&scene<0x44>:j==6?(const void*)&scene<0x20>:(const void*)&display;
    relays[j]=core->MakeRelay(h.target,dest);
    if(!relays[j]){ok=false;break;}
    auto diff=intptr_t(relays[j])-intptr_t(h.target+5);
    if(diff<INT32_MIN||diff>INT32_MAX){ok=false;break;}
    const auto d=int32_t(diff);h.replacement[0]=0xe8;memcpy(h.replacement+1,&d,4);
 }
 if(!ok||!core->InstallHooks("SAN14CE.CourtView.RankLabel",changes,count)){
    for(auto r:relays)if(r)core->FreeRelay(r);
    return false;
 }
 for(auto& h:changes)if(memcmp(h.target,h.replacement,5))return false;
 InterlockedExchange(&hooked,1);return true;
}
static void attach(rankScenes::Register bind){
 using namespace shu;
 if(!bind||!readInt(&hooked)||!api->Readable(image+forceColumn-24,96)||
    field<int>(image,forceColumn-24)!=2||field<int>(image,forceColumn+0x30)!=0x21b||
    field<Get>(image,forceColumn)!=fn<Get>(getter)||field<P>(image,forceColumn+0x10)!=image+0x350420)return;
 ticket=bind("HanCourtRankLabel",forceColumn,getter,(void*)&column,(void**)&oldColumn,r43::refuseForeign);
}
static void activate(rankScenes::StatusFn status){
 const bool ok=ticket>0&&status&&status(ticket)==1&&oldColumn==shu::fn<Get>(getter);
 InterlockedExchange(&columnReady,ok);note(ok?"marquis-column-ready":"marquis-column-original");
}
}

