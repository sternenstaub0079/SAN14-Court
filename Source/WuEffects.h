#pragma once
// CE KO, values only. No writes to health, formations, saved officers or units.
namespace wuEffects {
using shu::P;
using Recovery=int(__fastcall*)(P);

static Recovery recoveryBase{};
static volatile LONG loggedHealth[2]{};
// Mirror the terrain branch of the game's current formation selector (0x22cad0).
// The second formation slot alone does not prove that the unit is on water.
static int surface(P world,P u){
 using namespace shu;
 const int cell=field<WORD>(u,0x2a);
 if(cell>0xbd0f)return -1;
 P tile=field<P>(world,0xe270+8*cell);
 if(!tile)return -1;
 const int kind=field<BYTE>(tile,0x10);
 if(kind>0x1e)return -1;
 P terrain=field<P>(world,0x73860+8*kind);
 if(!valid(terrain))return -1;
 return (field<BYTE>(terrain,0x2c)&2)?1:0;
}
static bool water(P world,P u){return surface(world,u)==1;}
inline int navalEffect(const shu::courts::View& v,int bp){
 const auto& c=v.c;
 auto e=headquarters::councilLive(*v.b,[&](int id){return id>0&&id<c.count&&bureau::current(c.people[id],c,id);});
 return e.bonus(bp);
}
using Attack=float(__fastcall*)(float,P,P,P,int,int);
static Attack attackBase{};
template<int path> static float __fastcall attack(float power,P u,P structure,P form,int flags,int preview){
 return fieldCommand::apply(u,attackBase(power,u,structure,form,flags,preview),false);
}
static int heal(P person,int& id){
 using namespace shu;
 __try{
    courts::View v{};
    if(!person||!field<BYTE>(person,0x161))return 0;
    id=field<WORD>(person,0x10);
    if(!courts::member(v,id,person,true)||!v.b->isWu()||v.b->tier<3)return 0;
    const auto& c=v.c;auto teamTable=c.people;int teamLimit=c.count;auto teams=v.teams;
    const auto& published=*v.b;
    // current() deliberately excludes rulers from appointment eligibility.
    if(id==c.ruler){if(!valid(person)||field<BYTE>(person,0xe6)!=1)return 0;}
    else if(!bureau::current(person,c,id))return 0;
    return (navalEffect(v,1000)+50)/100;
 }__except(EXCEPTION_EXECUTE_HANDLER){courtDiag::caught("caught-WuEffects",GetExceptionCode());return 0;}
}
constexpr int adjusted(int base,int pct){
 return base<=0||base>=100||pct<=0?base:std::min(100,(base*(100+pct)+50)/100);
}
template<int path> static int __fastcall recovery(P person){
 const int base=recoveryBase(person);
 if(base<=0||base>=100||!readInt(&headquarters::recoveryOnline)||!readInt(&ready)||
    (!readInt(&shu::wuRecoveryActive)&&!readInt(&shu::courts::aiRecovery)))return base;
 int id=0;
 AcquireSRWLockShared(&shu::lock);
 const int pct=heal(person,id);
 ReleaseSRWLockShared(&shu::lock);
 if(!pct)return base;
 const int result=adjusted(base,pct);
 auto& seen=loggedHealth[path];const LONG bit=1L<<pct;
 if(!(seen&bit)&&!(InterlockedOr(&seen,bit)&bit)){
    char msg[144]{};std::snprintf(msg,sizeof msg,"wu-recovery path=%d person=%d pct=%d base=%d result=%d",path,id,pct,base,result);
    note(msg);
 }
 return result;
}
struct Marker{int site,len; BYTE bytes[16];};
struct Entry{int at,path;};
constexpr int recoveryTarget=0x26b5d0;
constexpr int attackTarget=0x2b4460;
constexpr Entry attacks[]={
 {0x46474,2},{0x48529,2},{0x49ffa,2},{0x4d3a4,2},{0x87de7,1},{0xc02eb,2},{0xcea1a,2},{0xceb65,2},
 {0x16bc2b,0},{0x342f31,1},{0x343042,1},{0x7fc999,2},{0x7fca14,2},{0x91635b,2},{0x9163bf,2},
 {0x925e7d,1},{0x925ea6,1},{0x929b07,2},{0x929b6b,2}
};
constexpr Entry recoveries[]={{0x27af82,0},{0x27ea0f,1}};

constexpr Marker terrainMarkers[]={
 {0x22cb26,16,{0xf6,0x47,0x2c,0x2,0x74,0x6,0xf,0xb6,0x43,0x1c,0xeb,0x4,0xf,0xb6,0x43,0x1b}},
 {0x22cada,7,{0xf,0xb7,0x41,0x2a,0x48,0x8b,0xd9}},
 {0x22cb00,7,{0xf,0xb6,0x41,0x10,0x83,0xf8,0x1e}},
 {0x22caef,8,{0x48,0x8b,0x8c,0xc2,0x70,0xe2,0x0,0x0}},
 {0x22cb09,8,{0x48,0x8b,0xbc,0xc2,0x60,0x38,0x7,0x0}},
};
constexpr Marker attackMarkers[]={
 {0x2b4460,13,{0x40,0x53,0x56,0x57,0x41,0x56,0x48,0x81,0xec,0x88,0x2,0x0,0x0}},
 {0x2b4488,16,{0x48,0x8b,0xca,0x49,0x8b,0xf9,0x49,0x8b,0xf0,0x48,0x8b,0xda,0x44,0xf,0x28,0xc8}},
 {0x16bc30,7,{0x83,0x7b,0x4,0x1b,0xf,0x28,0xc8}},
 {0x16bccf,6,{0xf3,0xf,0x11,0x4c,0x81,0x4}},
};
constexpr Marker recoveryMarkers[]={
 {0x26b651,9,{0x40,0x38,0xab,0x61,0x1,0x0,0x0,0xf,0x84}},
 {0x26b8d3,15,{0x43,0x8d,0x4,0x38,0x41,0x3,0xc6,0x78,0x9,0x8b,0xe8,0x83,0xf8,0x64,0x41}},
 {0x27afb8,10,{0xf,0xb6,0x86,0x61,0x1,0x0,0x0,0x83,0xe8,0x1}},
 {0x27ea43,12,{0x41,0xf,0xb6,0x87,0x61,0x1,0x0,0x0,0x83,0xe8,0x1,0xb9}},
 {0x3fdae0,8,{0x33,0xc0,0x3b,0xca,0xf,0x9c,0xc0,0xc3}},
};
template<size_t N> static bool markersOK(const Marker(&markers)[N]){
 auto core=shu::api;
 if(!core||!core->Readable||!shu::image)return false;
 for(const auto& m:markers){
    P p=shu::image+m.site;
    if(!core->Readable(p,m.len)||memcmp(p,m.bytes,m.len))return false;
 }
 return true;
}
static bool terrainProfile(){return markersOK(terrainMarkers);}
// R43 accepts a maximum of 16 sites per request. Check every call before
// registering anything. A partially registered set only forwards stock values.
template<size_t N,typename Fn> static bool install(const Entry(&entries)[N],int dest,const Fn* callbacks,
                                                   const char* first,const char* second=nullptr){
 auto core=shu::api;
 if(!core||!core->InstallHooks||!core->MakeRelay||!core->FreeRelay||!core->Readable||!shu::image)return false;
 S14_Hook hooks[N]{};
 for(int i=0;i<int(N);i++){
    auto& h=hooks[i];h.target=shu::image+entries[i].at;h.length=5;h.expected[0]=0xe8;
    int32_t rel=dest-entries[i].at-5;memcpy(h.expected+1,&rel,4);
    if(!core->Readable(h.target,5)||memcmp(h.target,h.expected,5))return false;
 }
 P relays[N]{};int committed=0;
 for(int i=0;i<int(N);i++){
    auto& h=hooks[i];auto p=relays[i]=core->MakeRelay(h.target,(const void*)callbacks[entries[i].path]);
    auto diff=intptr_t(p)-intptr_t(h.target+5);
    if(!p||diff<INT32_MIN||diff>INT32_MAX)goto failed;
    int32_t rel=int32_t(diff);h.replacement[0]=0xe8;memcpy(h.replacement+1,&rel,4);
 }
 static_assert(N>0&&N<=32);
 while(committed<int(N)){
    const int count=std::min(10,int(N)-committed);
    const char* name=committed?second:first;
    if(!name||!core->InstallHooks(name,hooks+committed,count))goto failed;
    committed+=count;
 }
 return true;
failed:
 for(int i=committed;i<int(N);i++)if(relays[i])core->FreeRelay(relays[i]);
 return false;
}
static bool attachAttack(){
 if(readInt(&headquarters::attackOnline)||!terrainProfile()||!markersOK(attackMarkers))return false;
 attackBase=shu::fn<Attack>(attackTarget);
 const Attack callbacks[]={attack<0>,attack<1>,attack<2>};
 if(!install(attacks,attackTarget,callbacks,"SAN14CE.CourtView.ShuAttackA","SAN14CE.CourtView.ShuAttackB"))return false;
 InterlockedExchange(&headquarters::attackOnline,1);return true;
}
static bool attachRecovery(){
 if(readInt(&headquarters::recoveryOnline)||!markersOK(recoveryMarkers))return false;
 recoveryBase=shu::fn<Recovery>(recoveryTarget);
 const Recovery callbacks[]={recovery<0>,recovery<1>};
 if(!install(recoveries,recoveryTarget,callbacks,"SAN14CE.CourtView.WuRecovery"))return false;
 InterlockedExchange(&headquarters::recoveryOnline,1);return true;
}
}

