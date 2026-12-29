#pragma once
// Korean CE 1.0, SAN14 ModCore ABI 1. Only the ordinary officer branch of the
// game's command-capacity calculation participates. The ruler branch and the
// common correction/bonus code stay native. Never modify an officer or office.
namespace courtCommand {
using shu::P;
using GetPost=P(__fastcall*)(P);
using PostValue=int(__fastcall*)(P);
static GetPost nativePost{};
static PostValue nativeValue{};
static volatile LONG logged{};
static int effective(P person,P& world,int& id,bool& dual){
 using namespace shu;
 courts::Office s{};
 AcquireSRWLockShared(&lock);
 const bool ok=courts::lookup(person,s,dual,world);
 if(ok)id=field<WORD>(person,0x10);
 ReleaseSRWLockShared(&lock);
 return ok?s.cap:-1;
}
static P noPosition(P world){
 // In CE 0x49 is the actual unassigned office. Let R43 apply its own
 // NoPositionTroops setting via the same native getter used by the game.
 __try{
    P row=shu::field<P>(world,0x784F8+0x49*sizeof(P));
    return row&&shu::api->Readable(row,0x58)?row:nullptr;
 }__except(EXCEPTION_EXECUTE_HANDLER){courtDiag::caught("caught-CommandBridge",GetExceptionCode());return nullptr;}
}
static int __fastcall base(P person){
 if(readInt(&ready)&&readInt(&commandLimit::online)){
   P world{};int id=0;bool dual=false;
   int n=effective(person,world,id,dual);
   if(n>0){
     const LONG bit=dual?2:1;
     if(!(InterlockedOr(&logged,bit)&bit)){
       char s[128]{};
       std::snprintf(s,sizeof(s),"office-command-base person=%d dual=%d soldiers=%d",id,int(dual),n);
       note(s);
     }
     return n;
   }
   if(n==0){
     const auto idle=noPosition(world);
     if(idle)return nativeValue(idle);
   }
 }
 return nativeValue(nativePost(person));
}
constexpr unsigned site=0x2B4D10;
constexpr BYTE original[]={0x0F,0xB6,0x85,0xE7,0,0,0,0x3D,0xFF,0,0,0};
constexpr BYTE officerBranch[]={0x80,0xBD,0xE6,0,0,0,1,0x75,0x33};
constexpr BYTE useValue[]={0x44,0x8B,0xF8,0x48,0x8B,0xCD};
constexpr BYTE postProfile[]={0x0F,0xB6,0x81,0xE7,0,0,0};
constexpr BYTE valueProfile[]={0x40,0x56,0x48,0x83,0xEC,0x20,0x48,0x8B,0x41,0x48};
template<size_t N> static bool match(size_t at,const BYTE(&sig)[N]){
 return shu::api->Readable(shu::image+at,N)&&!memcmp(shu::image+at,sig,N);
}
static bool attach(){
 const auto* core=shu::api;
 if(!core||!core->Readable||!core->MakeRelay||!core->FreeRelay||!core->InstallHooks||!shu::image||
    !match(site,original)||!match(0x2B4CD4,officerBranch)||!match(0x2B4D44,useValue)||
    !match(0x93520,postProfile)||!match(0x93590,valueProfile))return false;
 nativePost=shu::fn<GetPost>(0x93520);
 nativeValue=shu::fn<PostValue>(0x93590);
 S14_Hook hook{};hook.target=shu::image+site;hook.length=sizeof(original);
 memcpy(hook.expected,original,sizeof(original));
 // RBP is the verified officer argument. ModCore supplies and owns the
 // addressable relay. Return the base in EAX to the native r15d assignment.
 BYTE body[]={0x48,0x8B,0xCD,0xE8,0,0,0,0,0xEB,0x2A,0x90,0x90};
 static_assert(sizeof(body)==sizeof(original)&&site+10+0x2A==0x2B4D44);
 auto* relay=core->MakeRelay(hook.target+3,(const void*)&base);
 if(!relay)return false;
 const auto relative=intptr_t(relay)-intptr_t(hook.target+8);
 if(relative<INT32_MIN||relative>INT32_MAX){core->FreeRelay(relay);return false;}
 const int32_t distance=int32_t(relative);
 memcpy(body+4,&distance,sizeof(distance));memcpy(hook.replacement,body,sizeof(body));
 if(!core->InstallHooks("SAN14CE.CourtView",&hook,1)){core->FreeRelay(relay);return false;}
 // Once accepted by ModCore the relay must remain valid until game shutdown.
 if(!match(site,body))return false;
 InterlockedExchange(&commandLimit::online,1);
 return true;
}
}
