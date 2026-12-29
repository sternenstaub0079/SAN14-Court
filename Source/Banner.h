#pragma once
// A separate nonactivating, click-through child. Do not take over the game input.
struct BannerView {
 HWND parent{},child{};Frame pixels{};Promotion event{};
 ULONGLONG visibleSince=0;
 void close(){
   if(child&&IsWindow(child)&&GetParent(child)==parent)DestroyWindow(child);
   child=parent=nullptr;pixels.drop();event={};visibleSince=0;
 }
 bool paint(HWND h,int clientW,int clientH){
   double scale=std::min(clientW/double(W),clientH/double(H));
   const int w=int(bannerW*scale),height=int(bannerH*scale);
   const int x=(clientW-w)/2,y=int(104*scale);
   if(!child){
     parent=h;
     child=CreateWindowExW(WS_EX_NOACTIVATE|WS_EX_LAYERED|WS_EX_TRANSPARENT,L"STATIC",L"",
       WS_DISABLED|WS_CHILD|WS_CLIPSIBLINGS,x,y,w,height,h,nullptr,instance,nullptr);
     if(!child)return false;
   }
   if(!SetWindowPos(child,HWND_TOP,x,y,w,height,SWP_NOACTIVATE)||!pixels.fit(w,height))return false;
   { Graphics g(pixels.dc);g.Clear(Color(0xFF09171D));g.ScaleTransform(float(w)/bannerW,float(height)/bannerH);
     drawPromotion(g,event);g.Flush(FlushIntentionSync); }
   SIZE size{w,height};POINT src{};
   if(!UpdateLayeredWindow(child,nullptr,nullptr,&size,pixels.dc,&src,0,nullptr,ULW_OPAQUE))return false;
   ShowWindow(child,SW_SHOWNOACTIVATE);return true;
 }
 int oldWidth=0,oldHeight=0;
 void update(){
   const auto now=GetTickCount64();
   if(child&&(now-visibleSince>=5000||!IsWindow(child)||!own(parent))){close();}
   if(!child&&!event.valid()&&!shu::takePromotion(event))return;
   HWND h=child?parent:GetForegroundWindow();
   if(!own(h)||IsIconic(h)||!IsWindowVisible(h))return;
   RECT rc{};if(!GetClientRect(h,&rc)||rc.right<640||rc.bottom<360)return;
   bool first=!child;
   if(first||oldWidth!=rc.right||oldHeight!=rc.bottom){
     if(!paint(h,rc.right,rc.bottom)){note("promotion-paint-failed");close();return;}
     oldWidth=rc.right;oldHeight=rc.bottom;
     if(first){visibleSince=now;note("promotion-paint-ok");}
   }
 }
};
static BannerView banner;
