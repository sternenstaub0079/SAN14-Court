#pragma once
#include "CourtDisplay.h"
// CE KO only. Use ModCore's checked call registration at the frame-end cleanup
// call, not a global DXGI detour. Do not change Present, resolution or focus.
namespace courtDisplay {
using Finish=void(__fastcall*)(void*);
static Finish finish{};
static unsigned mode=1,serial=0;
static bool installed=false,pending=false;
static ULONGLONG startedAt=0;
static Info logged{};
static std::atomic<bool> fault{false};
static bool running=false,metadataOnly=false;
static void run(void* renderer){
 if(cleanup.exchange(false))painter.reset();
 if(!live||!renderer||!readInt(&active)||fault)return;
 auto b=std::atomic_load(&latest);
 if(!b||GetForegroundWindow()!=b->game)return;
 auto p=static_cast<unsigned char*>(renderer);
 // The stock CE caller passes a null secondary target. A secondary test
 // present need not represent the game, so do not touch it.
 auto chain=*reinterpret_cast<IDXGISwapChain**>(p+0x3080);
 if(p[0x2fc0]){
   chain=*reinterpret_cast<IDXGISwapChain**>(p+0x2fc8);
   if(!chain)return;
 }
 try{draw(chain,b);}catch(...){fault=true;}
}
static void __fastcall beforePresent(void* renderer){
 finish(renderer);
 if((!live&&!cleanup)||fault||!TryAcquireSRWLockExclusive(&drawLock))return;
 __try {run(renderer);}
 __except(GetExceptionCode()==EXCEPTION_ACCESS_VIOLATION?EXCEPTION_EXECUTE_HANDLER:EXCEPTION_CONTINUE_SEARCH){fault=true;}
 ReleaseSRWLockExclusive(&drawLock);
}
static bool attach(const S14_CoreAPI* core,unsigned char* base,size_t size){
 constexpr unsigned site=0x956fce,original=0x9557c0;
 const unsigned char start[]={0x48,0x8b,0xcf,0xe8,0xed,0xe7,0xff,0xff,0x48,0x85,0xed,0x75,7,0x48,0x8d,0xaf,0xc0,0x2f,0,0};
 const unsigned char present[]={0x48,0x8b,0x8f,0x80,0x30,0,0,0x48,0x85,0xc9,0x74,0x0f,0x8b,0x97,0x5c,0x30,0,0,0x45,0x33,0xc0,0x48,0x8b,1,0xff,0x50,0x40};
 constexpr unsigned tail=0x957041-sizeof(present);
 if(!core||!base||!core->Readable||!core->InstallHooks||!core->MakeRelay||!core->FreeRelay||
    size<0x957041||!core->Readable(base+site-3,0x957041-site+3)||
    memcmp(base+site-3,start,sizeof(start))||memcmp(base+tail,present,sizeof(present)))return false;
 S14_Hook h{};h.target=base+site;h.length=5;
 memcpy(h.expected,start+3,5);h.replacement[0]=0xe8;
 auto relay=core->MakeRelay(h.target,reinterpret_cast<const void*>(&beforePresent));
 if(!relay)return false;
 auto delta=intptr_t(relay)-intptr_t(h.target+5);
 if(delta<INT32_MIN||delta>INT32_MAX){core->FreeRelay(relay);return false;}
 int32_t rel=int32_t(delta);memcpy(h.replacement+1,&rel,4);
 finish=reinterpret_cast<Finish>(base+original);
 if(!core->InstallHooks("SAN14CE.CourtView.Screen", &h,1)){core->FreeRelay(relay);return false;}
 return !memcmp(h.target,h.replacement,5);
}
static void close(){
 scaledView.revoke();stop();running=false;pending=false;metadataOnly=false;
}
static void info(HWND game,HWND surface,bool popup,int w,int h){
 MONITORINFOEXW mi{};mi.cbSize=sizeof(mi);
 DEVMODEW dm{};dm.dmSize=sizeof(dm);
 if(GetMonitorInfoW(MonitorFromWindow(game,MONITOR_DEFAULTTONEAREST),&mi)){
   if(!EnumDisplaySettingsExW(mi.szDevice,ENUM_CURRENT_SETTINGS,&dm,0))dm={};
 }
 RECT rc{};GetWindowRect(surface,&rc);
 char msg[450]{};
 std::snprintf(msg,sizeof msg,"court-screen route=%s monitors=%d monitor=%ld,%ld,%ld,%ld actual=%ld,%ld,%ld,%ld client=%dx%d gameDpi=%u uiDpi=%u foreground=%d ownerTop=%d surfaceTop=%d mode=%u ready=%d activeMode=%lux%lu hz=%lu",
 popup?"popup":"child",GetSystemMetrics(SM_CMONITORS),mi.rcMonitor.left,mi.rcMonitor.top,mi.rcMonitor.right,mi.rcMonitor.bottom,
 rc.left,rc.top,rc.right,rc.bottom,w,h,GetDpiForWindow(game),GetDpiForWindow(surface),int(GetForegroundWindow()==game),
 int((GetWindowLongPtrW(game,GWL_EXSTYLE)&WS_EX_TOPMOST)!=0),int((GetWindowLongPtrW(surface,GWL_EXSTYLE)&WS_EX_TOPMOST)!=0),mode,int(installed),
 dm.dmPelsWidth,dm.dmPelsHeight,dm.dmDisplayFrequency);
 note(msg);
}
static void feed(bool repaint,int w,int h,const void* scaled=nullptr){
 if(!installed||!mode)return;
 if(fault){if(installed){close();installed=false;note("court-dx-fallback cause=render-exception");}return;}
 if(!running){
   ++serial;pending=true;startedAt=GetTickCount64();running=true;logged={};repaint=true;
 }
 auto r=status();
 const bool ours=r.ticket==serial;
 // Probe on any game window. A child surface may be covering an exclusive
 // output as well. Ordinary windows do not need a per-repaint pixel snapshot.
 const bool wants=ours&&r.result==Result::NeedPixels&&metadataOnly;
 const bool only=mode==1&&((!ours&&!courtPopup)||(ours&&r.result==Result::Window)||blocked==serial);
 if((repaint||wants)&&!(only&&metadataOnly)){
   try{
     auto s=std::make_shared<Board>();s->game=owner;s->cw=w;s->ch=h;s->ticket=serial;s->mode=mode;
     s->popup=courtPopup;
     s->canvas=canvas;s->margin=courtMargin(state.shuUI());
     if(!only)s->pixels.assign(surfacePixels,surfacePixels+court::W*court::H);
     if(!only&&scaled)scaledView.offer(s,scaled);
     submit(s);metadataOnly=only;
   }catch(...){close();installed=false;note("court-dx-fallback cause=cpu-memory");return;}
 }
 if(ours&&r.result!=Result::Foreign&&r.result!=Result::NeedPixels){
   pending=false;
   if(logged.result!=r.result||logged.width!=r.width||logged.height!=r.height||logged.format!=r.format||
      logged.windowed!=r.windowed||logged.fullscreen!=r.fullscreen||logged.route!=r.route||
      logged.modeHr!=r.modeHr||logged.hr!=r.hr||logged.samples!=r.samples||logged.effect!=r.effect){
     char line[360]{};
     std::snprintf(line,sizeof line,"court-dx result=%s buffer=%ux%u format=%u samples=%u fullscreen=%d windowed=%d effect=%u gpu=%04x:%04x hr=%08lx reason=%s modeHr=%08lx",
        title(r.result),r.width,r.height,r.format,r.samples,r.fullscreen,r.windowed,r.effect,r.vendor,r.device,(unsigned long)r.hr,
        reason(r.route),(unsigned long)r.modeHr);
     note(line);logged=r;
     if(r.result!=Result::Copy&&r.result!=Result::Window)note("court-dx-fallback");
   }
 }else if(pending&&GetTickCount64()-startedAt>2600){
   pending=false;note(r.ticket==serial?"court-dx-timeout cause=other-output":"court-dx-timeout cause=no-frame");
 }
}
}
