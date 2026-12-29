{
 for(auto d:{RectI{0,0,1920,1080},RectI{0,0,1600,900},RectI{0,0,1920,1200},RectI{0,0,2560,1080}}){
    auto dst=courtCanvas(d.w,d.h,true,false);
    assert(dst.w*9==dst.h*16&&dst.w<=d.w&&dst.h<=d.h);
    assert(2*dst.x+dst.w==d.w&&2*dst.y+dst.h==d.h);
    if(d.w==2560)assert(dst.x==320&&!dst.y&&dst.w==1920&&dst.h==1080);
    if(d.h==1200)assert(!dst.x&&dst.y==60&&dst.w==1920&&dst.h==1080);
    dst=courtCanvas(d.w,d.h,false,false);assert(dst.x>0&&dst.y>0);
 }
 demoShuRoll();changed();compose();
 const auto& r=state.roll;
 assert(state.shuList()&&!state.canEditArmy()&&r.size==48&&r.totals[1]==38&&r.totals[2]==10&&!r.locked);
 assert(state.hit(495,746)!=Diagnostics&&state.hit(600,750)!=army::Enter);
 assert(r.row[7].k==57&&!state.b.office[57].who);
 assert(r.row[11].k==120&&r.row[11].g==3&&r.row[11].cap==10000&&r.row[11].base==17000&&r.row[12].cap==15000);
 assert(png(L"ShuRoster.png"));
 #include "ShuWideVerify.h"
 for(int j:{7,11}){
    int a=state.hit(1300,247+36*j+18);
    assert(a==Post+r.row[j].idx);actOn(a);
    assert(state.mode==1&&state.seat()==(j==7?57:120));
    actOn(Back);assert(!state.mode);
 }
 assert(state.wheel(-120)&&r.start==3);scrolled();compose();
 assert(state.dragTo(690,1)&&r.start==36);scrolled();compose();
 assert(state.hit(970,665)==Post+r.row[47].idx);
 for(int f:{1,2,0}){
    int a=state.hit(95+147*f,181);assert(a==shuRoster::firstFilter+f);actOn(a);compose();
    assert(r.filter==f&&r.start==0&&r.size==r.totals[f]);
    for(int j=0;j<r.size;j++){
       const auto& row=r.row[j];const auto& prev=r.row[j?j-1:0];
       assert(prev.g<row.g||(prev.g==row.g&&prev.cap>=row.cap));
       assert(!f||(state.b.office[row.k].who?1:2)==f);
    }
    if(f==2){
       actOn(state.hit(105,258));assert(state.mode==1&&state.seat()==57);actOn(Back);
    }
 }
 actOn(army::Enter);assert(!state.mode);
 Book low{};low.ruler=952;low.force=1;low.ok=low.preview=true;low.cities=1;low.unlock();
 state.receive(low,true);state.selectGroup(3);changed();compose();
 assert(state.shuList()&&r.locked==40&&r.start==36&&state.canChoose());
 actOn(state.hit(859,256));assert(!state.mode&&!state.canChoose()&&!state.recommend());
 actOn(shuRoster::firstFilter+1);compose();assert(!r.size&&!state.canChoose()&&!state.canRemove()&&!state.recommend());
 actOn(shuRoster::firstFilter+2);compose();assert(r.size==8&&state.canChoose());
 for(int w:{1,2,3}){
    if(w==1)demoWei();else if(w==2)demoWu();else demoHan();
    actOn(Tab+4);compose();assert(state.military()&&!state.shuUI()&&state.canEditArmy());
    assert(state.hit(600,750)==army::Enter&&state.hit(495,746)==Diagnostics);
 }
}
