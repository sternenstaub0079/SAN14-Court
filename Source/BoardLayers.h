#pragma once
// Owned by the rendering thread. No pointers to the current game, DIB or GDI+ objects survive a frame.
namespace layers {
struct Slice {
 int x,y,w,h;
 std::vector<unsigned> pixels;
 Slice(int a,int b,int c,int d):x(a),y(b),w(c),h(d){}
 void capture(){
    pixels.resize(w*h);
    for(int j=0;j<h;++j)memcpy(pixels.data()+j*w,surfacePixels+(j+y)*W+x,w*4);
 }
 void restoreArea(RectI r)const{
    if(pixels.empty())return;
    int left=std::max(x,r.x),right=std::min(x+w,r.x+r.w);
    if(left>=right)return;
    for(int j=std::max(y,r.y);j<std::min(y+h,r.y+r.h);++j)
       memcpy(surfacePixels+j*W+left,pixels.data()+(j-y)*w+left-x,(right-left)*4);
 }
 void restore()const{
    for(int j=0;j<h;++j)memcpy(surfacePixels+(j+y)*W+x,pixels.data()+j*w,w*4);
 }
};
static Slice paper(0,0,W,H),inkPaper(0,0,W,H);
static bool inkActive=false;
// Background under the former detail panel, without the vertical separator.
static Slice rosterPaper(1048,158,W-1048,542);
// Store the connectors before drawing any card so antialiased edges never accumulate.
static Slice tree(40,167,998,526);
// A small, immutable gradient/frame cache. No people, scores or
// assignment data are shared between offices, rulers or saved games.
static constexpr RectI pick=Paint::chooser;
static Slice picker(pick.x,pick.y,pick.w,pick.h),inkPicker(pick.x,pick.y,pick.w,pick.h);
static bool theme(const Model& m){
 const bool use=m.shuUI()&&typography::shuSheet;
 if(use==inkActive)return false;
 inkActive=use;
 paper.pixels.swap(inkPaper.pixels);
 picker.pixels.swap(inkPicker.pixels);
 return true;
}
static void rememberTree(){tree.capture();}
// The game initializes the worker prior to the first appointment. Rasterize
// constant column headings and the common stat cells with no live data.
static void warmPicker(){
   Graphics g(rendered);Paint p(g);
   Model empty;empty.b.ruler=945;empty.b.crown=true;empty.b.tier=4;empty.mode=1;
   p.draw(empty,-2,true);
   // Prime the occupied-seat controls separately from vacancy hints.
   empty.b.men.push_back({1,empty.seat(),0,100,true,L""});
   empty.b.office[empty.seat()]={1,true};
   p.draw(empty,-2,true);
   p.txt(L"신규",615,200,86,40,17,sea,1,true);
   p.txt(L"이동",615,200,86,40,17,white,1,true);
   p.txt(L"겸직",615,200,86,40,17,gold,1,true);
   p.txt(L"무관직",298,200,315,40,18,sub);
   for(int n=0;n<=110;++n){
      auto value=std::to_wstring(n);
      p.txt(value,150,200,64,40,18,white,1);
      p.txt(value,150,200,64,40,18,gold,1,true);
   }
}
static void prepare(){
 // Once on the render worker, not on a user click. No game or roster reads.
 { Graphics g(rendered);Paint p(g);p.glassBase(); }
 paper.capture();
 {Graphics g(rendered);Paint p(g);p.glassBase(true);}
 rosterPaper.capture();paper.restore();
 { Graphics g(rendered);Paint p(g);p.chooserBase(); }
 picker.capture();
 if(typography::shuSheet){
   {Graphics g(rendered);Paint p(g);p.green=true;p.glassBase();}inkPaper.capture();
   {Graphics g(rendered);Paint p(g);p.green=true;p.chooserBase();}inkPicker.capture();
 }
 warmPicker();
 // Warm fixed department labels on the renderer's startup path. Do not
 // query the game or read a roster until its normal session handoff.
 {
   Graphics g(rendered);Paint p(g);
   for(int ruler:{945,521,599}){
      Model shell;shell.b.ruler=ruler;shell.b.crown=true;shell.b.tier=4;
      shell.b.ok=true;p.selectCourtColor(shell.b);
      p.glassTop(shell);p.tabsRow(shell);p.glassFooter(shell);
   }
 }
 paper.restore();

}
static constexpr RectI tabsArea{36,89,1368,70},bodyArea{36,164,1384,531},actionsArea{35,705,1370,100};
static void paintTabs(const Model& m){
 paper.restoreArea(tabsArea);
 Graphics g(rendered);Paint p(g);p.tabsRow(m);
}
// Scoped to uninterrupted scrolling in one military department. Invalidate
// before any data change, tab switch, modal, resize or fresh screen. Cache
// the left grid only. Dynamic details and actions are never part of it.
struct ArmyPage {
 Slice grid{40,167,998,526};
 int selection=-1;
};
static ArmyPage armyPages[3];
static void resetArmy(){for(auto& page:armyPages)page.selection=-1;}
static void navigate(const Model& m){
 paper.restoreArea(bodyArea);
 paper.restoreArea(actionsArea);
 if(m.shuList()&&!inkActive)rosterPaper.restore();

 ArmyPage* slot=m.military()&&!m.shuList()&&m.hover==-1&&m.index>=0&&m.index<m.count()?&armyPages[m.armyPage(m.index)]:nullptr;
 const bool reuse=slot&&slot->selection==m.index;
 if(reuse)slot->grid.restore();
 {
   Graphics g(rendered);Paint p(g);p.navigation=true;p.armyRestored=reuse;
   p.draw(m,-2,false,true,false,rememberTree);
 }
 if(slot&&!reuse){
   slot->grid.capture();slot->selection=m.index;
 }
}
static void renderBoard(const Model& m){
 paper.restore();

 if(m.shuList()&&!inkActive)rosterPaper.restore();
 const bool modal=m.mode==1;
 if(modal)picker.restore();
 Graphics g(rendered);Paint p(g);
 if(modal)p.masked=g.ExcludeClip(Rect(pick.x,pick.y,pick.w,pick.h))==Ok;
 p.draw(m,-2,false,true,false,rememberTree);
}
}
