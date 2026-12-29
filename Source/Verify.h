static void verifyHoverPaint(){
 const int selection=state.seat();
 const auto pool=state.pool;
 state.hover=-1;previewRender();
 static BoardScaler incremental,full;
 constexpr int sw=1920,sh=1080;const RectI box{0,0,sw,sh};
 std::vector<unsigned> fast(sw*sh),whole(sw*sh);
 assert(incremental.blit(surfacePixels,fast.data(),sw,sh,box,{0,0,W,H}));
 std::vector<int> path{1,state.shuList()?11:state.military()?15:state.count()-1,0,-1};
 if(state.tab()==5)path={1,-2,4,-2,-1,-2,0,-1};
 for(int i:path){
    state.hover=i==-2?state.hit(hanLeader.x+10,hanLeader.y+8):i<0?-1:Post+i;
    if(i==-2)assert(state.hover==HanChoose&&state.headDetail()&&state.detailSeat()==state.b.head);
    else assert(!state.headDetail()&&state.detailSeat()==(i<0?selection:state.views()[state.group].seats[i]));
    const auto touched=compose();
    assert((state.shuList()?touched.y>=shuRoster::top:touched.y==164)&&state.seat()==selection&&state.pool==pool);
    assert(scaleBoard(incremental,fast.data(),sw,sh,box,touched));
    assert(full.blit(surfacePixels,whole.data(),sw,sh,box,{0,0,W,H}));
    assert(fast==whole);
    std::vector<unsigned> frame(surfacePixels,surfacePixels+W*H);
    canReuse=false;compose();
    // Log the first mismatched pixel before failing below.
    // Full frame, including the gold outlines and hover diamonds, must match a fresh render.
    if(memcmp(frame.data(),surfacePixels,sizeof(surfacePixels))){
       int q=0;while(q<W*H&&frame[q]==surfacePixels[q])++q;
       FILE* f=nullptr;_wfopen_s(&f,L"hover-diff.txt",L"wb");
       if(f){fprintf(f,"w=%d t=%d i=%d x=%d y=%d before=%x full=%x",state.b.realm(),state.tab(),i,q%W,q/W,frame[q],surfacePixels[q]);fclose(f);}
       assert(false);
    }
    // Compare the actual visible text pixels with a clean full-frame render.
    for(int y=195;y<600;y++)
       assert(!memcmp(frame.data()+y*W+1064,surfacePixels+y*W+1064,312*sizeof(unsigned)));
    for(int c=0;c<state.count();c++){
       auto r=state.cardRect(c);
       for(int y=r.y+4;y<r.y+r.h-4;y++)
          assert(!memcmp(frame.data()+y*W+r.x+4,surfacePixels+y*W+r.x+4,(r.w-8)*sizeof(unsigned)));
    }
 }
}
// Compare the optimized chooser with the uncached drawing path for both
// factions. Include selection changes, the scroll path and header-only redraws.
static void verifyChooser(){
 auto original=state;auto record=saved[0];
 std::vector<unsigned> pixels(W*H);
 static BoardScaler quick,full;
 constexpr int sw=1920,sh=1080;
 constexpr RectI dest{96,54,1728,972};
 std::vector<unsigned> a(sw*sh),b(sw*sh),presented(sw*sh);
 Bitmap clean(W,H,W*4,PixelFormat32bppPARGB,(BYTE*)pixels.data());
 int step=0;
 auto same=[&](){
   RectI area=compose();
   render(clean,state);
   assert(scaleBoard(quick,a.data(),sw,sh,dest,area));
   assert(full.blit(pixels.data(),b.data(),sw,sh,dest,{0,0,W,H}));
   RECT dirty=updateBounds(dest,sw,sh,area);
   assert(dirty.left>=0&&dirty.right<=sw&&dirty.top>=0&&dirty.bottom<=sh);
   for(int y=dirty.top;y<dirty.bottom;++y)
      memcpy(presented.data()+y*sw+dirty.left,a.data()+y*sw+dirty.left,4*(dirty.right-dirty.left));
   assert(presented==a);
   if(memcmp(surfacePixels,pixels.data(),sizeof surfacePixels)||a!=b){
      size_t i=0,j=0;
      while(i<a.size()&&a[i]==b[i])++i;
      while(j<pixels.size()&&surfacePixels[j]==pixels[j])++j;
      FILE* log=nullptr;_wfopen_s(&log,L"chooser-failed.txt",L"wb");
      if(log){fprintf(log,"step %d side %d seat %d hover %d mode %d source %zu,%zu dest %zu,%zu",step,int(state.b.isWei()),state.seat(),state.hover,state.mode,j%W,j/W,i%sw,i/sw);fclose(log);}
      assert(false);
   }
   ++step;
 };
 for(int side=0;side<2;side++){
   if(side){demoWei();actOn(RankHelp);actOn(King);actOn(Yes);}else demoStart();
   assert(state.b.tier==4);
   state.focus(side?20:14);state.refresh();changed();same();
   assert(staged.prepare(Post+state.index));staged.cancel();assert(!state.mode&&staged.card==-1);
   assert(staged.prepare(Post+state.index));changed();assert(staged.card==-1);same();
   const int incumbent=state.b.office[state.seat()].who;
   assert(incumbent);
   assert(staged.prepare(Post+state.index));assert(!state.mode);
   actOn(Post+state.index);assert(state.mode==1&&staged.accepted);same();
   state.hover=Choose+1;same();actOn(Choose+1);same();
   assert(state.req.incumbent==incumbent);
   state.hover=Choose+7;same();actOn(Choose+7);same();
   assert(state.hit(590,105)!=Release&&state.hit(893,716)==Release);
   assert(pickRelease.y==pickCancel.y&&pickRelease.x+pickRelease.w<pickCancel.x);
   auto actual=state.estimate;
   state.estimate={};state.estimateTicket=1;estimateDirty=true;same();
   state.estimate=actual;state.estimateTicket=0;estimateDirty=true;same();
   state.hover=Apply;same();state.hover=Cancel;same();state.hover=Release;same();
   actOn(Release);same();assert(!state.req.to);
   actOn(Choose+4);same();state.hover=ScrollBar;same();
   state.scrollTo(1);same();state.hover=SortHeader+NameCol;same();
   actOn(SortHeader+NameCol);same();assert(!state.nameDescending);
   actOn(SortHeader+NameCol);same();assert(state.nameDescending);
   actOn(SortHeader+NameCol);same();assert(!state.nameDescending);
   state.hover=SortHeader+NameCol;same();actOn(SortHeader+NameCol);same();
   actOn(SortHeader+NameCol);same();
   state.hover=OnlyIdle;same();
   actOn(OnlyIdle);same();actOn(OnlyDual);same();actOn(AllPeople);same();
   actOn(Choose);state.scrollTo(1);same();actOn(Choose+2);same();
   actOn(Cancel);same();assert(state.b.office[state.seat()].who==incumbent);
   actOn(Post+state.index);same();actOn(Choose);same();
   int successor=state.req.person;actOn(Apply);same();
   assert(state.b.office[state.seat()].who==successor);
   if(side){demoWei();actOn(RankHelp);actOn(King);actOn(Yes);}else demoStart();
   changed();
   for(int t:{0,1,2,4}){
     actOn(Tab+t);
     for(int page=0;page<(t==4?3:1);page++){
       int i=page*16;
       if(page)state.scrollTo(state.shuList()?page*16:page);
       assert(staged.prepare(Post+i));assert(!state.mode);
       actOn(Post+i);assert(state.mode==1&&staged.accepted);same();
       actOn(SortHeader+LeadCol);same();
       state.hover=Choose+1;same();
       if(state.limit()){state.scrollTo(1);same();}
       actOn(Cancel);
     }
   }
 }
 state=original;saved[0]=record;canReuse=false;
}
#include "VerifyNav.h"
static void verifyGlass(){
 auto old=state;auto prior=saved[0];
 auto rgba=[](unsigned p){
   unsigned a=p>>24;
   return ((p>>16)&255)<=a&&((p>>8)&255)<=a&&(p&255)<=a;
 };
 static BoardScaler scaled;
 std::vector<unsigned> out(1600*900);
 for(int w=0;w<2;w++){
    if(w)demoWei();else demoStart();
    changed();auto patch=compose();
    assert(state.hit(402,46)==RankHelp&&state.hit(127,123)==Tab);
    assert(state.hit(713,753)==-1);
    assert((surfacePixels[400*W+24]>>24)==(w?230:255));
    assert(std::all_of(surfacePixels,surfacePixels+W*H,rgba));
    assert(scaleBoard(scaled,out.data(),1600,900,{80,45,1440,810},patch));
    assert(out[0]==0x01000000u&&(out[(400+45)*1600+80+24]>>24)==(w?230:255));
    state.hover=RankHelp;changed(true);compose();
    assert((surfacePixels[93*W+409]>>24)==255);
    if(w)assert(png(L"WeiRankHint.png"));
    state.hover=-1;changed(true);compose();
    actOn(RankHelp);assert(state.rankPinned);actOn(Tab+4);assert(!state.rankPinned);
    auto r=state.track();assert(state.hit(r.x+12,r.y+8)==ScrollBar);
    assert(state.dragTo(r.y+r.h,0)&&state.index/16==2);
    if(!w)assert(state.roll.start==36&&state.scrollTo(32));scrolled();compose();
    auto first=state.cardRect(32);assert(state.hit(first.x+9,first.y+10)==Post+32);
    actOn(Post+32);assert(state.mode==1);compose();
    assert(std::all_of(surfacePixels,surfacePixels+W*H,rgba));
    actOn(Cancel);
 }
 state=old;saved[0]=prior;canReuse=false;
}
// Exercise the input handler in memory, with no window or global mouse events.
static void verifyRightClick(){
 auto original=state;auto prior=saved[0];
 assert(!wnd);
 auto right=[](bool closes){
   const auto n=previewDismissals;
   assert(proc(nullptr,WM_RBUTTONUP,0,0)==0);
   assert(previewDismissals==n+(closes?1:0));
 };
 for(int side=0;side<2;++side){
   if(side){demoWei();actOn(RankHelp);actOn(King);actOn(Yes);}else demoStart();
   for(int tab:{0,1,2,4,5}){
      actOn(Tab+tab);assert(!state.mode&&!state.wait);right(true);
   }
   actOn(Tab);actOn(RankHelp);assert(state.rankPinned);right(true);
   actOn(Tab);state.focus(side?20:14);state.refresh();
   int seat=state.seat(),incumbent=state.b.office[seat].who;
   assert(incumbent);
   actOn(Post+state.index);assert(state.mode==1);
   actOn(Choose);assert(state.pending());right(false);
   assert(!state.mode&&!state.pending()&&state.b.office[seat].who==incumbent);
   right(true);
   actOn(Records);assert(state.mode==2);right(false);assert(!state.mode);
   actOn(ReleaseAll);assert(state.mode==3);right(false);assert(!state.mode);
   if(side){actOn(Automatic);assert(state.mode==4);right(false);assert(!state.mode);}
   actOn(Release);assert(!state.mode&&state.pending());right(true);
   assert(state.b.office[seat].who==incumbent&&!state.wait);
   state.refresh();state.wait=true;right(false);assert(state.wait);state.wait=false;
 }
 state=original;saved[0]=prior;canReuse=false;
}
static void verifyOpeningCache(){
   auto old=state;const auto prior=saved[0];
   for(int r=0;r<4;++r){
      if(r==0)demoStart();else if(r==1)demoWei();else if(r==2)demoWu();else demoHan();
      state.receive(Book(state.b),true);changed();compose();
      const auto record=snapshot(state.b);
      std::vector<unsigned> expected(surfacePixels,surfacePixels+W*H);
      lettering::cache.reset();
      assert(!preheat(state.b,[](){return true;}));
      assert(!lettering::cache.bytes);
      assert(preheat(state.b)&&lettering::cache.bytes>0&&lettering::cache.bytes<=12*1024*1024);
      assert(snapshot(state.b).checksum==record.checksum);
      assert(!memcmp(expected.data(),surfacePixels,sizeof surfacePixels));
      changed();compose();assert(!memcmp(expected.data(),surfacePixels,sizeof surfacePixels));
      {
        Model prior=state;
        for(int part=0;part<9;part++){if(!warmPart(state.b,part,nullptr))break;}
        assert(!warmPart(state.b,0,[](){return true;}));
        assert(snapshot(state.b).checksum==record.checksum&&!memcmp(expected.data(),surfacePixels,sizeof surfacePixels));
        actOn(Tab+5);compose();
        assert(state.tab()==5);
        assert(staged.prepare(HanChoose));staged.cancel();
        assert(!state.mode&&!staged.accepted&&staged.card==-1);
        assert(staged.prepare(HanChoose));changed();assert(staged.card==-1);
        assert(staged.prepare(HanChoose));actOn(HanChoose);assert(state.shuChief()&&staged.accepted);
        compose();std::vector<unsigned> exact(surfacePixels,surfacePixels+W*H);
        changed();compose();assert(!memcmp(exact.data(),surfacePixels,sizeof surfacePixels));
        actOn(Cancel);assert(!state.mode&&!state.wait&&snapshot(state.b).checksum==record.checksum);
        state=prior;changed();compose();
      }
      state.hover=Post+state.index+1;changed(true);compose();
      std::vector<unsigned> reference(W*H);Bitmap image(W,H,W*4,PixelFormat32bppPARGB,(BYTE*)reference.data());
      render(image,state);assert(!memcmp(reference.data(),surfacePixels,sizeof surfacePixels));
   }
   state=old;saved[0]=prior;changed();
}
static void verifyToolbar(){
   auto start=state;auto prior=saved[0];
   demoHanToolbar();changed();assert(state.tab()==1&&png(L"HanTop.png"));
   auto sample=state;const auto baseline=snapshot(state.b);
   const RectI buttons[]={automatic,releaseTabBtn,releaseBtn,recordsBtn,back};
   const int codes[]={Automatic,ReleaseTab,ReleaseAll,Records,Back};
   for(int i=0;i<5;i++){
      state=sample;changed();compose();
      const auto r=buttons[i];
      for(int x:{r.x,r.x+r.w/2,r.x+r.w-1})assert(state.hit(x,r.y+25)==codes[i]);
      int button=state.hit(r.x+r.w/2,r.y+25);actOn(button);
      if(i==0)assert(state.mode==4&&state.autoScope==1);
      if(i==1)assert(state.mode==3&&state.req.event==releaseTabEvent&&state.req.slot==1);
      if(i==2)assert(state.mode==3&&state.req.event==releaseEvent);
      if(i==3)assert(state.mode==2);
      if(i<4){actOn(Back);assert(!state.mode&&snapshot(state.b).checksum==baseline.checksum);}
      else assert(!state.mode);
   }
   state=sample;changed();actOn(ReleaseTab);actOn(Yes);
   assert(!countHeld(state.b,1).seats&&state.b.office[44].who==1&&state.b.office[93].who==3);
   actOn(Automatic);assert(state.autoScope==1&&staffCount(state.req)>0);actOn(Yes);
   assert(countHeld(state.b,1).seats>0&&state.b.office[44].who==1);
   actOn(ReleaseAll);actOn(Yes);assert(!countHeld(state.b).seats);
   state=start;saved[0]=prior;canReuse=false;previewDismissals=0;changed();
}
static void verifyKingMenu(){
   const auto before=state;auto old=saved[0];
   const int x=crownButton.x+crownButton.w/2,y=crownButton.y+crownButton.h/2;
   auto move=[&](int a,int b){state.hover=state.hit(a,b);return state.hover;};
   for(int r=0;r<4;++r){
      if(r==0)demoStart();else if(r==1)demoWei();else if(r==2)demoWu();else demoKingMenu();
      state.b.crown=false;state.b.hanOpening=false;state.b.cities=10;state.b.floor=3;state.b.gold=1050000;
      state.b.homeId=2;state.b.homeName=L"하비";state.b.unlock();state.refresh();state.hover=-1;changed();
      assert(state.b.tier==3&&state.b.canCrown()&&state.hit(713,753)==-1);
      const auto original=snapshot(state.b);
      for(int from:{398,462,483}){
         for(int dest:{crownButton.x+1,x,crownButton.x+crownButton.w-2}){
            state.hover=-1;
            assert(!state.rankVisible()&&state.hit(dest,y)!=King);
            assert(move(from,45)==RankHelp&&state.crownVisible()&&!state.rankPinned);
            for(int row=46;row<=y;row++){
               int col=from+(dest-from)*(row-45)/(y-45);
               int hit=move(col,row);
               assert(state.crownVisible()&&(hit==RankHelp||hit==RankBody||hit==King));
               if(row<crownButton.y)assert(hit!=King);
            }
            assert(state.hover==King&&!state.rankPinned&&!state.mode&&state.b.gold==1050000);
            assert(move(404,114)==RankBody&&move(707,212)==RankBody);
            assert(move(1200,410)!=King&&!state.rankVisible()&&!state.crownVisible());
            assert(snapshot(state.b).checksum==original.checksum);
         }
         move(from,45);actOn(state.hover);assert(state.rankPinned&&state.crownVisible());
         move(1300,500);assert(state.crownVisible());actOn(state.hit(from,45));assert(!state.rankVisible());
         move(from,45);move(x,y);actOn(state.hover);
         assert(!state.rankPinned&&state.mode==3&&state.req.event==1&&state.b.gold==1050000&&!state.rankVisible());
         assert(state.req.country==(r==0?3:r==1?1:r==2?2:0)&&state.req.nameAfter==(r==3));
         actOn(Cancel);assert(!state.mode&&state.b.gold==1050000&&!state.b.crown);
      }
      for(int tier:{0,1,2}){
         state.b.tier=tier;state.b.crown=tier==4;
         assert(move(398,45)==RankHelp&&!state.crownVisible()&&state.hit(x,y)!=King);
         actOn(King);assert(!state.mode);
      }
   }
   demoKingMenu();
   state.b.funds.mask=(1ull<<1)|(1ull<<2)|(1ull<<3);
   state.b.funds.amount[1]=450000;state.b.funds.amount[2]=250000;state.b.funds.amount[3]=350000;changed();
   assert(state.b.tier==3&&state.b.isHan()&&state.b.canCrown());
   assert(state.hit(713,753)==-1&&state.hit(402,45)==RankHelp);
   assert(png(L"KingIdle.png"));
   assert(state.hit(x,y)!=King);
   assert(move(462,45)==RankHelp&&state.crownVisible()&&!state.rankPinned);
   changed(true);assert(png(L"KingHover.png"));assert(state.hit(x,y)==King);
   actOn(state.hit(402,45));assert(state.rankPinned&&state.hit(x,y)==King);
   assert(state.hit(404,114)==RankBody&&state.hit(707,212)==RankBody);
   assert(png(L"KingPinned.png"));
   actOn(state.hit(402,45));assert(!state.rankPinned&&state.hit(x,y)!=King);
   assert(move(398,45)==RankHelp&&move(500,115)==RankBody&&move(x,y)==King);
   assert(png(L"KingHoverButton.png"));
   actOn(state.hit(x,y));
   assert(!state.rankPinned&&state.mode==3&&state.req.event==1&&state.req.nameAfter&&state.b.gold==1050000);
   auto choose=[&](int id){
      auto r=kingdoms::row(id);auto k=state.hit(r.x+12,r.y+24);
      assert(k==kingdoms::rowAction+id);actOn(k);
   };
   auto advance=[&](){actOn(state.hit(kingdoms::next.x+9,kingdoms::next.y+12));};
   assert(png(L"KingConfirm.png"));
   actOn(Cancel);assert(!state.mode&&state.b.gold==1050000&&!state.b.crown);
   move(462,45);move(x,y);actOn(state.hover);actOn(Yes);
   assert(state.b.crown&&!state.b.country.id&&state.b.gold==50000);
   auto e=accession::make(state.b,false);assert(e.valid()&&e.id()==217);
   state.present(e);actOn(accession::advance);actOn(accession::advance);
   assert(png(L"KingHanDecree.png"));actOn(accession::advance);
   assert(state.mode==6&&state.req.event==kingdoms::grant&&!state.req.quoteCost);
   advance();assert(state.mode==6&&!state.req.country);
   assert(state.b.isHan());
   for(int i=1;i<=3;i++){
      choose(i);advance();assert(!state.req.country&&state.mode==6);
   }
   choose(25);assert(state.req.country==25);
   for(int i=1;i<=3;i++){choose(i);assert(state.req.country==25);}
   state.hover=kingdoms::rowAction+1;changed();assert(png(L"KingHanReserved.png"));state.hover=-1;
   for(int i=4;i<=48;i++){choose(i);assert(state.req.country==i&&state.b.gold==50000);}
   choose(11);advance();assert(state.mode==3&&state.req.country==11);
   actOn(Cancel);assert(state.mode==6);choose(7);advance();actOn(Yes);
   assert(state.b.crown&&state.b.country.id==7&&state.b.gold==50000&&state.hit(x,y)!=King);
   demoLiuKingdom();
   assert(state.b.crown&&state.b.tier==4&&state.b.country.id==0);
   assert(move(467,45)==RankHelp&&state.crownVisible());changed();assert(png(L"KingdomLiu.png"));
   move(x,y);actOn(state.hover);assert(state.mode==6&&state.req.event==kingdoms::grant);
   choose(1);assert(!state.req.country);choose(25);assert(state.req.country==25);
   choose(2);assert(state.req.country==25);
   choose(7);assert(png(L"KingdomChoices.png"));advance();assert(png(L"KingdomNoCost.png"));
   const int balance=state.b.gold;actOn(Yes);
   assert(!state.mode&&state.b.country.id==7&&state.b.gold==balance&&state.b.tier==4&&!state.canName());
   assert(state.b.realm()==0&&state.b.ruler==952);
   actOn(King);assert(!state.mode);
   state=before;saved[0]=old;canReuse=false;changed();
}

static int verify(){
 for(int w=0;w<4;w++){
 demoCommon(w);assert(state.b.realm()==w);
 auto autoHire=[](){auto r=state.inkButton(0);int hit=state.hit(r.x+25,r.y+20);assert(hit==Automatic);actOn(hit);};
 auto shot=[&](int j){state.hover=-1;changed();assert(png((L"Nation"+std::to_wstring(w)+L"-"+std::to_wstring(j)+L".png").c_str()));};
 autoHire();int aides=headquarters::capacity(5,w)-1;
 assert(state.b.filled()==100-aides);
 {int n=0;
 for(int k:headquarters::panel(5,w).seats)if(k&&commandStaff::fullDual(state.b,k))++n;
 assert(n==1);
 if(!w){assert(civilShu::contribution(16,8500,true)==civilShu::contribution(16,8500,false));assert(civilShu::contribution(17,8500,true)*2==civilShu::contribution(17,8500,false));}
 if(w==2){auto b=state.b;auto full=headquarters::council(b).eff;auto p=const_cast<Man*>(b.get(b.office[101].who));assert(p);p->extra=56;assert(headquarters::council(b).eff==full);p->extra=0;const_cast<Man*>(b.get(b.office[104].who))->extra=56;assert(headquarters::council(b).eff<full);}
 }
 if(!w)assert(state.b.office[14].who==440);
 if(w==1)assert(state.b.office[20].who==960&&state.b.office[21].who==559);
 if(w==2)assert(state.b.office[56].who==631&&headquarters::council(state.b).secret==8);
 for(int j=0;j<4;j++){
  int t=state.nav(j);actOn(Tab+t);assert(state.tab()==t);
 if(w==3&&t==1){
   assert(state.count()==15&&headquarters::collect(state.b,1).count==15);
   for(int x=0;x<15;x++)assert(state.superiorAt(x)==(x%5==0?0:3+6*(x/5)));
 }
 if(w==3&&t==3){
   assert(state.count()==13&&state.views()[state.group].seats[0]==1&&state.views()[state.group].seats[1]==2);
   auto without=state.b;for(int k:{1,2})without.office[k].who=0;
   assert(headquarters::collect(without,3).count==11&&headquarters::collect(state.b,3).count==11);
 }verifyHoverPaint();shot(j);
  if(j<3)for(int k=0;k<state.count();k++){auto r=state.cardRect(k);assert(state.hit(r.x+12,r.y+12)==Post+k);}
  if(!j){actOn(Post);assert(state.mode==1);shot(6);actOn(Back);}
 }
 int size=w==2?52:48;assert(state.roll.size==size);
 for(int x=0;x<=size-12;x++){state.scrollTo(x);for(int j=0;j<12;j++){auto r=shuRoster::lineBox(j);assert(state.hit(r.x+25,r.y+16)==Post+state.roll.row[x+j].idx);}}
 actOn(Tab+5);autoHire();assert(state.shuChief()&&state.roll.size==headCount(w));shot(5);
 auto r=shuRoster::lineBox(0);actOn(state.hit(r.x+24,r.y+8));assert(state.b.hasHead());
 auto prior=state.b;autoHire();assert(state.b.filled()==100);
 for(int k=1;k<=N;k++)if(prior.office[k].who)assert(prior.office[k].who==state.b.office[k].who);
 verifyHoverPaint();shot(4);
 auto before=snapshot(state.b);autoHire();assert(snapshot(state.b).checksum==before.checksum);
 int vacant=groupList(state.b)[4].seats[1];int id=state.b.office[vacant].who;
 assert(change(state.b,{state.b.force,state.b.ruler,vacant,0,id}));
 auto partial=state.b;autoHire();assert(state.b.filled()==100);
 for(int k=1;k<=N;k++)if(k!=vacant)assert(partial.office[k].who==state.b.office[k].who);
 if(w==2){
   auto c=state.b;auto full=headquarters::council(c);assert(full.n==21&&full.bonus(2000)>0);
   for(int k:{1,21,22,23,24,25,26,27,28}){
     auto gap=c;assert(change(gap,{c.force,c.ruler,k,0,gap.office[k].who}));
     assert(!headquarters::council(gap).bonus(2000));
   }
   for(int t:{0,2})for(int k:wuViews[t].seats)if(k){
      auto m=*c.get(c.office[k].who);assert(fitOf(c,k,m)==headquarters::councilFit(k,m));
   }
   assert(roleOf(c,50).w[0]==20&&roleOf(c,50).w[2]==45&&roleOf(c,50).w[3]==35);
   assert(roleOf(c,112).w[0]==0&&roleOf(c,112).w[2]==60&&roleOf(c,51).w[2]==70);
 }

 }
 return 0;
}
