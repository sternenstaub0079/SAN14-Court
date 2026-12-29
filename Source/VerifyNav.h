// Check the partial painter, including scaled output, against a cold frame.
// These scenes use in-memory records. No game window or disk saves.
static void verifyNavigation(){
 auto original=state;auto record=saved[0];
 static BoardScaler partial,full;
 const int sw=1600,sh=900;
 const RectI dest{0,0,sw,sh};
 std::vector<unsigned> src(W*H),a(sw*sh),b(sw*sh),display(sw*sh);
 Bitmap clean(W,H,W*4,PixelFormat32bppPARGB,(BYTE*)src.data());
 int phase=0;
 auto compare=[&](){
   auto touched=compose();
   render(clean,state);
   assert(scaleBoard(partial,a.data(),sw,sh,dest,touched));
   assert(full.blit(src.data(),b.data(),sw,sh,dest,{0,0,W,H}));
   RECT box=updateBounds(dest,sw,sh,touched);
   assert(box.left>=0&&box.top>=0&&box.right<=sw&&box.bottom<=sh);
   for(int y=box.top;y<box.bottom;++y)
      memcpy(display.data()+y*sw+box.left,a.data()+y*sw+box.left,4*(box.right-box.left));
   assert(display==a);
   if(memcmp(src.data(),surfacePixels,sizeof surfacePixels)||a!=b){
      size_t j=0;while(j<src.size()&&src[j]==surfacePixels[j])++j;
      size_t i=0;while(i<a.size()&&a[i]==b[i])++i;
      FILE* log=nullptr;_wfopen_s(&log,L"nav-failed.txt",L"wb");
      if(log){fprintf(log,"step %d side %d rank %d tab %d index %d hover %d mode %d source %zu,%zu dest %zu,%zu",phase,int(state.b.isWei()),state.b.tier,state.tab(),state.index,state.hover,state.mode,j%W,j/W,i%sw,i/sw);fclose(log);}
      assert(false);
   }
   ++phase;
 };
 for(int side=0;side<2;side++){
   if(side)demoWei();else demoStart();
   changed();compare();
   for(int cycle=0;cycle<2;++cycle){
      for(int t:{1,2,3,5,0,4}){
        state.hover=Tab+t;changed(true);compare();
        actOn(Tab+t);compare();
        if(!cycle&&t==0){
          for(int h:{int(Automatic),int(ReleaseTab),int(ReleaseAll),int(Records),int(Back),-1}){
             state.hover=h;changed(true);compare();
          }
        }
        state.hover=Post+(state.military()?state.index/16*16+2:2);changed(true);compare();
        state.hover=-1;changed(true);compare();
      }
      for(int page:{0,1,2,1,0}){
         if(state.scrollTo(page))scrolled();compare();
         state.hover=Post+page*16+4;changed(true);compare();
      }
      actOn(152);compare();actOn(151);compare();
      // Coalesced wheel events and tab-to-card hover jumps.
      if(state.scrollTo(1))scrolled();
      if(state.scrollTo(0))scrolled();
      compare();
      state.hover=Post+2;changed(true);compare();
      state.hover=Tab+1;changed(true);compare();
      state.hover=Post+1;changed(true);compare();
      // A different snapshot must never reuse the previous officer labels.
      const auto oldBook=state.b;
      for(auto& p:state.b.men)p.name=L"새 명단";
      state.refresh();changed();compare();
      for(int page:{1,2,1,0}){if(state.scrollTo(page))scrolled();compare();}
      state.b=oldBook;state.refresh();changed();compare();
      actOn(Tab+3);actOn(Tab+4);compare();
      if(side){actOn(King);actOn(Yes);previewMessage={};}
      else actOn(TestRank);
      changed();compare();
   }
 }
 // Horizontal vectorization must be bit-exact at odd boundaries and edges.
 for(int width:{1,3,10,511,1366,1440,1537,1600,1920,2143,2560,3840,8192}){
   static BoardScaler test;
   std::vector<unsigned> target(width);
   assert(test.blit(src.data(),target.data(),width,1,{0,0,width,1},{0,0,W,H}));
   for(int l:{0,1,3,12}){
     int r=width-(l==3);if(r<=l)continue;
     std::fill(target.begin(),target.end(),0);
     test.horizontal(target.data(),src.data()+W*365,l,r);
     for(int x=0;x<width;x++){
       auto p=test.xs[x];auto row=src.data()+W*365;
       assert(target[x]==(x<l||x>=r?0u:BoardScaler::mix(row[p.a],row[p.b],p.t)));
     }
   }
 }
 state=original;saved[0]=record;canReuse=false;
}

