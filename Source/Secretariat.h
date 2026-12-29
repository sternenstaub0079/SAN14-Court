#pragma once
// Shu and Wei secretariats. Keep the original policy computation (experience, temporary plans)
// and provision calculation (including disconnected units, cache and terrain) intact.
namespace secretariat {
using shu::P;
using Calculate=int(__fastcall*)(P,int);
using Owner=P(__fastcall*)(P);
static Calculate capacity{},provisions{};
static Owner owner{};
static volatile LONG policySeen{},draftSeen{},foodSeen{};
static int checked(P force,bool* policyDraft){
 using namespace shu;
 __try{
    courts::View v{};
    if(!courts::owner(v,force,policyDraft)||!v.teams[2].count)return 0;
    const auto& c=v.c;
    int count=0;
    for(int who:v.teams[2].id)if(who>0&&who<c.count&&bureau::current(c.people[who],c,who))++count;
    return v.b->isHan()?bureau::hanEffect(v,2,1):headquarters::grade(2,count,false,v.teams[2].wei);
 }__except(EXCEPTION_EXECUTE_HANDLER){courtDiag::caught("caught-Secretariat",GetExceptionCode());return 0;}
}
static int level(P force,bool* policyDraft=nullptr){
 if(!force||!readInt(&ready))return 0;
 AcquireSRWLockShared(&shu::lock);
 const int n=checked(force,policyDraft);
 ReleaseSRWLockShared(&shu::lock);
 return n;
}
static void trace(bool meal,int n,int before,int after,bool draft=false){
 auto* seen=meal?&foodSeen:draft?&draftSeen:&policySeen;
 const LONG bit=1L<<n;
 if((*seen&bit)||(InterlockedOr(seen,bit)&bit))return;
 char s[128]{};
 std::snprintf(s,sizeof s,"secretariat-%s level=%d base=%d result=%d%s",meal?"food":"policy",n,before,after,draft?" draft=1":"");
 note(s);
}
static int __fastcall policy(P force,int plans){
 const int base=capacity(force,plans);
 if(!readInt(&headquarters::policyOnline)||base<0||base>INT_MAX-5)return base;
 bool draft=false;
 const int n=level(force,&draft);
 if(n)trace(false,n,base,base+n,draft);
 return base+n;
}
// Round the saving down per unit to keep it within the specified percentage.
constexpr int reduce(int base,int n){
 return base>0&&n>0&&n<=5?base-int(int64_t(base)*n/100):base;
}
static P unitOwner(P unit){
 __try{
    return unit&&shu::valid(unit)&&(unit[0x26]&2)&&shu::field<WORD>(unit,0x12)>0?owner(unit):nullptr;
 }__except(EXCEPTION_EXECUTE_HANDLER){courtDiag::caught("caught-Secretariat",GetExceptionCode());return nullptr;}
}
static int __fastcall food(P unit,int mode){
 const int base=provisions(unit,mode);
 if(base<=0||!readInt(&headquarters::foodOnline))return base;
 const int n=level(unitOwner(unit)),result=reduce(base,n);
 if(result!=base)trace(true,n,base,result);
 return result;
}
constexpr unsigned policySites[]={0x263a8b,0x6bea7e,0x6d67ac,0x756214,0x77d0f9,0x784e51,0x92a7d2};
// At this call site the result is used both for the shortage check and the final
// deduction. Apply once after the original cache read. No garrison or transport cargo writes.
constexpr unsigned foodSites[]={0x2df149};
constexpr unsigned policyGet=0x232500,foodGet=0x26ad80,ownerGet=0x22e2a0;
constexpr BYTE policyEntry[]={0x48,0x89,0x5c,0x24,8,0x57,0x48,0x83,0xec,0x20,0x85,0xd2};
constexpr BYTE policyTail[]={0xe8,0x94,0xb9,0x0f,0,0x48,0x8b,0x5c,0x24,0x30,3,0xc7,0x48,0x83,0xc4,0x20,0x5f,0xc3};
constexpr BYTE foodEntry[]={0x40,0x56,0x57,0x41,0x56,0x48,0x83,0xec,0x40,0x48,0xc7,0x44,0x24,0x28};
constexpr BYTE ownerEntry[]={0x40,0x53,0x48,0x83,0xec,0x20,0x48,0x8b,0x1d,0xb3,0x2c,0x55,2,0xe8,0xde,3,0,0};
constexpr BYTE unitArg[]={0x48,0x8b,0x33,0x8b,0xd7,0x48,0x8b,0xce};
constexpr BYTE foodResult[]={0x8b,0xe8,0x45,0x85,0xe4,0x0f,0x85};
template<size_t M>
static bool link(const char* label,const unsigned (&sites)[M],unsigned original,Calculate dest,volatile LONG* live){
 const auto* core=shu::api;
 S14_Hook hooks[M]{};P relays[M]{};
 for(size_t i=0;i<M;i++){
    auto& h=hooks[i];h.target=shu::image+sites[i];h.length=5;h.expected[0]=0xe8;
    int32_t distance=int32_t(original)-int32_t(sites[i]+5);memcpy(h.expected+1,&distance,4);
    if(!core->Readable(h.target,5)||memcmp(h.target,h.expected,5))return false;
 }
 bool ok=true;
 for(size_t i=0;i<M;i++){
    auto& h=hooks[i];relays[i]=core->MakeRelay(h.target,(const void*)dest);
    if(!relays[i]){ok=false;break;}
    auto d=intptr_t(relays[i])-intptr_t(h.target+5);
    if(d<INT32_MIN||d>INT32_MAX){ok=false;break;}
    int32_t distance=int32_t(d);h.replacement[0]=0xe8;memcpy(h.replacement+1,&distance,4);
 }
 if(!ok||!core->InstallHooks(label,hooks,S14_U32(M))){
    for(auto r:relays)if(r)core->FreeRelay(r);
    return false;
 }
 for(const auto& h:hooks)if(memcmp(h.target,h.replacement,5))return false;
 InterlockedExchange(live,1);return true;
}
static bool supported(){
 const auto* p=shu::api;
 return p&&p->Readable&&p->InstallHooks&&p->MakeRelay&&p->FreeRelay&&shu::image;
}
static bool attachPolicy(){
 using courtCommand::match;
 if(!supported()||readInt(&headquarters::policyOnline)||!match(policyGet,policyEntry)||!match(0x232557,policyTail))return false;
 capacity=shu::fn<Calculate>(policyGet);
 return link("SAN14CE.CourtView.Policy",policySites,policyGet,policy,&headquarters::policyOnline);
}
static bool attachFood(){
 using courtCommand::match;
 if(!supported()||readInt(&headquarters::foodOnline)||!match(foodGet,foodEntry)||!match(ownerGet,ownerEntry)||
    !match(foodSites[0]-sizeof unitArg,unitArg)||!match(foodSites[0]+5,foodResult))return false;
 provisions=shu::fn<Calculate>(foodGet);owner=shu::fn<Owner>(ownerGet);
 return link("SAN14CE.CourtView.Provisions",foodSites,foodGet,food,&headquarters::foodOnline);
}
}
