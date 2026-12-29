#pragma once
#include "CourtReport.h"
namespace courtDiag {
// Window, clipboard and file access stay on this thread. No modal loop,
// focus theft or frame-by-frame polling on the game/overlay threads.
static HWND panel=nullptr,summaryBox=nullptr,detailsBox=nullptr,detailsButton=nullptr,copyButton=nullptr;
static HFONT font=nullptr;
static Text shown;
static bool expanded=false;
static int dpi=96;
static int px(int n){return MulDiv(n,dpi,96);}
static void layout(bool open){
 expanded=open;
 RECT r{0,0,px(608),px(open?466:153)};
 AdjustWindowRectEx(&r,WS_OVERLAPPED|WS_CAPTION|WS_SYSMENU,FALSE,WS_EX_TOOLWINDOW);
 SetWindowPos(panel,nullptr,0,0,r.right-r.left,r.bottom-r.top,SWP_NOMOVE|SWP_NOZORDER|SWP_NOACTIVATE);
 SetWindowTextW(detailsButton,open?L"접기":L"상세 정보");
 ShowWindow(detailsBox,open?SW_SHOWNOACTIVATE:SW_HIDE);
}
static bool copyReport(HWND window){
 const size_t bytes=(shown.size()+1)*sizeof(wchar_t);auto block=GlobalAlloc(GMEM_MOVEABLE,bytes);
 if(!block)return false;
 auto data=GlobalLock(block);if(!data){GlobalFree(block);return false;}
 memcpy(data,shown.c_str(),bytes);GlobalUnlock(block);
 bool sent=false;
 if(OpenClipboard(window)){
   sent=EmptyClipboard()&&SetClipboardData(CF_UNICODETEXT,block);CloseClipboard();
 }
 if(!sent)GlobalFree(block);
 return sent;
}
static LRESULT CALLBACK message(HWND w,UINT msg,WPARAM wp,LPARAM lp){
 if(msg==WM_CLOSE||(msg==WM_KEYDOWN&&wp==VK_ESCAPE)){ShowWindow(w,SW_HIDE);return 0;}
 if(msg==WM_COMMAND){
    switch(LOWORD(wp)){
     case 101:layout(!expanded);return 0;
     case 102:SetWindowTextW(copyButton,copyReport(w)?L"복사 완료":L"복사 재시도");return 0;
     case 103:ShowWindow(w,SW_HIDE);return 0;
    }
 }
 return DefWindowProcW(w,msg,wp,lp);
}
static bool create(){
 constexpr auto name=L"SAN14CourtDiagnostic0960";
 WNDCLASSW cl{};cl.hInstance=instance;cl.lpfnWndProc=message;cl.lpszClassName=name;
 cl.hCursor=LoadCursorW(nullptr,IDC_ARROW);cl.hbrBackground=GetSysColorBrush(COLOR_BTNFACE);
 if(!RegisterClassW(&cl)&&GetLastError()!=ERROR_CLASS_ALREADY_EXISTS)return false;
 panel=CreateWindowExW(WS_EX_TOOLWINDOW,name,L"삼국지14  ·  관제 진단 0.9.88",
     WS_OVERLAPPED|WS_CAPTION|WS_SYSMENU,CW_USEDEFAULT,CW_USEDEFAULT,620,220,nullptr,nullptr,instance,nullptr);
 if(!panel)return false;
 auto dc=GetDC(panel);if(dc){dpi=GetDeviceCaps(dc,LOGPIXELSY);ReleaseDC(panel,dc);}
 font=CreateFontW(-px(15),0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,L"맑은 고딕");
 auto child=[](const wchar_t* kind,const wchar_t* label,int id,int x,int y,int width,int height,DWORD style){
   HWND ctrl=CreateWindowExW(id==104?WS_EX_CLIENTEDGE:0,kind,label,WS_CHILD|WS_VISIBLE|style,
        px(x),px(y),px(width),px(height),panel,(HMENU)(INT_PTR)id,instance,nullptr);
   if(ctrl&&font)SendMessageW(ctrl,WM_SETFONT,(WPARAM)font,TRUE);
   return ctrl;
 };
 summaryBox=child(L"STATIC",L"",100,18,12,574,76,SS_NOPREFIX);
 detailsButton=child(L"BUTTON",L"상세 정보",101,18,100,116,34,WS_TABSTOP);
 copyButton=child(L"BUTTON",L"내용 복사",102,143,100,124,34,WS_TABSTOP);
 auto dismiss=child(L"BUTTON",L"확인",103,478,100,112,34,WS_TABSTOP);
 detailsBox=child(L"EDIT",L"",104,18,150,572,298,ES_MULTILINE|ES_READONLY|ES_AUTOVSCROLL|WS_VSCROLL|WS_TABSTOP);
 if(!summaryBox||!detailsButton||!copyButton||!dismiss||!detailsBox){
   DestroyWindow(panel);panel=nullptr;if(font){DeleteObject(font);font=nullptr;}return false;
 }
 return true;
}
static void display(const Report& report,bool requested){
 if(!panel&&!create())return;
 shown=report.body;
 const bool visible=IsWindowVisible(panel)!=FALSE;
 SetWindowTextW(summaryBox,report.title.c_str());SetWindowTextW(detailsBox,shown.c_str());
 SetWindowTextW(copyButton,L"내용 복사");
 layout(requested||report.highest==Urgent||(visible&&expanded));
 if(!visible||requested){
   RECT area{},bounds{};GetWindowRect(panel,&bounds);
   MONITORINFO mi{sizeof(mi)};auto mon=MonitorFromWindow(GetForegroundWindow(),MONITOR_DEFAULTTOPRIMARY);
   if(GetMonitorInfoW(mon,&mi)){
     area=mi.rcWork;
     int x=area.left+(area.right-area.left-(bounds.right-bounds.left))/2;
     int y=area.top+(area.bottom-area.top-px(500))/2;
     SetWindowPos(panel,HWND_TOP,x,y,0,0,SWP_NOSIZE|SWP_NOACTIVATE);
   }
   ShowWindow(panel,requested?SW_SHOW:SW_SHOWNOACTIVATE);
   if(requested)SetForegroundWindow(panel);
 }
}
static DWORD WINAPI worker(void*){
 try{
    Sleep(1600);checkPrevious();
    size_t reported=0;bool first=true;
    for(;;){
      const bool manualOpen=InterlockedExchange(&manual,0)!=0;
      auto r=build();
      const bool changed=r.total!=reported;
      if(changed||first||manualOpen){
        if(!write(r.body)){
           r.body+=L"\r\n보고서 저장 실패  ·  SAN14Mods 쓰기 권한과 남은 공간을 확인하세요.\r\n";
           if(!r.total)r.title=L"진단 보고서를 저장하지 못했습니다.\r\nSAN14Mods 쓰기 권한과 남은 공간을 확인하세요.";
           if(first&&!r.total)display(r,false);
        }
        if(changed||manualOpen)display(r,manualOpen);
        first=false;reported=r.total;
      }
      for(;;){
        auto wait=MsgWaitForMultipleObjects(1,&wakeup,FALSE,INFINITE,QS_ALLINPUT);
        if(wait==WAIT_OBJECT_0){Sleep(90);break;}
        if(wait!=WAIT_OBJECT_0+1)return 0;
        MSG m{};while(PeekMessageW(&m,nullptr,0,0,PM_REMOVE)){
          if(m.message==WM_QUIT)return 0;
          if(panel&&m.message==WM_KEYDOWN&&m.wParam==VK_ESCAPE){ShowWindow(panel,SW_HIDE);continue;}
          if(!panel||!IsDialogMessageW(panel,&m)){TranslateMessage(&m);DispatchMessageW(&m);}
        }
      }
    }
 }catch(...){observe("diagnosis-worker-error");reportOnly();return 0;}
}
static void launch(){
 HANDLE th=wakeup?CreateThread(nullptr,0,worker,nullptr,0,nullptr):nullptr;
 if(th)CloseHandle(th);else{observe("diagnosis-worker-error");reportOnly();}
}
}
static void requestDiagnostics(){
 InterlockedExchange(&courtDiag::manual,1);
 if(courtDiag::wakeup)SetEvent(courtDiag::wakeup);
}
