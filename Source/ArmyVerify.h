{
 demoStart();
 auto base=state.b;
 // The previous editor stays available in the three unchanged courts.
 base.ruler=521;base.king=L"조조";base.office[14]={};base.office[15]={};base.office[17]={};
 for(auto& m:base.men)m.old=m.extra=0;
 base.unlock();
 for(int i=0;i<int(base.men.size());i++){
    auto& a=base.men[i];
    if(a.name==L"조운")a.stats[0]=96;
    if(a.name==L"위연")a.stats[0]=94;
 }
 base.sortList();
 state.receive(base,true);actOn(Tab+4);changed();compose();
 assert(state.hit(600,752)==army::Enter);
 actOn(army::Enter);assert(state.mode==army::mode);
 auto& edit=state.editor;
 assert(edit.capacity==48&&edit.free==48);
 assert(edit.wheel(0,-120)&&edit.offset(0)==3&&edit.offset(1)==0);
 assert(edit.wheel(1,-120)&&edit.offset(1)==3&&edit.offset(0)==3);
 edit.scroll(0,0);edit.scroll(1,0);
 // Check that incremental paint and an independent full pass match exactly.
 changed();compose();dirty=false;
 auto checkPatch=[](){
    compose();assert(patchCount>0);
    std::vector<unsigned> pixels(surfacePixels,surfacePixels+W*H);
    render(*rendered,state);
    if(memcmp(pixels.data(),surfacePixels,sizeof surfacePixels)){
       FILE* f=nullptr;_wfopen_s(&f,L"army-diff.txt",L"wb");
       if(f){
          int cnt=0;
          for(int i=0;i<W*H;i++)if(pixels[i]!=surfacePixels[i]){
             if(cnt<6)fprintf(f,"hover=%d x=%d y=%d old=%x new=%x\\n",state.hover,i%W,i/W,pixels[i],surfacePixels[i]);
             ++cnt;
          }
          fprintf(f,"total=%d",cnt);fclose(f);
       }
       assert(false);
    }
    dirty=false;
 };
 state.hover=army::Pick+4;changed(true,true);checkPatch();
 state.hover=army::Select+1;changed(true,true);checkPatch();
 for(int pane:{0,1}){
    assert(edit.wheel(pane,-120));scrolled();checkPatch();
    assert(edit.scroll(pane,0));scrolled();checkPatch();
 }
 state.hover=-1;changed(true,true);checkPatch();
 auto click=[](int x,int y,int expected){int a=state.hit(x,y);assert(a==expected);actOn(a);};
 click(155,196,army::Select);
 click(661,196,army::Pick);
 assert(edit.selected==53&&edit.appointed==1);
 click(650,238,army::Pick+1);
 assert(edit.selected==54&&edit.appointed==2);
 click(110,195,army::Select);click(363,110,army::Switch);
 auto first=edit.plan.plan[52];
 click(110,236,army::Select+1);assert(edit.plan.plan[53]==first);
 click(1091,751,army::Revert);assert(edit.plan.plan[52]==first);
 click(711,114,army::Filter+1);
 click(594,199,army::Mark);click(594,242,army::Mark+1);
 assert(edit.marked.size()==2);
 assert(png(L"ArmyEdit.png"));
 click(1235,114,army::Fill);
 assert(edit.free==44&&edit.appointed==4&&!state.b.office[52].who);
 click(1301,752,army::Review);
 assert(edit.review&&state.estimate.quote.proof&&png(L"ArmyReview.png"));
 actOn(Back);assert(!edit.review&&state.mode==army::mode);
 actOn(Back);assert(edit.discard);
 actOn(army::Return);assert(!edit.discard&&edit.appointed==4);
 actOn(army::Review);actOn(army::Commit);
 assert(!state.mode&&state.b.office[52].who==first&&state.b.office[55].who);
 actOn(army::Enter);actOn(army::Remove);assert(edit.removed==1);actOn(Back);actOn(army::Discard);
 assert(state.b.office[52].who==first&&!state.mode);
 demoStart();
}