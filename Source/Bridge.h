#pragma once
#include "modcore_abi.h"
#include <bcrypt.h>
#pragma comment(lib,"bcrypt.lib")
#include <cstdio>
#include <cstddef>
// Observe the appointment state's normal lifecycle through the installed Layout ABI.
// Keep legacy offices intact. Only confirmed personnel changes affect native loyalty.
#include "CourtNotice.h"
static wchar_t fileName[MAX_PATH]{};
static SRWLOCK logLock=SRWLOCK_INIT;
// Keep the diagnostic lines, but open and write the log once per report.
struct CourtLog {
 char data[2400]{};int used=0;
 void add(const char* text){
   if(!fileName[0])return;
   SYSTEMTIME st{};GetLocalTime(&st);
   int n=std::snprintf(data+used,sizeof(data)-used,"%04u-%02u-%02u %02u:%02u:%02u pid=%lu %s\r\n",st.wYear,st.wMonth,st.wDay,st.wHour,st.wMinute,st.wSecond,GetCurrentProcessId(),text);
   if(n>0&&n<int(sizeof(data))-used)used+=n;
 }
 void flush(){
   if(!used)return;
   AcquireSRWLockExclusive(&logLock);
   HANDLE f=CreateFileW(fileName,FILE_APPEND_DATA,FILE_SHARE_READ|FILE_SHARE_WRITE,nullptr,OPEN_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);
   if(f!=INVALID_HANDLE_VALUE){
     DWORD done=0;WriteFile(f,data,used,&done,nullptr);CloseHandle(f);
   }
   ReleaseSRWLockExclusive(&logLock);
   used=0;
 }
};
static void note(const char* text){courtDiag::observe(text);CourtLog log;log.add(text);log.flush();}
// SAN14 Grand Library, docs/orig/ui_native.md, "임면": route only command 0x0D.
// The game's own menu consumes the command at HUD+0x90 and resets it to -1.
// Confirmed coronations debit owned cities, home first. AI emperors persist in the native rank field.
using MenuUpdate=void(__fastcall*)(void*,void*,void*,void*);
static MenuUpdate originalUpdate{};
static volatile LONG ready{},active{},generation{},nativeSeen{};
static volatile LONG64 uiPulse{},requestTime{},openStart{},rosterReady{};
static LONG64 perfTick(){
 LARGE_INTEGER t{};QueryPerformanceCounter(&t);return t.QuadPart;
}
static ULONGLONG readTime(volatile LONG64* n);
// Producer publishes phase boundaries before active. The UI samples only this opening.
static volatile LONG64 beginRead{},endRead{},endPrep{};
static void logOpening(){
 LARGE_INTEGER f{};if(!QueryPerformanceFrequency(&f)||!f.QuadPart)return;
 const auto now=perfTick(),start=(LONG64)readTime(&openStart),roster=(LONG64)readTime(&rosterReady);
 if(!start||roster<start||now<roster)return;
 const LONG64 a=readTime(&beginRead),b=readTime(&endRead),c=readTime(&endPrep);
 const bool split=a>=start&&a<=b&&b<=c&&c<=roster;
 const auto ms=[&](LONG64 tick){return tick*1000.0/f.QuadPart;};
 char msg[268]{};
 std::snprintf(msg,sizeof msg,"court-open roster_ms=%.1f display_ms=%.1f total_ms=%.1f people=%zu observe_ms=%.1f fetch_ms=%.1f prep_ms=%.1f publish_ms=%.1f",
 (roster-start)*1000.0/f.QuadPart,(now-roster)*1000.0/f.QuadPart,(now-start)*1000.0/f.QuadPart,state.b.men.size(),
 split?ms(a-start):0,split?ms(b-a):0,split?ms(c-b):0,split?ms(roster-c):0);
 note(msg);
}
static HANDLE wake{};
static void* menuState{};
static LONG shown{};
static LONG readInt(volatile LONG* n){return InterlockedCompareExchange(n,0,0);}
static ULONGLONG readTime(volatile LONG64* n){return (ULONGLONG)InterlockedCompareExchange64(n,0,0);}
static void pulse(){InterlockedExchange64(&uiPulse,(LONG64)GetTickCount64());}
#include "CourtTimings.h"
#include "Runtime.h"
static volatile LONG enteringCourt{};
static bool stopWarm(){
 return readInt(&active)||readInt(&enteringCourt)||readInt(&shu::warmSignal);
}
// All warm work runs on the single UI thread, in between input batches.
static void scheduleWarm(Book&& copy,LONG epoch);
static void serviceWarm();
static void warmWhenIdle(){
 if(!readInt(&shu::warmSignal)||readInt(&active)||readInt(&enteringCourt))return;
 Book copy;
 AcquireSRWLockShared(&shu::lock);
 const LONG pending=InterlockedExchange(&shu::warmSignal,0);
 const LONG epoch=readInt(&shu::warmEpoch);
 try{if(pending)copy=shu::published;}
 catch(...){ReleaseSRWLockShared(&shu::lock);return;}
 ReleaseSRWLockShared(&shu::lock);
 if(!copy.ok||stopWarm())return;
 try{
   if(pending==1)copy.info=shu::scenarioCaption(copy.filled());
   const auto t=perfTick();
   const bool ready=preheat(copy,stopWarm,true);
   if(!stopWarm()){
      char msg[100]{};
      std::snprintf(msg,sizeof msg,"court-warm complete=%d cost_ms=%.1f cache_kib=%zu source=%s",int(ready),courtTiming::ms(perfTick()-t),lettering::cache.bytes/1024,pending==2?"save":"new");
      note(msg);
      if(ready&&epoch==readInt(&shu::warmEpoch))scheduleWarm(std::move(copy),epoch);
   }
 }catch(...){note("court-warm-skipped");}
}
#include "R43.h"
#include "CrownReplay.h"
#include "CrownReplayPlay.h"
#include "RankScenes.h"
#include "PersonTitle.h"
#include "ListTitle.h"
#include "CommandBridge.h"
#include "BureauBridge.h"
#include "BureauCap.h"
#include "FieldCommand.h"
#include "WuEffects.h"
#include "WuDefense.h"
#include "CourtIncome.h"
#include "Secretariat.h"
#include "HanAbsence.h"
#include "MarchBridge.h"
#include "RankAccess.h"
#include "RankList.h"
#include "RankLabel.h"
#include "RankHud.h"
#include "CourtDirectory.h"
#include "CourtPriority.h"
static bool takeOfficeChoice(void* statePtr,bool testing=false){
 if(!statePtr)return false;
 __try {
   const auto s=static_cast<unsigned char*>(statePtr);
   const auto phase=*reinterpret_cast<const int*>(s+0x470);
   if(phase!=1&&phase!=2)return false;
   auto hud=*reinterpret_cast<unsigned char**>(s+0x478);
   if(!hud || (reinterpret_cast<uintptr_t>(hud)&3u))return false;
   auto selection=reinterpret_cast<volatile LONG*>(hud+0x90);
   constexpr LONG selectOffice=0x0D;
   return *selection==selectOffice && (testing||shu::route()) && InterlockedCompareExchange(selection,-1,selectOffice)==selectOffice;
 } __except(EXCEPTION_EXECUTE_HANDLER){courtDiag::caught("caught-Bridge",GetExceptionCode());return false;}
}
static void queueEstimate(){
 state.estimateTicket=shu::askEstimate(shown,state.req);
}
static void refreshRecordList(){shu::list(state.b);}
static ULONGLONG submittedAt=0;
static void submit(){
 submittedAt=GetTickCount64();
 if(!shu::send(shown,state.req)){state.wait=false;state.note=L"상태 변경 · 다시 열어 줘";}
}
static volatile LONG foreignCeremony{},nameGeneration{};
static void showScene(const accession::Scene& e){
 state.present(e);
 char msg[144]{};
 std::snprintf(msg,sizeof msg,"accession-scene owner=%s reference=%d ruler=%d kingdom=%d date=%d",e.ai?"ai":"player",e.id(),e.ruler,e.country,e.date);note(msg);
}
static bool nextCourtScene(){
 accession::Scene e{};
 if(!shu::ceremonies::pop(e))return false;
 showScene(e);return true;
}
static void __fastcall update(void* statePtr,void* a2,void* a3,void* a4){
 if(!originalUpdate)return;
 if(!readInt(&ready)||(courtEditor::active&&courtEditor::active())){originalUpdate(statePtr,a2,a3,a4);return;}
 static LONG once{};
 if(!once){once=1;note("strategy-menu-ready");}
 const bool stale=GetTickCount64()-readTime(&uiPulse)>4000;
 if(readInt(&active)){
   if(readInt(&directory::visible)&&!stale)return;
   if(readInt(&foreignCeremony)&&!stale&&statePtr==menuState)return;
   if(statePtr==menuState && !stale){
     // Prevent the underlying strategy screen from processing input while the modal is up.
     const auto tickStart=courtTiming::enterStrategy();
     takeOfficeChoice(statePtr,true);
     if(shu::tick(readInt(&generation))&&wake)SetEvent(wake);
     courtTiming::afterStrategy(tickStart);
     return;
   }
   InterlockedExchange(&active,0);
   InterlockedExchange(&directory::visible,0);
   InterlockedExchange(&foreignCeremony,0);
   note(stale?"ui-timeout":"strategy-state-changed");
   if(wake)SetEvent(wake);
 }
 if(stale){originalUpdate(statePtr,a2,a3,a4);return;}
 const bool opening=takeOfficeChoice(statePtr);
 if(opening){
   InterlockedExchange(&enteringCourt,1);
   const auto t=perfTick();courtTiming::beginStrategy(t);
   InterlockedExchange64(&openStart,t);
 }
 shu::observe(statePtr,opening);
 rankAccess::syncCommand();
 if(!opening)rankHud::sync(statePtr);
 // A native replay returns to the strategy state. A custom ceremony
 // returns here only after its final page is dismissed.
 if(crownReplay::running()){originalUpdate(statePtr,a2,a3,a4);return;}
 bool naming=false;
 if(wake){
    shu::Context c{};shu::StatusSample sample{};
    if(readInt(&shu::ceremonies::promptReady)&&shu::readStatus(statePtr,c,sample))
       naming=shu::ceremonies::nameDue(c,sample.date);
 }
 if(opening||naming){
   if(!opening){
      InterlockedExchange(&enteringCourt,1);const auto t=perfTick();
      courtTiming::beginStrategy(t);InterlockedExchange64(&openStart,t);
   }
   InterlockedExchange(&directory::visible,0);
   menuState=statePtr;
   InterlockedExchange64(&requestTime,(LONG64)GetTickCount64());
   InterlockedExchange(&shu::warmSignal,0);
   const LONG gen=InterlockedIncrement(&generation);
   InterlockedExchange(&nameGeneration,naming?gen:0);
   CourtLog openingLog;
   shu::start(gen,&openingLog);
   InterlockedExchange64(&rosterReady,perfTick());
   InterlockedExchange(&active,1);InterlockedExchange(&enteringCourt,0);
   if(wake)SetEvent(wake);
   openingLog.add("office-command-routed");openingLog.flush();
   return;
 }
 if(shu::ceremonies::pendingEvent()&&wake){
    shu::Context current{};shu::StatusSample sample{};
    if(shu::readStatus(statePtr,current,sample)&&shu::cityRanks::playing(current)){
       accession::Scene next{};
       if(shu::ceremonies::peek(next)&&crownReplay::start(statePtr,current,next)){
          shu::ceremonies::pop(next);return;
       }
       InterlockedExchange(&enteringCourt,1);
       const auto t=perfTick();courtTiming::beginStrategy(t);
       InterlockedExchange64(&openStart,t);InterlockedExchange64(&rosterReady,t);
       menuState=statePtr;
       InterlockedExchange64(&requestTime,LONG64(GetTickCount64()));
       InterlockedExchange(&directory::visible,0);
       InterlockedIncrement(&generation);
       InterlockedExchange(&foreignCeremony,1);
       InterlockedExchange(&active,1);InterlockedExchange(&enteringCourt,0);
       SetEvent(wake);return;
    }
 }
 originalUpdate(statePtr,a2,a3,a4);
}
static void __cdecl reportNativeLayout(void* layout,void*){
 if(!layout)return;
 __try {
    const auto vt=*static_cast<const uintptr_t*>(layout);
    if(vt==reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr))+0x14485F8u){
       InterlockedIncrement(&nativeSeen);note("native-post-layout-detected");
    }
 } __except(EXCEPTION_EXECUTE_HANDLER){courtDiag::caught("caught-Bridge",GetExceptionCode());}
}
#include "CourtDisplayBridge.h"
static void onDismiss(){
 courtDisplay::close();
 if(wnd)DestroyWindow(wnd);
 state.forgetForces();owner=nullptr;state.mode=0;state.ceremony={};
 InterlockedExchange(&foreignCeremony,0);
 InterlockedExchange(&directory::visible,0);
 InterlockedExchange(&active,0);
 note("return-to-strategy");
}
struct LayoutApi{uint32_t size,version;void* functions[6];};
static bool connect(){
 HMODULE h=GetModuleHandleW(L"SAN14_Layout.dll");
 if(GetFileAttributesW((S(fileName).substr(0,S(fileName).find_last_of(L'\\'))+L"\\CourtStandalone.flag").c_str())==INVALID_FILE_ATTRIBUTES){
   for(int t=0;!h&&t<150;t++){Sleep(100);h=GetModuleHandleW(L"SAN14_Layout.dll");}
 }
 // 19.3 and R43 share ABI v1. Keep the current owner and check the actual service size.
 // Standard Layout API dependency. No search of the working directory or PATH.
 if(!h){
    wchar_t game[MAX_PATH]{};
    DWORD size=GetModuleFileNameW(nullptr,game,MAX_PATH);
    if(size&&size<MAX_PATH){
       auto tail=wcsrchr(game,L'\\');
       if(tail&&!wcscpy_s(tail+1,MAX_PATH-(tail+1-game),L"SAN14_Layout.dll"))
          h=LoadLibraryExW(game,nullptr,LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR|LOAD_LIBRARY_SEARCH_SYSTEM32);
    }
    if(h)note("court-layout-local");
 }
 if(!h){note("layout-not-loaded");return false;}
 auto init=(bool(__cdecl*)(uint32_t))GetProcAddress(h,"SAN14LayoutInitialize");
 auto apiFn=(const LayoutApi*(__cdecl*)(uint32_t))GetProcAddress(h,"SAN14LayoutGetApi");
 auto publish=(void(__cdecl*)())GetProcAddress(h,"SAN14LayoutPublish");
 if(!init||!apiFn||!publish||!init(S14_LAYOUT_ABI_V1)){note("layout-init-error");return false;}
 const auto* api=apiFn(S14_LAYOUT_ABI_V1);
 if(!api||api->version!=S14_LAYOUT_ABI_V1||api->size<sizeof(LayoutApi)||!api->functions[0]||!api->functions[4]){note("layout-abi-error");return false;}
 note("layout-v1-service-ready");
 using Register=int(__cdecl*)(const char*,uint32_t,uint32_t,void*,void**,uint32_t);
 auto bind=(Register)api->functions[0]; auto status=(int(__cdecl*)(int))api->functions[4];
 // Supported Korean CE profile only. Use the existing Layout registration service.
 // CUserStrategyState menu tick (slot 5). Do not replace the game's appointment state.
 r43::Choice choice;
 if(!r43::select(choice))return false;
 courtEditor::active=courtEditor::lookup();
 if(!r43::sameOwner(choice.expected)||!choice.intact()){note("r43-menu-route-not-confirmed");return false;}
 const int begin=bind("HanCourtView",r43::menuRva,r43::gameTick,(void*)&update,(void**)&originalUpdate,choice.flags);
 if(begin<=0){note("menu-route-unavailable");return false;}
 using Listener=int(__cdecl*)(uint32_t,const char*,void(__cdecl*)(void*,void*),void*);
 if(api->functions[5]){
    const int sub=reinterpret_cast<Listener>(api->functions[5])(0,nullptr,reportNativeLayout,nullptr);
    note(sub>0?"native-audit-ready":"native-audit-unavailable");
 }
 rankScenes::attach(bind);
 crownReplay::attach(bind);
 personTitle::attach(bind);
 listTitle::attach(bind);
 rankList::attach(bind);
 rankLabel::attach(bind);
 publish();
 const int a=status(begin);
 if(!r43::finish(choice,a,originalUpdate,courtVideo::prepare)){
   note("r43-menu-route-not-confirmed");
   if(api->functions[3]&&(a==1||a==2))reinterpret_cast<int(*)(int)>(api->functions[3])(begin);
   return false;
 }
 if(choice.mode==r43::Mode::AfterEditor)note("r43-scenario-editor-chain-ok");
 else note(choice.mode==r43::Mode::AfterFog?"r43-fog-chain-ok":choice.mode==r43::Mode::AfterTalent?"r43-domestic-talent-chain-ok":"r43-talent-disabled-native-ok");
 crownReplay::activate(status,rankScenes::activate(status));
 personTitle::activate(status);
 listTitle::activate(status);
 rankList::activate(status);
 rankLabel::activate(status);
 return true;
}
static bool own(HWND h){
 DWORD pid=0;return h&&GetWindowThreadProcessId(h,&pid)&&pid==GetCurrentProcessId();
}
// Draw every frame into a private DIB, then publish it to the child in one operation.
static BoardScaler scaler;
struct Frame {
 void* storage=nullptr;
 HDC dc{}; HBITMAP image{}; HGDIOBJ original{}; int width{},height{};
 // Park at most one buffer on the UI thread. No HWND, campaign or native data is reused.
 ULONGLONG until{},memoryCheck{};
 static bool spare(){
   MEMORYSTATUSEX ram{sizeof(ram)};
   return GlobalMemoryStatusEx(&ram)&&ram.dwMemoryLoad<85&&ram.ullAvailPhys>=768ull*1024*1024;
 }
 bool exact=false;
 RectI priorCanvas{};
 unsigned margin{};
 std::vector<unsigned> reference;
 void park(){
   if(!dc)return;
   const auto now=GetTickCount64();
   if(until){
      if(now>=until||(now>=memoryCheck&&!spare()))drop();
      if(now>=memoryCheck)memoryCheck=now+2000;
      return;
   }
   if(!exact||size_t(width)*height>3840u*2160u||!spare()){drop();return;}
   try{reference.assign(surfacePixels,surfacePixels+W*H);}
   catch(...){drop();return;}
   until=now+15000;
 }
 void drop(){
   courtDisplay::scaledView.revoke();
   until=0;exact=false;std::vector<unsigned>().swap(reference);
   if(dc && original)SelectObject(dc,original);
   if(image)DeleteObject(image);
   if(dc)DeleteDC(dc);
   dc=nullptr;image=nullptr;original=nullptr;storage=nullptr;width=height=0;
 }
 bool fit(int w,int h){
   if(w==width && h==height && dc)return true;
   drop();
   if(w<1||h<1||w>8192||h>8192)return false;
   BITMAPINFO info{};auto& head=info.bmiHeader;
   head.biSize=sizeof(head);head.biWidth=w;head.biHeight=-h;head.biPlanes=1;
   head.biBitCount=32;head.biCompression=BI_RGB;
   void* data=nullptr;
   dc=CreateCompatibleDC(nullptr);
   image=CreateDIBSection(nullptr,&info,DIB_RGB_COLORS,&data,nullptr,0);
   if(!dc || !image || !data){drop();return false;}
   original=SelectObject(dc,image);
   if(!original || original==HGDI_ERROR){drop();return false;}
   storage=data;width=w;height=h;return true;
 }
 // Seed a single scaled DIB with a private rendering. It is never shown directly.
 // The fresh roster is composed and checked pixel by pixel before every first send.
 bool prime(const Book& book,int w,int h){
    if(stopWarm()||!book.ok||w<640||h<360||w>8192||h>8192||
       size_t(w)*h<1600u*900u||size_t(w)*h>3840u*2160u||!spare())return false;
    Model trial;trial.receive(book,true);
    const bool ink=trial.shuUI()&&typography::shuSheet;
    auto& background=ink==layers::inkActive?layers::paper:layers::inkPaper;
    if(!trial.shuList()||background.pixels.size()!=size_t(W)*H||stopWarm())return false;
    drop();
    if(!fit(w,h))return false;
    try{
       reference=background.pixels;
       if(!ink){
          auto& r=layers::rosterPaper;
          for(int j=0;j<r.h;++j)memcpy(reference.data()+(r.y+j)*W+r.x,r.pixels.data()+j*r.w,size_t(r.w)*4);
       }
       bool good=false;
       {
          Bitmap bmp(W,H,W*4,PixelFormat32bppPARGB,(BYTE*)reference.data());
          if(bmp.GetLastStatus()==Ok){
             Graphics g(&bmp);Paint p(g);p.draw(trial,-2,false,true);
             good=g.GetLastStatus()==Ok;
          }
       }
       if(!good){drop();return false;}
       priorCanvas=courtCanvas(w,h,trial.shuUI(),false);margin=courtMargin(trial.shuUI());
       if(stopWarm()||!scaler.blit(reference.data(),storage,w,h,priorCanvas,{0,0,W,H},margin)){
          drop();return false;
       }
       exact=true;until=GetTickCount64()+120000;return true;
    }catch(...){drop();return false;}
 }
 bool present(HWND child,int w,int h){
   const bool profile=courtTiming::screen.live();
   const auto begin=profile?perfTick():0;
   courtDisplay::scaledView.revoke();
   if(until&&GetTickCount64()>=until)drop();
   if(!fit(w,h))return false;
   const bool parked=until!=0;until=0;
   fitCourt(w,h);
   const RectI update=compose();
   const auto drawn=profile?perfTick():0;
   const auto tint=courtMargin(state.shuUI());
   bool scaled=false;int reused=0;
   if(parked&&exact&&reference.size()==size_t(W)*H&&margin==tint&&
      priorCanvas.x==canvas.x&&priorCanvas.y==canvas.y&&priorCanvas.w==canvas.w&&priorCanvas.h==canvas.h){
      // Compare finished pixels, including labels and hover state. blit expands dirty rows for filtering.
      // A new date, name or treasury amount need not invalidate all intervening rows.
      scaled=true;
      for(int y=0;y<H&&scaled;){
         auto different=[&](int row){return memcmp(reference.data()+row*W,surfacePixels+row*W,W*4)!=0;};
         if(!different(y)){++reused;++y;continue;}
         const int top=y++;
         int end=y;
         while(y<H&&y-end<6){if(different(y))end=y+1;++y;}
         scaled=scaler.blit(surfacePixels,storage,w,h,canvas,{0,top,W,end-top},tint);
      }
   }else{
      scaled=scaleBoard(scaler,storage,w,h,canvas,parked?RectI{0,0,W,H}:update,state.shuUI());
   }
   exact=scaled;priorCanvas=canvas;margin=tint;
   if(!scaled){
     Graphics g(dc);
     g.SetCompositingMode(CompositingModeSourceCopy);
     g.Clear(Color(courtMargin(state.shuUI())));
     g.SetInterpolationMode(InterpolationModeBilinear);
     g.SetPixelOffsetMode(PixelOffsetModeHalf);
     if(g.DrawImage(rendered,Rect(canvas.x,canvas.y,canvas.w,canvas.h),0,0,W,H,UnitPixel)!=Ok)return false;
     g.Flush(FlushIntentionSync);
   }
   const auto sized=profile?perfTick():0;
   SIZE size{w,h};POINT src{};
   // Surface position is managed separately from pixel updates.
   // Premultiplied surface. The base wash alone is 90%, lettering stays opaque.
   BLENDFUNCTION alpha{AC_SRC_OVER,0,255,AC_SRC_ALPHA};
   // Present a single dirty rectangle for partial board and picker updates.
   // The original full update is used on entry, resize and API failure.
   bool sent=false;
   if(!parked&&scaled&&(update.w!=W||update.h!=H)){
      RECT dirtyArea=updateBounds(canvas,w,h,update);
      UPDATELAYEREDWINDOWINFO info{};info.cbSize=sizeof(info);
      info.psize=&size;info.hdcSrc=dc;info.pptSrc=&src;info.pblend=&alpha;
      info.dwFlags=ULW_ALPHA;info.prcDirty=&dirtyArea;
      sent=UpdateLayeredWindowIndirect(child,&info)!=FALSE;
   }
   if(!sent&&!UpdateLayeredWindow(child,nullptr,nullptr,&size,dc,&src,0,&alpha,ULW_ALPHA))return false;
   if(profile)courtTiming::screen.frame(begin,drawn,sized,perfTick(),update.w==W&&update.h==H,scaled&&reused>0);
   dirty=false;return true;
 }
};
#include "Banner.h"
static Frame frame;
struct IdleBatch {
 std::unique_ptr<Book> book;
 int next=0;
 LONG generationId{},epoch{};
 LONG64 cost=0,maxStep=0;
};
static IdleBatch idle;
static void scheduleWarm(Book&& copy,LONG epoch){
 idle={};idle.book=std::make_unique<Book>(std::move(copy));
 idle.generationId=readInt(&generation);idle.epoch=epoch;
}
static void serviceWarm(){
 if(!idle.book)return;
 if(stopWarm()||idle.generationId!=readInt(&generation)||idle.epoch!=readInt(&shu::warmEpoch)||wnd){idle={};return;}
 try{
    auto t=perfTick();bool done=false;
    if(!idle.next){
       ++idle.next;
       HWND h=GetForegroundWindow();RECT rc{};
       if(own(h)&&!IsIconic(h)&&GetClientRect(h,&rc))frame.prime(*idle.book,rc.right,rc.bottom);
    }else{
       done=!warmPart(*idle.book,idle.next-1,stopWarm);++idle.next;
    }
    auto elapsed=perfTick()-t;
    idle.cost+=elapsed;idle.maxStep=std::max(idle.maxStep,elapsed);
    if(done){
       char msg[156]{};
       std::snprintf(msg,sizeof msg,"court-idle cached=%d cost_ms=%.1f max_step_ms=%.1f",int(frame.until!=0),courtTiming::ms(idle.cost),courtTiming::ms(idle.maxStep));
       idle={};note(msg);
    }
 }catch(...){idle={};note("court-warm-skipped");}
}
static HWND createSurface(HWND parent,int w,int h,POINT pt) {
 MONITORINFO mi{sizeof(mi)};
 courtPopup=GetMonitorInfoW(MonitorFromWindow(parent,MONITOR_DEFAULTTONEAREST),&mi)&&fullClient(pt,w,h,mi.rcMonitor);
 if(courtPopup){
   auto popup=CreateWindowExW(WS_EX_LAYERED|WS_EX_NOACTIVATE|WS_EX_TOOLWINDOW,cls,L"중앙관제",WS_POPUP,pt.x,pt.y,w,h,parent,nullptr,instance,nullptr);
   if(popup)return popup;
   courtPopup=false;note("popup-create-failed");
 }
 return CreateWindowExW(WS_EX_LAYERED,cls,L"중앙관제 · 독립 관제",
     WS_CHILD|WS_CLIPSIBLINGS,0,0,w,h,parent,nullptr,instance,nullptr);
}
static void suspendPopup(){
 courtDisplay::close();
 if(!wnd||!courtPopup||!IsWindowVisible(wnd))return;
 down=dragGrip=-1;staged.cancel();
 if(GetCapture()==wnd)ReleaseCapture();
 ShowWindow(wnd,SW_HIDE);
}
static void sync(){
 const LONG gen=readInt(&generation);
 if(!readInt(&active)||gen!=shown){
   if(wnd||courtDisplay::running)courtDisplay::close();
   if(wnd)DestroyWindow(wnd);
   if(frame.dc)frame.park();
   owner=nullptr;
   if(!readInt(&active))return;
 }

 if(!owner){
   if(GetTickCount64()-readTime(&requestTime)>2500){note("no-active-game-window");onDismiss();return;}
   HWND candidate=GetForegroundWindow();
   if(!own(candidate) || IsIconic(candidate))return;
   RECT r{};if(!GetClientRect(candidate,&r)||r.right<640||r.bottom<360)return;

   owner=candidate;shown=gen;
 }
 if(!own(owner)){onDismiss();return;}
 if(IsIconic(owner)||!IsWindowVisible(owner)){
    suspendPopup();
    return;
 }
 POINT pt{};if(!ClientToScreen(owner,&pt)){note("court-surface-hidden");onDismiss();return;}
 RECT r{};if(!GetClientRect(owner,&r)||r.right<1||r.bottom<1)return;
 const bool initial=!wnd;
 const bool dimensionsChanged=initial||frame.width!=r.right||frame.height!=r.bottom;
 if(initial){
   courtTiming::screen.begin();
   bool loaded=false;
   state.mode=0;state.ceremony={};
   if(readInt(&foreignCeremony))loaded=nextCourtScene();
   else if(readInt(&directory::visible))loaded=directory::receive(gen,state);
   else{
      Book v;if((loaded=shu::receive(gen,v))){
         state.receive(v,true);
         if(InterlockedExchange(&nameGeneration,0)==gen&&state.chooseAfter())note("kingdom-after-ceremony");
      }
   }
   if(!loaded){note("missing-roster");onDismiss();return;}
   changed();
   wnd=createSurface(owner,r.right,r.bottom,pt);
   if(!wnd){note("child-create-failed");onDismiss();return;}
   note(courtPopup?"popup-created":"child-created");
 }
 static bool shotDown=false,escDown=false;
 const bool foreground=GetForegroundWindow()==owner||GetForegroundWindow()==wnd;
 const bool shot=(GetAsyncKeyState(VK_F12)&0x8000)!=0;
 const bool esc=(GetAsyncKeyState(VK_ESCAPE)&0x8000)!=0;
 const bool take=!initial&&foreground&&shot&&!shotDown;
 const bool back=!initial&&foreground&&courtPopup&&esc&&!escDown;
 shotDown=shot;escDown=esc;
 if(!initial&&courtPopup&&!foreground){suspendPopup();return;}
 if(back){SendMessageW(wnd,WM_KEYDOWN,VK_ESCAPE,0);return;}
 if(!initial&&courtPopup){
    RECT a{};
    if(!GetWindowRect(wnd,&a)||a.left!=pt.x||a.top!=pt.y||!IsWindowVisible(wnd)){
      if(!SetWindowPos(wnd,HWND_TOP,pt.x,pt.y,0,0,SWP_NOSIZE|SWP_NOACTIVATE|SWP_SHOWWINDOW)){note("court-surface-hidden");onDismiss();return;}
    }
 }
 if(!initial && (frame.width!=r.right||frame.height!=r.bottom)){
    if(!SetWindowPos(wnd,nullptr,0,0,r.right,r.bottom,SWP_NOZORDER|SWP_NOMOVE|SWP_NOACTIVATE)){note("resize-failed");onDismiss();return;}
    changed();
 }
 if(state.wait){
   Book v;
   bool crowned=false;
   if(shu::receive(gen,v,&crowned)){
      if(crowned&&shu::ceremonies::pendingEvent()){onDismiss();return;}
      state.receive(v,false);
      if(crowned)showScene(accession::make(v,false));
      changed();
   }
   // Most commits complete within one frame. Keep the existing pixels until
   // the result event, showing the normal busy state only on slower writes.
   else if(!initial&&frame.width==r.right&&frame.height==r.bottom&&GetTickCount64()-submittedAt<50)return;
 }
 if(!state.wait&&(state.mode==1||(state.mode==army::mode&&state.editor.review))&&state.estimateTicket&&shu::readEstimate(gen,state.estimateTicket,state.estimate)){
   state.estimateTicket=0;estimateDirty=true;changed(true);
 }
 const bool refresh=dirty;
 if(dirty&&!frame.present(wnd,r.right,r.bottom)){
   note("frame-failed");onDismiss();frame.drop();return;
 }
 if(initial){
   if(!readInt(&active)||readInt(&generation)!=gen)return;
   ShowWindow(wnd,SW_SHOWNOACTIVATE);
   if(!courtPopup&&GetForegroundWindow()==owner)SetFocus(wnd);
   RECT actual{};
   if(!IsWindowVisible(wnd)||!GetWindowRect(wnd,&actual)||!fullClient(pt,r.right,r.bottom,actual)){
     note("court-surface-hidden");onDismiss();return;
   }
   char report[180]{};
   std::snprintf(report,sizeof report,"court-display %s pos=%ld,%ld size=%ldx%ld dpi=%u",courtPopup?"popup":"child",pt.x,pt.y,r.right,r.bottom,GetDpiForWindow(owner));
   note(report);
   logOpening();note("paint-ok replacement");
 }
 if(dimensionsChanged){
    courtDisplay::close();
    courtDisplay::info(owner,wnd,courtPopup,r.right,r.bottom);
 }
 if(foreground)courtDisplay::feed(refresh,r.right,r.bottom,frame.exact?frame.storage:nullptr);
 else if(courtDisplay::running)courtDisplay::close();
 if(take){
   try{
     auto path=S(fileName);path.resize(path.find_last_of(L"\\"));path+=L"\\Screenshots";
     note(captureCourt(path,frame.storage,frame.width,frame.height)?"court-shot-ok":"court-shot-error");
   }catch(...){note("court-shot-error");}
 }
}
static DWORD WINAPI runCourt(void*){
 SetThreadDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
 shu::configure();shu::scenario::connect();
 if(!startup()){note("renderer-error");return 0;}
 note(typography::loaded?"court-font-gowun":"court-font-fallback");
 wake=CreateEventW(nullptr,FALSE,FALSE,nullptr);
 if(!wake){note("event-create-failed");return 0;}
 if(!connect()){CloseHandle(wake);wake=nullptr;return 0;}
 pulse();InterlockedExchange(&ready,1);note("events-ready");
 MSG m{};
 for(;;){
   MsgWaitForMultipleObjectsEx(1,&wake,readInt(&active)?16:150,QS_ALLINPUT,MWMO_INPUTAVAILABLE);
   // Bound each batch so a continuous input stream cannot starve present().
   for(int messages=0;messages<48&&PeekMessageW(&m,nullptr,0,0,PM_REMOVE);++messages){
      if(m.message==WM_QUIT){InterlockedExchange(&ready,0);idle={};frame.drop();return 0;}
      TranslateMessage(&m);DispatchMessageW(&m);
   }
   static LONG lastEpoch=0;
   const LONG epoch=readInt(&shu::warmEpoch);
   if(lastEpoch!=epoch){
      lastEpoch=epoch;idle={};
      if(!wnd&&frame.until)frame.drop();
   }
   pulse();sync();banner.update();
   static ULONGLONG sampledSave=0;auto stamp=GetTickCount64();if(stamp-sampledSave>=120){sampledSave=stamp;shu::saveLink::sample();if(courtVideo::retry.next)courtVideo::poll(stamp);}
   if(courtTiming::screen.live())courtTiming::screen.poll(!readInt(&active));
   if(!wnd&&!readInt(&active)&&readInt(&shu::warmSignal))warmWhenIdle();
   else if(idle.book)serviceWarm();
 }
}
extern "C" __declspec(dllexport) S14_U32 SAN14_ModInitV1(const S14_CoreAPI* api){
 static volatile LONG started{};
 if(InterlockedCompareExchange(&started,1,0)!=0)return 1;
 DWORD len=GetModuleFileNameW(nullptr,fileName,MAX_PATH);
 if(!len||len>=MAX_PATH)return 0;
 wchar_t* tail=wcsrchr(fileName,L'\\');
 if(!tail||_wcsicmp(tail+1,L"SAN14CE_KO.exe"))return 0;
 if(wcscpy_s(tail+1,MAX_PATH-(tail+1-fileName),L"SAN14Mods\\CourtView.log"))return 0;
 try{courtDiag::prepare(fileName);}catch(...){}
 note("court-init-v0988");
 if(!api||api->size<sizeof(S14_CoreAPI)||api->abi!=S14_ABI_V1||!api->resolved||
    api->resolved->size<sizeof(S14_Resolved)||api->resolved->abi!=S14_ABI_V1||
    api->resolved->layout_abi!=S14_LAYOUT_ABI_V1||api->resolved->image!=(S14_U8*)GetModuleHandleW(nullptr)){
    note("core-abi-error");courtDiag::reportOnly();return 0;
 }
 shu::api=api;shu::image=api->resolved->image;
 {
   auto path=S(fileName);path.resize(path.find_last_of(L'\\'));path+=L"\\ShuCourt\\Troops.ini";
   const int bad=commandLimit::loadCaps(path.c_str());
   note(bad?"troops-ini-invalid-defaults":"troops-ini-ready");
 }
 {
   auto dir=S(fileName);dir.resize(dir.find_last_of(L"\\"));dir+=L"\\ShuCourt\\Rules.ini";
   unsigned m=GetPrivateProfileIntW(L"Display",L"GameFrame",1,dir.c_str());
   courtDisplay::mode=m<=2?m:1;
   if(!courtDisplay::mode)note("court-frame-disabled");
   else{
     courtDisplay::installed=courtDisplay::attach(api,shu::image,api->resolved->image_size);
     note(courtDisplay::installed?"court-frame-ready":"court-frame-stock");
   }
 }
 note(shu::linkLoyalty()?"loyalty-ready":"loyalty-unsupported");
 note(rankAccess::install()?"rank-access-ready":"rank-access-original");
 note(rankHud::attach()?"rank-hud-ready":"rank-hud-stock");
 note(rankLabel::install()?"marquis-label-ready":"marquis-label-original");
 note(rankList::route()?"rank-filter-ready":"rank-filter-original");
 HANDLE th=CreateThread(nullptr,0,runCourt,nullptr,0,nullptr);
 if(!th){note("worker-error");courtDiag::reportOnly();return 0;}
 note(courtCommand::attach()?"command-base-ready":"command-base-original-retained");
 note(bureau::attach()?"bureau-effects-ready":"bureau-effects-unavailable");
 if(readInt(&headquarters::online))note(bureauCap::attach()?"bureau-limit-ready":"bureau-limit-stock");
 note(courtPriority::attach()?"office-priority-ready":"office-priority-incomplete");
 note(directory::attach()?"directory-ready":"directory-stock");
 note(courtIncome::attachPay()?"payroll-ready":"payroll-stock");
 note(courtIncome::attachOrders()?"council-orders-ready":"council-orders-stock");
 note(courtIncome::attachIntel()?"wei-intel-ready":"wei-intel-stock");
 note(wuEffects::attachAttack()?"command-attack-ready":"command-attack-stock");
 note(wuDefense::attach()?"wu-defense-ready":"wu-defense-unavailable");
 note(wuEffects::attachRecovery()?"wu-recovery-ready":"wu-recovery-unavailable");
 note(secretariat::attachPolicy()?"secretariat-policy-ready":"secretariat-policy-stock");
 note(hanAbsence::attach()?"han-absence-ready":"han-absence-stock");
 {
   auto rules=S(fileName);rules.resize(rules.find_last_of(L'\\'));rules+=L"\\ShuCourt\\Rules.ini";
   if(GetPrivateProfileIntW(L"Diagnostics",L"DisableCourtMovement",0,rules.c_str())==1)
     note("court-movement-disabled-for-test");
   else note(shuMarch::attach()?"shu-march-ready":"shu-march-stock");
 }
 note(secretariat::attachFood()?"secretariat-food-ready":"secretariat-food-stock");
 CloseHandle(th);courtDiag::launch();return 1;
}
BOOL WINAPI DllMain(HINSTANCE hi,DWORD why,LPVOID){
 if(why==DLL_PROCESS_ATTACH)instance=hi;return TRUE;
}

