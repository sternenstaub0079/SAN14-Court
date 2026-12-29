#pragma once
// The command ribbon is cached. Ask the game's own reconstruction routine to update
// its child layout only when the player is idle and a promotion changed the ribbon.
namespace rankHud {
using shu::P;
using Check=int(__fastcall*)(P,const char*);
using Refresh=void(__fastcall*)(P);
using Style=BYTE(__fastcall*)(P);
static volatile LONG online{},running{};
static Check original{};
static Refresh rebuild{};
static Style style{};
static ULONGLONG after{};
static int __fastcall changed(P manager,const char* kind){
 if(readInt(&running)==LONG(GetCurrentThreadId()))return 1;
 return original(manager,kind);
}
static P pending(P menu){
 __try{
    if(!menu||shu::field<int>(menu,0x470)!=1)return nullptr;
    P hud=shu::field<P>(menu,0x478);
    if(!hud||shu::field<P>(hud,0)!=shu::image+0x13d9778||shu::field<int>(hud,0x90)!=-1)return nullptr;
    P root=shu::field<P>(hud,0x98);
    if(!root||shu::field<P>(root,0)!=shu::image+0x1478258)return nullptr;
    const BYTE old=shu::image[0x27d72bc];
    if(old!=2&&old!=3)return nullptr;
    shu::Context c{};
    if(!shu::session(c,false))return nullptr;
    if(supported(c.ruler)){
       if(!shu::readAccess().sample.continues(c,shu::dateAt(c)))return nullptr;
    }else if(c.force[0x47]<1||c.force[0x47]>9||!shu::cityRanks::playing(c))return nullptr;
    const BYTE desired=style(c.force);
    return (desired==2||desired==3)&&desired!=old?hud:nullptr;
 }__except(EXCEPTION_EXECUTE_HANDLER){courtDiag::caught("caught-RankHud",GetExceptionCode());return nullptr;}
}
static void sync(void* menu){
 if(!readInt(&online)||!readInt(&ready)||!readInt(&rankAccess::connected)||readInt(&running))return;
 const auto now=GetTickCount64();if(now<after)return;after=now+600;
 P hud=pending(static_cast<P>(menu));if(!hud)return;
 if(InterlockedCompareExchange(&running,LONG(GetCurrentThreadId()),0)!=0)return;
 const BYTE before=shu::image[0x27d72bc];
 __try{rebuild(hud);}
 __finally{InterlockedExchange(&running,0);}
 if(before!=shu::image[0x27d72bc])note("rank-hud-refreshed");
 else after=now+5000;
}
constexpr BYTE parent[]={0x40,0x57,0x48,0x83,0xec,0x30,0x48,0xc7,0x44,0x24,0x20,0xfe,0xff,0xff};
constexpr BYTE test[]={0xe8,0xc8,0xfc,0x11,0,0x85,0xc0,0x0f,0x84,1,1};
constexpr BYTE styleCall[]={0xe8,0x57,0x0e,0x43,0,0x3a,5,0x9d,0x48,0x38,2};
static bool attach(){
 using courtCommand::match;
 if(!readInt(&rankAccess::connected)||!secretariat::supported()||readInt(&online)||
    !match(0x4529a0,parent)||!match(0x4529e3,test)||!match(0x452a14,styleCall))return false;
 auto core=shu::api;
 original=shu::fn<Check>(0x5726b0);rebuild=shu::fn<Refresh>(0x4529a0);style=shu::fn<Style>(0x883870);
 S14_Hook h{};h.target=shu::image+0x4529e3;h.length=5;memcpy(h.expected,test,5);
 P relay=core->MakeRelay(h.target,(const void*)&changed);if(!relay)return false;
 const auto delta=intptr_t(relay)-intptr_t(h.target+5);
 if(delta<INT32_MIN||delta>INT32_MAX){core->FreeRelay(relay);return false;}
 const auto rel=int32_t(delta);h.replacement[0]=0xe8;memcpy(h.replacement+1,&rel,4);
 if(!core->InstallHooks("SAN14CE.CourtView.RankHud",&h,1)){core->FreeRelay(relay);return false;}
 if(memcmp(h.target,h.replacement,5))return false;
 InterlockedExchange(&online,1);return true;
}
}
