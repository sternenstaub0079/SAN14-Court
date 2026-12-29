#include <intrin.h>
#include "board.h"
#include "Scale.h"
#include "Promotion.h"
#ifdef PREVIEW
#include <cassert>
#include <cstdio>
#undef assert
#define assert(x) do { if(!(x)){ FILE* f=nullptr;_wfopen_s(&f,L"verify-failed.txt",L"wb");if(f){fprintf(f,"line %d : %s",__LINE__,#x);fclose(f);}ExitProcess(6);} }while(0)
#endif
using namespace court;
static Model state;
static Bitmap* rendered=nullptr;
static bool dirty=true;
alignas(16) static unsigned surfacePixels[W*H]{};
static bool canReuse=false;
static bool departmentChanged=false,armyScrolled=false;
static int lastHover=-1,lastOffset=0,lastSort=-1;
#include "BoardLayers.h"
#include "CourtWarm.h"
static RectI patches[20]{};
static int patchCount=0;
static constexpr unsigned courtMargin(bool shu){return shu?0xFF090D0Cu:0x01000000u;}
static bool scaleBoard(BoardScaler& sc,void* out,int w,int h,RectI dest,RectI update,bool shu=false){
 const unsigned dim=courtMargin(shu);
 if(!patchCount||(update.w==W&&update.h==H)||sc.prior.x!=dest.x||sc.prior.y!=dest.y||sc.prior.w!=dest.w||sc.prior.h!=dest.h)
    return sc.blit(surfacePixels,out,w,h,dest,update,dim);
 for(int i=0;i<patchCount;++i)if(!sc.blit(surfacePixels,out,w,h,dest,patches[i],dim))return false;
 return true;
}
// Compute the union in client pixels, including the scaler's filter taps.
static RECT updateBounds(RectI canvas,int w,int h,RectI update){
   if(update.w==W&&update.h==H)return RECT{0,0,w,h};
   int l=W,r=0,t=H,b=0;
   for(int k=0;k<std::max(1,patchCount);++k){
      auto z=patchCount?patches[k]:update;
      l=std::min(l,z.x);r=std::max(r,z.x+z.w);
      t=std::min(t,z.y);b=std::max(b,z.y+z.h);
   }
   return RECT{std::max(0,canvas.x+(l-1)*canvas.w/W-1),std::max(0,canvas.y+(t-1)*canvas.h/H-1),
               std::min(w,canvas.x+(r+1)*canvas.w/W+2),std::min(h,canvas.y+(b+1)*canvas.h/H+2)};
}
// Prepare a prospective picker while the left button is held. Never mutate
// the live model or display this until release on the same card. Keep a single
// private surface, discarded on capture loss, resize, model changes or close.
struct PressPreview {
 std::vector<unsigned> pixels;
 int card=-1,seat=0,group=-1,preparedMode=0,scroll=0;
 bool accepted=false;
 void cancel(){card=-1;accepted=false;}
 void drop(){cancel();std::vector<unsigned>().swap(pixels);}
 bool prepare(int item){
   cancel();
   if(state.b.readOnly||state.mode||state.wait)return false;
   const bool chief=state.shuUI()&&state.tab()==5&&!state.pending()&&
        (item==HanChoose||(item==Automatic&&!state.b.hasHead()));
   if(!chief&&(item<Post||item>=Post+state.count()))return false;
   Model trial=state;
   if(trial.press(item)||trial.mode!=(chief?5:1))return false;
   trial.hover=-1;
   pixels.resize(W*H);
   Bitmap tmp(W,H,4*W,PixelFormat32bppPARGB,(BYTE*)pixels.data());
   if(tmp.GetLastStatus()!=Ok)return false;
   // Restore the frame and draw only the visible rim and dialog.
   memcpy(pixels.data(),layers::paper.pixels.data(),sizeof surfacePixels);
    if(trial.shuList()&&!layers::inkActive){
       const auto& sheet=layers::rosterPaper;
       for(int j=0;j<sheet.h;++j)
          memcpy(pixels.data()+(j+sheet.y)*W+sheet.x,sheet.pixels.data()+j*sheet.w,sheet.w*4);
    }
   Graphics g(&tmp);Paint p(g);
   if(!chief){
      const auto& d=layers::picker;
      for(int j=0;j<d.h;++j)memcpy(pixels.data()+(d.y+j)*W+d.x,d.pixels.data()+j*d.w,d.w*4);
      p.masked=g.ExcludeClip(Rect(d.x,d.y,d.w,d.h))==Ok;
   }
   p.draw(trial,-2,false,true);
   if(g.GetLastStatus()!=Ok)return false;
   group=trial.group;seat=trial.seat();card=item;preparedMode=trial.mode;scroll=trial.offset;
   return true;
 }
 bool matches(int item)const{
   return item==card&&card>=0&&state.mode==preparedMode&&state.group==group&&state.seat()==seat&&state.offset==scroll;
 }
} staged;
static bool estimateDirty=false,editorMotion=false;
static int editorScroll=-1;
static RectI compose(){
 if(layers::theme(state)){canReuse=false;staged.cancel();layers::resetArmy();}
 const bool estimateChanged=estimateDirty;estimateDirty=false;
 patchCount=0;
 const bool motion=editorMotion;editorMotion=false;
 const int pane=editorScroll;editorScroll=-1;
 if(state.mode==army::mode){
    canReuse=false;
    const auto& e=state.editor;
    const int before=lastHover;lastHover=state.hover;
    if(pane>=0&&!e.review&&!e.discard&&before==state.hover){
       Graphics g(rendered);Paint painter(g);painter.selectCourtColor(e.draft);
       auto area=army::row(pane!=0,0);area.h*=army::rows;
       // Keep the two-pixel gutter transparent, just as in a full pass.
       g.SetClip(Rect(area.x,area.y,area.w,area.h));
       for(int j=0;j<army::rows;++j)painter.armyRow(state,pane,j);
       g.ResetClip();painter.armyBar(state,pane);
       patches[patchCount++]=area;patches[patchCount++]=army::track(pane,false);
       return area;
    }
    auto rowOf=[](int id){
       for(int start:{army::Select,army::Mark,army::Pick})if(id>=start&&id<start+army::rows)
          return (start==army::Select?0:army::rows)+id-start;
       return -1;
    };
    if(motion&&!e.review&&!e.discard&&(before==-1||rowOf(before)>=0)&&(state.hover==-1||rowOf(state.hover)>=0)){
       Graphics g(rendered);Paint painter(g);painter.selectCourtColor(e.draft);
       for(int v:{before,state.hover}){
          int j=rowOf(v);if(j<0)continue;
          bool side=j>=army::rows;j%=army::rows;
          auto area=army::row(side,j);
          if(patchCount&&patches[0].x==area.x&&patches[0].y==area.y)continue;
          g.SetClip(Rect(area.x,area.y,area.w,area.h));
          painter.armyRow(state,side,j);patches[patchCount++]=area;
       }
       if(patchCount)return patches[0];
    }
    render(*rendered,state);return {0,0,W,H};
 }
 if(state.mode==accession::mode){
    canReuse=false;render(*rendered,state);return {0,0,W,H};
 }
 static bool wasHint=false;
 static bool wasForces=false;
 const bool showing=state.forceMenu;
 if(showing&&wasForces&&canReuse){
    Graphics g(rendered);Paint painter(g);
    painter.selectCourtColor(state.b);painter.forceList(state);
    lastHover=state.hover;lastOffset=state.offset;return state.forcePanel();
 }
 if(wasForces||showing)canReuse=false;
 wasForces=showing;
 const bool hint=state.rankVisible();
 if(wasHint||hint)canReuse=false;
 wasHint=hint;
 const int before=lastHover,delta=state.offset-lastOffset;
 static int lastPerson=0,lastFilter=-1,lastSeat=-1;
 const int filter=state.onlyIdle?1:state.onlyDual?2:0;
 const bool sameList=lastFilter==filter&&lastSeat==state.seat();
 const bool sameSort=lastSort==state.sortKey()&&sameList;
 const bool wasName=lastSort==NameCol||lastSort==CandidateColumns;
 const int previous=lastPerson;
 lastPerson=state.mode==1?state.req.person:0;
 lastFilter=filter;lastSeat=state.mode==1?state.seat():-1;
 lastHover=state.hover;lastOffset=state.offset;lastSort=state.sortKey();
 static int page=-1;
 const int now=state.military()?state.armyPage(state.index):-1;
 const bool switching=departmentChanged;
 // The Shu table has no right column. Switching to or from it changes the
 // whole background, including the top and bottom ends of the former divider.
 static bool wasRoster=false;
 if(wasRoster!=state.shuList())canReuse=false;
 wasRoster=state.shuList();
 departmentChanged=false;
 const bool moved=switching||armyScrolled||page!=now;
 armyScrolled=false;
 if(!canReuse||switching||!state.military()||state.mode||state.wait)layers::resetArmy();
 const bool partial=canReuse&&!moved;page=now;
 // The press preview is no longer used once the chooser opens. Reuse
 // its surface for the first page of each name order, within this list only.
 static unsigned namePages=0;
 auto onName=[](int h){return h==-1||h==SortHeader+NameCol;};
 const bool namePage=!estimateChanged&&partial&&state.mode==1&&sameList&&wasName&&state.sortColumn==NameCol&&
   previous==state.req.person&&!delta&&!state.offset&&onName(before)&&onName(state.hover)&&
   !staged.accepted&&staged.pixels.size()==W*H;
 if(!namePage)namePages=0;
 if(namePage&&!sameSort){
    constexpr auto top=candidate(0);
    constexpr int height=top.h*candidateRows,area=top.w*height;
    static_assert(2*area<=W*H);
    const int desc=state.nameDescending?1:0;
    if(!(namePages&(1u<<(1-desc)))){
       for(int y=0;y<height;y++)memcpy(staged.pixels.data()+(1-desc)*area+y*top.w,
          surfacePixels+(top.y+y)*W+top.x,top.w*sizeof(unsigned));
       namePages|=1u<<(1-desc);
    }
    const RectI bar{129,44,1182,139};
    layers::picker.restoreArea(bar);
    {
       Graphics g(rendered);g.SetClip(Rect(bar.x,bar.y,bar.w,bar.h));
       Paint painter(g);painter.headerOnly=true;painter.draw(state,-2,true);
    }
    patches[patchCount++]=bar;
    if(namePages&(1u<<desc)){
       for(int y=0;y<height;y++)memcpy(surfacePixels+(top.y+y)*W+top.x,
          staged.pixels.data()+desc*area+y*top.w,top.w*sizeof(unsigned));
    }else{
       Graphics g(rendered);Paint painter(g);
       painter.dialogInk=true;painter.selectCourtColor(state.b);
       painter.drawCandidates(state);
    }
    patches[patchCount++]={top.x,top.y,top.w,height};
    return {125,40,1190,728};
 }
 if(staged.accepted){
   staged.cancel();
   const bool picker=state.mode==1&&!state.offset&&!state.onlyDual&&!state.onlyIdle&&state.sortColumn==FitCol&&!state.req.person;
   if((picker||state.shuChief())&&state.mode==staged.preparedMode&&state.hover==-1&&
      state.offset==staged.scroll&&state.group==staged.group&&state.seat()==staged.seat){
      memcpy(surfacePixels,staged.pixels.data(),sizeof surfacePixels);
      canReuse=true;return {0,0,W,H};
   }
 }
 // Reusing only visual state is safe between navigation events. Initial
 // layout, model updates, modal changes and resizes all reset canReuse.
 auto topButton=[](int v){return v==Automatic||v==ReleaseTab||v==ReleaseAll||v==Records||v==Back;};
 auto bottomButton=[](int v){return v==army::Enter||v==Diagnostics||(v>=Release&&v<=Undo);};
 auto buttonOrEmpty=[&](int v){return v==-1||topButton(v)||bottomButton(v);};
 if(partial&&!state.mode&&!state.wait&&before!=state.hover&&buttonOrEmpty(before)&&buttonOrEmpty(state.hover)){
    auto strip=[&](RectI area,bool top){
       layers::paper.restoreArea(area);
       Graphics g(rendered);g.SetClip(Rect(area.x,area.y,area.w,area.h));
       Paint painter(g);painter.selectCourtColor(state.b);
       if(top)painter.glassButtons(state);else painter.glassFooter(state);
       patches[patchCount++]=area;
    };
    if(topButton(before)||topButton(state.hover))strip(topActions,true);
    if(bottomButton(before)||bottomButton(state.hover))strip({440,718,972,68},false);
    return patches[0];
 }
 auto tabHit=[](int i){return i>=Tab&&i<Tab+7;};
 auto navHit=[&](int i){return i==-1||tabHit(i)||(i>=Post&&i<Post+maxCards)||i==ScrollBar||i==151||i==152;};
 if(canReuse&&!state.mode&&!state.wait&&navHit(before)&&navHit(state.hover)){
   if(moved&&!state.pending()){
      if(switching||tabHit(before)||tabHit(state.hover)){
         layers::paintTabs(state);patches[patchCount++]=layers::tabsArea;
      }
      if(switching){
         // Only the middle action changes availability with the selected tab.
         const auto ib=state.inkButton(1);const RectI middle{ib.x-1,14,ib.w+3,62};
         layers::paper.restoreArea(middle);
         Graphics g(rendered);g.SetClip(Rect(middle.x,middle.y,middle.w,middle.h));
         Paint p(g);p.selectCourtColor(state.b);p.glassButtons(state);patches[patchCount++]=middle;
      }
      layers::navigate(state);
      patches[patchCount++]=layers::bodyArea;
      patches[patchCount++]=layers::actionsArea;
      return switching?RectI{35,14,1380,791}:RectI{35,89,1380,716};
   }
   if(!moved&&(before==-1||tabHit(before))&&(state.hover==-1||tabHit(state.hover))&&
      (tabHit(before)||tabHit(state.hover))){
      layers::paintTabs(state);return layers::tabsArea;
   }
 }
 canReuse=true;
 // The chooser stays opaque while moving within its roster. Repaint only affected rows.
 if(partial&&state.shuChief()){
    auto rowID=[](int id){return id==-1||(id>=HanSelect&&id<HanSelect+headCount(0));};
    Graphics g(rendered);Paint p(g);p.dialogInk=true;p.selectCourtColor(state.b);
    if(!delta&&rowID(before)&&rowID(state.hover)&&before!=state.hover){
       for(int id:{before,state.hover}){
          if(id<HanSelect)continue;
          const int j=state.roll.place[id-HanSelect]-state.offset;
          if(j<0||j>=shuRoster::rows)continue;
          auto r=shuRoster::lineBox(j);
          patches[patchCount++]={388,r.y,994,r.h};
       }
       if(patchCount){p.shuTable(state,before);return patches[0];}
    }
    p.shuTable(state);return shuRoster::panel;
 }
 auto cardHit=[](int a){return a==-1||a==HanChoose||(a>=Post&&a<Post+state.count());};
 if(partial&&state.mode==1&&sameSort){
   const bool selection=previous!=state.req.person;
   auto head=[](int h){return h==OnlyDual||h==OnlyIdle||h==AllPeople||(h>=SortHeader&&h<SortHeader+CandidateColumns);};
   auto foot=[](int h){return h==Release||h==Apply||h==Cancel;};
   const bool topChanged=selection||head(before)||head(state.hover);
   auto row=[](int h){return h>=Choose&&h<Choose+candidateRows;};
   const bool bottomChanged=selection||estimateChanged||foot(before)||foot(state.hover)||
             (state.tab()==5&&!state.req.person&&(row(before)||row(state.hover)));
   // The page underneath remains frozen while a candidate is provisional.
   // Restore the opaque strips before repainting antialiased button edges.
   auto controls=[&](RectI r,bool header){
      layers::picker.restoreArea(r);
      Graphics g(rendered);g.SetClip(Rect(r.x,r.y,r.w,r.h));
      Paint p(g);p.headerOnly=header;p.footerOnly=!header;
      p.draw(state,-2,true);patches[patchCount++]=r;
   };
   if(topChanged){
      if(head(before)||head(state.hover))controls({129,44,1182,139},true);
      else controls({691,99,598,34},true);  // command limit
   }
   if(bottomChanged)controls({129,672,1182,92},false);
   RectI top=candidate(0);
   // Retain overlapping physical rows on small scrolls. Never blit a stale selection.
   if(delta&&std::abs(delta)<candidateRows){
     int from=top.y+std::max(0,delta)*top.h,to=top.y+std::max(0,-delta)*top.h;
     int count=(candidateRows-std::abs(delta))*top.h;
     for(int i=0;i<count;++i){
       int j=delta>0?i:count-1-i;
       memcpy(surfacePixels+(to+j)*W+top.x,surfacePixels+(from+j)*W+top.x,4*top.w);
     }
   }
   Graphics g(rendered);Paint draw(g);draw.oldSelection=previous;
   draw.patchCandidates(state,before,delta);
   if(delta){
      patches[patchCount++]={140,183,1160,487};
      if(!bottomChanged)patches[patchCount++]={144,680,194,42};
      return {125,40,1190,728};
   }
   if(before==ScrollBar||state.hover==ScrollBar)patches[patchCount++]={1263,182,34,487};
   for(int i=0;i<candidateRows&&state.offset+i<int(state.pool.size());++i){
      const auto id=state.pool[state.offset+i];
      if(before==Choose+i||state.hover==Choose+i||(selection&&(id==previous||id==state.req.person)))
         patches[patchCount++]=candidate(i);
   }
   return {125,40,1190,728};
 }
 if(partial&&state.mode==1){
    layers::picker.restoreArea(Paint::chooserInner);
    Graphics g(rendered);Paint draw(g);draw.draw(state,-2,true);
    return {125,40,1190,728};
 }
 if(partial&&!state.mode&&(cardHit(before)||tabHit(before))&&(cardHit(state.hover)||tabHit(state.hover))){
    const bool crossed=tabHit(before)||tabHit(state.hover);
    if(crossed)layers::paintTabs(state);
    if(state.shuList()){
       Graphics g(rendered);Paint draw(g);draw.selectCourtColor(state.b);
       draw.shuTable(state,before);
       if(crossed)patches[patchCount++]=layers::tabsArea;
       for(int item:{before,state.hover,Post+state.index}){
          int id=item-Post;if(!state.roll.visible(id))continue;
          auto area=state.cardRect(id);
          bool found=false;
          for(int q=0;q<patchCount;q++)if(patches[q].y==area.y)found=true;
          if(!found)patches[patchCount++]={388,area.y,994,area.h};
       }
       if(!patchCount)return {0,0,W,H};
       return patches[0];
    }
    const RectI detail{1052,164,365,527};
    layers::paper.restoreArea(detail);
    patches[patchCount++]=detail;
    if(state.gradeRail()){
       const RectI area{40,222,state.b.isHan()?62:state.secretariat()?84:94,460};
       layers::tree.restoreArea(area);patches[patchCount++]=area;
    }
    if((before==HanChoose||state.hover==HanChoose)&&state.tab()==5){
       RectI area{hanLeader.x-2,hanLeader.y-2,hanLeader.w+4,hanLeader.h+4};
       layers::tree.restoreArea(area);patches[patchCount++]=area;
    }
    // The selected seat returns to its normal color as the pointer
    // enters a different box. Restore all changed pixels before blending.
    for(int item:{before,state.hover,Post+state.index})if(item>=Post&&item<Post+state.count()){
       const auto r=state.cardRect(item-Post);if(!r.w)continue;
       RectI area{r.x-2,r.y-2,r.w+4,r.h+4};
       bool duplicate=false;
       for(int i=1;i<patchCount;i++)if(patches[i].x==area.x&&patches[i].y==area.y)duplicate=true;
       if(duplicate)continue;
       if(state.military())layers::paper.restoreArea(area);else layers::tree.restoreArea(area);
       patches[patchCount++]=area;
    }
    Graphics g(rendered);Paint draw(g);draw.draw(state,before);
    if(crossed){
       patches[patchCount++]=layers::tabsArea;
       return {36,89,1381,606};
    }
    return {38,164,1379,531};
 }
 layers::renderBoard(state);return {0,0,W,H};
}
static HWND wnd=nullptr,owner=nullptr;
static bool courtPopup=false;
static unsigned courtMoves=0,courtClicks=0,courtWheels=0;
static bool fullClient(POINT pt,int width,int height,RECT m){
 return abs(pt.x-m.left)<=2&&abs(pt.y-m.top)<=2&&abs(pt.x+width-m.right)<=2&&abs(pt.y+height-m.bottom)<=2;
}
static bool captureCourt(const S& dir,void* bits,int width,int height){
 if(!bits||width<=0||height<=0)return false;
 if(!CreateDirectoryW(dir.c_str(),nullptr)&&GetLastError()!=ERROR_ALREADY_EXISTS)return false;
 SYSTEMTIME t{};GetLocalTime(&t);wchar_t name[100]{};
 swprintf_s(name,L"\\Court-%04d%02d%02d-%02d%02d%02d-%03d.png",t.wYear,t.wMonth,t.wDay,t.wHour,t.wMinute,t.wSecond,t.wMilliseconds);
 CLSID id={0x557cf406,0x1a04,0x11d3,{0x9a,0x73,0x00,0x00,0xf8,0x1e,0xf3,0x2e}};
 Bitmap shot(width,height,width*4,PixelFormat32bppRGB,(BYTE*)bits);
 auto path=dir+name;
 return shot.GetLastStatus()==Ok&&GetFileAttributesW(path.c_str())==INVALID_FILE_ATTRIBUTES&&shot.Save(path.c_str(),&id)==Ok;
}
static HINSTANCE instance;
static RectI canvas{0,0,W,H};
static RectI courtCanvas(int a,int b,bool shu,bool preview){
 if(shu){
    // Use one exact 16:9 rectangle for drawing and input, including ultrawide displays.
    const int unit=std::min(a/16,b/9);
    if(unit<1)return {0,0,1,1};
    return {(a-unit*16)/2,(b-unit*9)/2,unit*16,unit*9};
 }
 const double scale=(std::min)(a/double(W),b/double(H))*(preview?1.0:0.9);
 const int width=(std::max)(1,int(W*scale)),height=(std::max)(1,int(H*scale));
 return {(a-width)/2,(b-height)/2,width,height};
}
static int down=-1,dragGrip=-1;
static bool trackingLeave=false;
static int modelY(LPARAM l){return ((short)HIWORD(l)-canvas.y)*H/canvas.h;}
static void changed(bool motion=false,bool onlyHover=false,int pane=-1){
 editorScroll=(!dirty||editorScroll==pane)?pane:-1;
 editorMotion=onlyHover&&state.mode==army::mode&&(!dirty||editorMotion);
 if(!motion){staged.cancel();canReuse=false;departmentChanged=armyScrolled=false;}
 dirty=true;
#ifdef PREVIEW
 if(wnd)InvalidateRect(wnd,nullptr,FALSE);
#endif
}
static void fitCourt(int w,int h){
#ifdef PREVIEW
 constexpr bool preview=true;
#else
 constexpr bool preview=false;
#endif
 const auto dest=courtCanvas(w,h,state.shuUI(),preview);
 if(canvas.x!=dest.x||canvas.y!=dest.y||canvas.w!=dest.w||canvas.h!=dest.h){
    canvas=dest;changed();
 }
}
static void scrolled(){
 if(state.mode==army::mode){changed(true,false,state.editor.side);return;}
 if(state.armyScroll())armyScrolled=true;
 changed(true);
}
static int target(LPARAM xy) {
 const int x=(short)LOWORD(xy),y=(short)HIWORD(xy);
 if(!canvas.has(x,y))return -1;
 return state.hit((x-canvas.x)*W/canvas.w,(y-canvas.y)*H/canvas.h);
}
#ifdef PREVIEW
static unsigned previewDismissals=0;
static void onDismiss(){if(wnd)DestroyWindow(wnd);else ++previewDismissals;}
static void note(const char*){}
#else
static void onDismiss();
static void note(const char*);
#endif
#ifdef PREVIEW
#include "Demo.h"
#include "ShuRosterDemo.h"
static Promotion previewMessage{};
static void previewRender(){
 canReuse=false;compose();
 if(previewMessage.valid()){
   Graphics g(rendered);g.TranslateTransform((W-bannerW)/2,104);drawPromotion(g,previewMessage);
 }
}
#else
static void queueEstimate();
static void submit();
static void refreshRecordList();
static void requestDiagnostics();
#endif
static void actOn(int item){
 if(state.mode==accession::mode){
    if(item!=accession::advance&&item!=Back)return;
    if(item==accession::advance&&state.ceremony.step<2){
       ++state.ceremony.step;changed();return;
    }
    const bool foreign=state.ceremony.detached||state.ceremony.ai;
#ifdef PREVIEW
    const bool ask=!state.ceremony.country&&state.ceremony.ruler==state.b.ruler;
#endif
    state.mode=0;state.hover=-1;state.ceremony={};
    if(foreign){onDismiss();return;}
#ifdef PREVIEW
    if(ask)state.chooseAfter();
#endif
    changed();return;
 }
 if(state.wait)return;
 if(item==Diagnostics&&!state.mode){
#ifndef PREVIEW
   requestDiagnostics();
#endif
   return;
 }
#ifdef PREVIEW
 const int oldTier=state.b.tier;
 const bool promote=(item==TestRank&&!state.mode)||(item==Yes&&state.mode==3&&state.req.event==1);
#endif
 const bool armyArrow=(item==151||item==152)&&state.armyScroll();
 const bool nav=canReuse&&!state.mode&&item>=Tab&&item<Tab+7&&!state.pending();
 const bool inPicker=state.mode==1;
 const int wasPerson=state.req.person;
 if(state.press(item)){onDismiss();return;}
 if(state.mode==1&&state.req.person&&state.req.person!=wasPerson){
    state.estimate={};state.estimateTicket=0;
#ifdef PREVIEW
    // Standalone sample only. Gameplay uses the engine calculation on the strategy thread.
    Book after=state.b;
    if(change(after,state.req)){
       auto value=[&](int id){
         auto* a=state.b.get(id);auto* b=after.get(id);
         if(!a||!b)return -1;
         const int steps=loyalty::effective(state.b,*a)-loyalty::effective(after,*b);
         return loyalty::adjusted(a->loyal,headquarters::forecastDelta(state.b,steps*2),false);
       };
       state.estimate={value(state.req.person),value(state.req.incumbent)};
    }
#else
    queueEstimate();
#endif
 }
 if(state.mode==army::mode&&state.editor.review&&item==army::Review){
#ifdef PREVIEW
    auto& q=state.estimate.quote;
    for(auto& d:state.editor.changes){
       auto a=state.b.get(d.id);auto z=state.editor.draft.get(d.id);
       int steps=loyalty::effective(state.b,*a)-loyalty::effective(state.editor.draft,*z);
       if(steps)q.add(d.id,loyalty::adjusted(a->loyal,headquarters::forecastDelta(state.b,steps*2),false));
    }
    q.seal();
#else
    queueEstimate();
#endif
 }
 const bool accept=staged.matches(item);
#ifndef PREVIEW
 if(item==Records&&state.mode==2)refreshRecordList();
#endif
 if(state.wait)submit();
#ifdef PREVIEW
 if(wnd&&promote&&state.b.tier>oldTier&&item==Yes&&state.b.crown){
   previewMessage={};state.present(accession::make(state.b,false));
 }else if(wnd&&promote&&state.b.tier>oldTier){
   previewMessage={state.b.ruler,oldTier,state.b.tier,state.b.cities};
   SetTimer(wnd,300,5000,nullptr);
 }else if(wnd&&previewMessage.valid()){
   KillTimer(wnd,300);previewMessage={};
 }
#endif
 state.hover=-1;
 if(nav&&!state.mode&&!state.wait){departmentChanged=true;changed(true);}
 else if(armyArrow)scrolled();
 else changed(inPicker&&state.mode==1);
 staged.accepted=accept;
}
#ifdef PREVIEW
static bool showPreview(HWND h,HDC dc){
   static BoardScaler previewScale;
   static std::vector<unsigned> bits;
   RECT r{};if(!GetClientRect(h,&r)||r.right<1||r.bottom<1||r.right>8192||r.bottom>8192)return false;
   fitCourt(r.right,r.bottom);
   const size_t n=size_t(r.right)*r.bottom;
   if(n!=bits.size()){
     try{bits.resize(n);}catch(...){return false;}
     dirty=true;canReuse=false;
   }
   if(dirty){
      RectI patch{0,0,W,H};
      if(previewMessage.valid()){previewRender();canReuse=false;}else patch=compose();
      if(!scaleBoard(previewScale,bits.data(),r.right,r.bottom,canvas,patch,state.shuUI()))return false;
      dirty=false;
   }
   BITMAPINFO bi{};auto& d=bi.bmiHeader;d.biSize=sizeof(d);d.biWidth=r.right;d.biHeight=-r.bottom;
   d.biPlanes=1;d.biBitCount=32;d.biCompression=BI_RGB;
   return SetDIBitsToDevice(dc,0,0,r.right,r.bottom,0,0,0,r.bottom,bits.data(),&bi,DIB_RGB_COLORS)!=0;
}
#endif
static LRESULT CALLBACK proc(HWND h,UINT msg,WPARAM w,LPARAM l){
 switch(msg){
 case WM_MOUSEACTIVATE:if(courtPopup)return MA_NOACTIVATE;return DefWindowProcW(h,msg,w,l);
#ifdef PREVIEW
 case WM_TIMER:if(w==300){KillTimer(h,300);previewMessage={};changed();}return 0;
#endif
 case WM_CLOSE:if(!state.wait)onDismiss();return 0;
 case WM_ERASEBKGND:return 1;
 case WM_SIZE:{
   int a=LOWORD(l),b=HIWORD(l);
   if(a==0||b==0)return 0;
   fitCourt(a,b);changed();return 0;}
 case WM_PAINT:{
    PAINTSTRUCT ps{}; HDC dc=BeginPaint(h,&ps);
#ifdef PREVIEW
    if(rendered&&!showPreview(h,dc)){
      if(dirty){previewRender();dirty=false;}
      Graphics g(dc);g.Clear(Color(0xFF07151C));
      g.SetInterpolationMode(InterpolationModeHighQualityBilinear);
      g.SetPixelOffsetMode(PixelOffsetModeHalf);
      auto status=g.DrawImage(rendered,Rect(canvas.x,canvas.y,canvas.w,canvas.h),0,0,W,H,UnitPixel);
      static bool logged=false;
      if(!logged&&status==Ok){note("paint-ok");logged=true;}
    }
#endif
    EndPaint(h,&ps);return 0;}
 case WM_MOUSEWHEEL:{
   ++courtWheels;
   if(state.shuUI()){
      POINT where{(short)LOWORD(l),(short)HIWORD(l)};
      if(ScreenToClient(h,&where)&&!canvas.has(where.x,where.y))return 0;
   }
   if(state.mode==army::mode){
      POINT p{(short)LOWORD(l),(short)HIWORD(l)};ScreenToClient(h,&p);
      int side=state.editor.review||((p.x-canvas.x)*W>=565*canvas.w);
      if(state.editor.wheel(side,GET_WHEEL_DELTA_WPARAM(w))){down=-1;scrolled();}
      return 0;
   }
   if(state.rankVisible()&&(state.hover==RankBody||state.hover==King||state.hover==RankHelp))return 0;
   if(state.wheel(GET_WHEEL_DELTA_WPARAM(w))){down=-1;scrolled();}
   return 0;
 }
 case WM_MOUSELEAVE:
    trackingLeave=false;
    if(state.hover!=-1){state.hover=-1;changed(true);}return 0;
 case WM_MOUSEMOVE:{
    ++courtMoves;
    if(!trackingLeave){
       TRACKMOUSEEVENT track{sizeof(TRACKMOUSEEVENT),TME_LEAVE,h,0};trackingLeave=TrackMouseEvent(&track)!=FALSE;
    }
    if(dragGrip>=0&&GetCapture()==h){
      if(state.mode==army::mode?state.editor.drag(modelY(l),dragGrip):state.dragTo(modelY(l),dragGrip))scrolled();
      SetCursor(LoadCursorW(nullptr,IDC_HAND));return 0;
    }
    int a=target(l);
    if(state.hover!=a){
       const int prev=state.hover;
       const bool samePanel=state.canName()&&state.rankVisible()&&
          ((prev==RankHelp&&a==RankBody)||(prev==RankBody&&a==RankHelp));
       state.hover=a;
       if(!samePanel)changed(true,true);
    }
    SetCursor(LoadCursorW(nullptr,a==-1||a==RankBody||a==ForceDismiss?IDC_ARROW:IDC_HAND));return 0;}
 case WM_LBUTTONDOWN:{
    if(!courtPopup&&GetFocus()!=h)SetFocus(h);down=target(l);SetCapture(h);dragGrip=-1;
    try{staged.prepare(down);}catch(...){staged.drop();}
    if(state.mode==army::mode&&(down==army::LeftBar||down==army::RightBar)){
      auto& e=state.editor;e.side=down==army::RightBar;
      int y=modelY(l);auto r=e.knob(e.side);
      dragGrip=(y>=r.y&&y<r.y+r.h)?y-r.y:r.h/2;
      if((y<r.y||y>=r.y+r.h)&&e.drag(y,dragGrip))scrolled();
      down=-1;
   }
   if(down==ScrollBar){
      int y=modelY(l);auto r=state.thumb();
      dragGrip=(y>=r.y&&y<r.y+r.h)?y-r.y:r.h/2;
      if((y<r.y||y>=r.y+r.h)&&state.dragTo(y,dragGrip))scrolled();
      down=-1;
    }
    return 0;
 }
 case WM_LBUTTONUP:{
   ++courtClicks;
   int hit=target(l),press=down;down=-1;
   if(dragGrip>=0&&state.mode==army::mode&&state.editor.drag(modelY(l),dragGrip))scrolled();
   if(dragGrip>=0&&state.scrollable()&&state.dragTo(modelY(l),dragGrip))scrolled();
   dragGrip=-1;if(GetCapture()==h)ReleaseCapture();
   if(press==hit&&hit!=-1&&hit!=RankBody){if(hit==Back)note("back-button");actOn(hit);}else staged.cancel();return 0;}
 case WM_CAPTURECHANGED:if(down!=-1)staged.cancel();down=dragGrip=-1;return 0;
 case WM_RBUTTONUP:
   ++courtClicks;
   // Close the main board in one click, without committing a pending proposal.
   // Inside a dialog keep its existing Back action. Wait for any submitted request.
   if(state.wait)return 0;
   if(state.mode||state.forceMenu)actOn(Back);
   else onDismiss();
   return 0;
 case WM_KEYDOWN:
#ifdef PREVIEW
   if(w>=VK_F1&&w<=VK_F4&&!(l&(1u<<30))){
      int choice[]={1,0,2,3};demoCommon(choice[w-VK_F1]);canReuse=false;changed();return 0;
   }
#endif
   if(state.mode==accession::mode&&(w==VK_RETURN||w==VK_SPACE)){
      if(!(l&(1u<<30)))actOn(accession::advance);
      return 0;
   }
   if(state.mode==army::mode&&GetCapture()!=h){
      auto& e=state.editor;int side=e.side,at=e.offset(side);
      if(w==VK_ESCAPE&&!(l&(1u<<30)))actOn(Back);
      else if(w=='Z'&&(GetKeyState(VK_CONTROL)&0x8000)&&!e.review&&!e.discard)actOn(army::Revert);
      else if(w==VK_UP||w==VK_DOWN||w==VK_HOME||w==VK_END||w==VK_PRIOR||w==VK_NEXT){
         int pos=w==VK_HOME?0:w==VK_END?e.limit(side):at+(w==VK_UP?-1:w==VK_DOWN?1:w==VK_PRIOR?-army::rows:army::rows);
         if(e.scroll(side,pos))scrolled();
      }
      return 0;
   }
   if(state.scrollable()&&GetCapture()!=h){
     int pos=state.scrollPosition();
     switch(w){
       case VK_HOME:pos=0;break;
       case VK_END:pos=state.limit();break;
       case VK_UP:--pos;break;
       case VK_DOWN:++pos;break;
       case VK_PRIOR:pos-=state.visibleRows();break;
       case VK_NEXT:pos+=state.visibleRows();break;
     }
     if(state.scrollTo(pos))scrolled();
   }
   if(w==VK_ESCAPE && !(l&(1u<<30))){note("escape");actOn(Back);}return 0;
 case WM_DESTROY:trackingLeave=false;staged.drop();wnd=nullptr;
#ifndef PREVIEW
   {char totals[120]{};
    std::snprintf(totals,sizeof totals,"court-input moves=%u releases=%u scrolls=%u",courtMoves,courtClicks,courtWheels);
    note(totals);}
#endif
   courtMoves=courtClicks=courtWheels=0;
#ifdef PREVIEW
   PostQuitMessage(0);
#endif
   return 0;
 }
 return DefWindowProcW(h,msg,w,l);
}
static const wchar_t cls[]=L"HanCourtLayoutTest02";
static ULONG_PTR token{};
static bool startup(){
 GdiplusStartupInput input;
 if(GdiplusStartup(&token,&input,nullptr)!=Ok)return false;
 typography::init(instance);
 rendered=new Bitmap(W,H,W*4,PixelFormat32bppPARGB,(BYTE*)surfacePixels);
 if(!rendered || rendered->GetLastStatus()!=Ok)return false;
 layers::prepare();
 WNDCLASSW wc{};wc.lpfnWndProc=proc;wc.hInstance=instance;wc.hCursor=LoadCursorW(nullptr,IDC_ARROW);wc.lpszClassName=cls;wc.style=CS_HREDRAW|CS_VREDRAW;
 return RegisterClassW(&wc)!=0;
}
#ifdef PREVIEW
static bool png(const wchar_t* f){
 CLSID pngId={0x557cf406,0x1a04,0x11d3,{0x9a,0x73,0x00,0x00,0xf8,0x1e,0xf3,0x2e}};
 previewRender();
 if(!previewMessage.valid()){
    // Regression test every exported state against a redraw with no layer reuse.
    static std::vector<unsigned> reference(W*H);
    Bitmap clean(W,H,W*4,PixelFormat32bppPARGB,(BYTE*)reference.data());
    render(clean,state);
    if(memcmp(reference.data(),surfacePixels,sizeof surfacePixels)){
       size_t i=0;while(i<W*H&&reference[i]==surfacePixels[i])++i;
       FILE* log=nullptr;_wfopen_s(&log,L"layer-failed.txt",L"wb");
       if(log){fprintf(log,"%ls x=%zu y=%zu %x %x",f,i%W,i/W,reference[i],surfacePixels[i]);fclose(log);}
       return false;
    }
 }
 return rendered->Save(f,&pngId)==Ok;
}
#include "Verify.h"
int WINAPI wWinMain(HINSTANCE hi,HINSTANCE,LPWSTR args,int){
 instance=hi;SetProcessDPIAware();if(!startup())return 2;
 if(wcsstr(args,L"--shot-test")){
   assert(fullClient({-3840,120},3840,1600,{-3840,120,0,1720}));
   assert(!fullClient({5,30},1600,900,{0,0,1920,1080}));
   demoStart();previewRender();return captureCourt(L"shot-test",surfacePixels,W,H)?0:8;
 }
 if(wcsstr(args,L"--verify")){assert(typography::loaded);demoStart();int result=verify();delete rendered;typography::shutdown();GdiplusShutdown(token);return result;}
 if(wcsstr(args,L"--kingdom")){demoLiuKingdom();state.hover=RankHelp;}
 else if(wcsstr(args,L"--directory"))demoDirectory();
 else demoCommon(wcsstr(args,L"--wei")?1:wcsstr(args,L"--wu")?2:wcsstr(args,L"--han")?3:0);
 RECT wa{};SystemParametersInfoW(SPI_GETWORKAREA,0,&wa,0);
 int width=(std::min)(long(W),(std::min)(wa.right-wa.left-80L,(wa.bottom-wa.top-118L)*16/9)*1);
 int height=width*9/16;
 RECT r{0,0,width,height};AdjustWindowRect(&r,WS_OVERLAPPEDWINDOW,FALSE);
 wnd=CreateWindowExW(0,cls,L"관제 시안    F1 조위   F2 촉한   F3 동오   F4 한    |    전환 시 초기화 · 게임 반영 없음",WS_OVERLAPPEDWINDOW,
   wa.left+(wa.right-wa.left-width)/2,wa.top+(wa.bottom-wa.top-height-48)/2,r.right-r.left,r.bottom-r.top,nullptr,nullptr,hi,nullptr);
 if(!wnd)return 3;
 ShowWindow(wnd,SW_SHOW);UpdateWindow(wnd);
 MSG m{};while(GetMessageW(&m,nullptr,0,0)>0){TranslateMessage(&m);DispatchMessageW(&m);}
 delete rendered;typography::shutdown();GdiplusShutdown(token);return 0;
}
#else
#include "Bridge.h"
#endif





