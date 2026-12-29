#pragma once
// Supported Korean CE / ModCore ABI v1. Keep the existing R43 stat entry,
// the game's own ability cap, and the origin city's morale. BureauCap manages the unit cap.
namespace bureau {
using shu::P;
using OfficeValue=int(__fastcall*)(P,int);
using SetMorale=void(__fastcall*)(P,int);
static courtCommand::GetPost postOf{};
static OfficeValue officeValue{};
static SetMorale setMorale{};
static volatile LONG recorded[4]{};
static bool current(P p,const shu::Context& c,int id){
 using namespace shu;
 if(!p||id<=0||id>=(c.count?c.count:teamLimit)||id==c.ruler||field<WORD>(p,0x10)!=id)return false;
 const int state=field<BYTE>(p,0xe6),army=field<BYTE>(p,0xe0);
 if(state<2||state>4||army<1||army>=52)return false;
 P unit=field<P>(c.world,0xE0D0+8*army);
 return unit&&field<BYTE>(unit,0x10)==c.fid&&valid(unit)&&valid(p);
}
// Kind 0=leadership, 2=intelligence, 3=politics. Here 1 is only for morale,
// never requested by the native martial-ability path.
static int checked(P person,int id,int kind,bool departure,bool* managed=nullptr){
 using namespace shu;
 __try{
    courts::View v{};
    if(!courts::member(v,id,person))return 0;
    if(managed)*managed=true;
    return 0; // Personal office bonuses retired. Preserve the managed status.
 }__except(EXCEPTION_EXECUTE_HANDLER){courtDiag::caught("caught-BureauBridge",GetExceptionCode());return 0;}
}
static int hanEffect(const shu::courts::View& v,int tab,int scale){
 const auto& c=v.c;int sum=0,n=0;
 for(int who:v.teams[tab].id)if(who>0&&who<c.count&&current(c.people[who],c,who)){
    auto m=v.b->get(who);if(m){sum+=m->stats[2]+m->stats[3];++n;}
 }
 return headquarters::hanBonus(headquarters::grade(tab,n,false,3),sum,n,scale);
}
static int hanDeparture(int id){
 __try{shu::courts::View v{};
 return shu::courts::member(v,id,nullptr,true)&&v.b->isHan()?hanEffect(v,1,1):0;
 }__except(EXCEPTION_EXECUTE_HANDLER){return 0;}
}
static int level(P person,int id,int kind=1,bool departure=false){
 if(id<=0||id>6000||!(shu::courts::bits(id)&headquarters::mask(kind))||
    !readInt(&headquarters::online)||!readInt(&ready))return 0;
 AcquireSRWLockShared(&shu::lock);
 const int n=checked(person,id,kind,departure);
 ReleaseSRWLockShared(&shu::lock);
 return n;
}
static void trace(int id,int n,int kind,int before,int result){
 LONG bit=1L<<n;
 if((recorded[kind]&bit)||(InterlockedOr(&recorded[kind],bit)&bit))return;
 char s[156]{};static constexpr const char* keys[]={"lead","morale","intelligence","politics"};
 if(kind==1)std::snprintf(s,sizeof(s),"bureau-morale person=%d bonus=%d source=%d result=%d",id,n,before,result);
 else std::snprintf(s,sizeof(s),"bureau-%s person=%d bonus=%d",keys[kind],id,n);
 note(s);
}
// Only called for a valid non-ruler office and an enabled office-bonus mask.
// The original code continues through injury, item and final cap processing.
static int __fastcall stat(P person,int which){
 if(!person)return 0;
 const int id=shu::field<WORD>(person,0x10);
 if(id>0&&id<=6000&&readInt(&ready)&&readInt(&headquarters::online)){
    bool managed=false;
    AcquireSRWLockShared(&shu::lock);
    // STR is also selector 1. It must never inherit the sortie morale bonus.
    const int n=checked(person,id,which==1?-1:which,false,&managed);
    ReleaseSRWLockShared(&shu::lock);
    if(managed){
       if(n)trace(id,n,which,0,0);
       return n;
    }
 }
 P post=postOf(person);return post?officeValue(post,which):0;
}
// The original sortie initializer calls this once after assigning the commander.
// Forward the input to the native clamping setter. Never edit base morale.
static void __fastcall depart(P unit,int source){
 const int id=shu::field<WORD>(unit,0x12);
 int n=0;
 if(shu::field<BYTE>(unit,0x10)==1&&readInt(&ready)&&readInt(&headquarters::online)){
   AcquireSRWLockShared(&shu::lock);n=hanDeparture(id);ReleaseSRWLockShared(&shu::lock);
 }
 setMorale(unit,source+n);
 if(n)trace(id,n,1,source,shu::field<BYTE>(unit,0x1a));
}
constexpr unsigned statSite=0x231987,outSite=0x2d4e95;
// Office contribution only: keep EDX = stat selector. Pass the officer in RCX
// so the handler can retrieve the same office and identify the bureau member.
constexpr BYTE statContext[]={0x85,0xc0,0x74,0x0d,0x8b,0xd6};
constexpr BYTE statCall[]={0x48,0x8b,0xcf,0xe8,0x91,0xdc,0xfb,0xff};
constexpr BYTE afterStat[]={0x44,0x8b,0xe8};
constexpr BYTE moraleSource[]={0x41,0x0f,0xb6,0x57,0x44,0x48,0x8b,0xce};
constexpr BYTE moraleCall[]={0xe8,0x26,0xe1,0xf6,0xff};
constexpr BYTE officeProfile[]={0x40,0x56,0x48,0x83,0xec,0x20,0x48,0x8b,0x41,0x48};
constexpr BYTE moraleClamp[]={0x3b,0xd8,0x0f,0x4f,0xd8,0x88,0x5f,0x1a};
constexpr BYTE commander[]={0x66,0x89,0x46,0x12};
static bool profile(){
 using courtCommand::match;
 return match(statSite-sizeof(statContext),statContext)&&match(statSite,statCall)&&
        match(statSite+sizeof(statCall),afterStat)&&match(0x93520,courtCommand::postProfile)&&
        match(0x1ef620,officeProfile)&&match(0x2d4e5a,commander)&&
        match(outSite-sizeof(moraleSource),moraleSource)&&match(outSite,moraleCall)&&match(0x24301a,moraleClamp);
}
static bool attach(){
 const auto* core=shu::api;
 if(!core||!core->Readable||!core->MakeRelay||!core->FreeRelay||!core->InstallHooks||!shu::image||
    readInt(&headquarters::online)||!profile())return false;
 postOf=shu::fn<courtCommand::GetPost>(0x93520);
 officeValue=shu::fn<OfficeValue>(0x1ef620);
 setMorale=shu::fn<SetMorale>(0x242fc0);
 S14_Hook items[2]{};P relays[2]{};
 bool valid=true;
 for(int j=0;j<2&&valid;j++){
    auto& h=items[j];
    h.target=shu::image+(j?outSite:statSite);
    h.length=j?sizeof(moraleCall):sizeof(statCall);
    memcpy(h.expected,j?moraleCall:statCall,h.length);
    memcpy(h.replacement,h.expected,h.length);
    if(!j)h.replacement[2]=0xcb;
    P at=h.target+h.length-5;
    relays[j]=core->MakeRelay(at,j?(const void*)&depart:(const void*)&stat);
    if(!relays[j]){valid=false;break;}
    const auto rel=intptr_t(relays[j])-intptr_t(at+5);
    if(rel<INT32_MIN||rel>INT32_MAX){valid=false;break;}
    const auto distance=int32_t(rel);
    memcpy(h.replacement+h.length-4,&distance,4);
 }
 if(!valid||!core->InstallHooks("SAN14CE.CourtView.Bureau",items,2)){
    for(auto r:relays)if(r)core->FreeRelay(r);
    return false;
 }
 for(const auto& h:items)if(memcmp(h.target,h.replacement,h.length))return false;
 InterlockedExchange(&headquarters::online,1);
 return true;
}
}
