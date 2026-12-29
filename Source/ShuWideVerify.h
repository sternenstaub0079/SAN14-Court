{
 const auto oldCanvas=canvas;
 static BoardScaler actual,reference;
 for(int width:{2560,3440,3840}){
    const int height=width==2560?1080:width==3440?1440:1600;
    canvas=courtCanvas(width,height,true,false);
    assert(canvas.w*9==canvas.h*16&&canvas.x>0);
    if(width==3440)assert(canvas.x==440&&canvas.w==2560&&!canvas.y);
    std::vector<unsigned> frame(size_t(width)*height);
    assert(scaleBoard(actual,frame.data(),width,height,canvas,{0,0,W,H},true));
    for(int y=0;y<height;y++){
       assert(frame[y*width+canvas.x-1]==0xFF090D0Cu);
       assert(frame[y*width+canvas.x+canvas.w]==0xFF090D0Cu);
    }
    const int py=canvas.y+517*canvas.h/H;
    assert(target(MAKELPARAM(canvas.x-1,py))==-1&&target(MAKELPARAM(canvas.x+canvas.w,py))==-1);
    assert(target(MAKELPARAM(canvas.x+1300*canvas.w/W,py))==Post+7);
 }
 canvas=oldCanvas;
 const Book initial=state.b;
 actOn(Tab+5);compose();actOn(HanChoose);compose();
 assert(state.shuChief()&&state.rowCount()==16&&state.limit()==4&&state.offset==0);
 assert(state.hit(1296,176)==Cancel&&state.hit(1396,330)==ScrollBar);
 assert(state.hit(562,518)==HanSelect+7&&state.hit(778,662)==HanSelect+8);
 assert(png(L"ShuChief.png"));
 const int sw=2560,sh=1080;const auto box=courtCanvas(sw,sh,true,false);
 std::vector<unsigned> fast(sw*sh),fresh(sw*sh);
 assert(scaleBoard(actual,fast.data(),sw,sh,box,{0,0,W,H},true));
 auto checkFrame=[&](){
    const auto patch=compose();
    assert(scaleBoard(actual,fast.data(),sw,sh,box,patch,true));
    canReuse=false;compose();
    assert(scaleBoard(reference,fresh.data(),sw,sh,box,{0,0,W,H},true));
    assert(fast==fresh);
 };
 for(int a:{HanSelect+7,HanSelect+8,-1,int(ScrollBar),int(Cancel),-1}){
    state.hover=a;changed(true,true);checkFrame();
 }
 assert(state.wheel(-120)&&state.offset==3);scrolled();checkFrame();
 assert(state.dragTo(685,0)&&state.offset==4);scrolled();checkFrame();
 assert(state.hit(995,663)==HanSelect+state.roll.row[15].idx);
 assert(state.wheel(120)&&state.offset==1);scrolled();checkFrame();
 assert(state.scrollTo(0));scrolled();compose();
 actOn(state.hit(562,518));assert(!state.wait&&state.shuChief()&&state.b.head==52);
 actOn(Back);assert(!state.mode&&state.b.head==52);
 actOn(HanChoose);assert(state.hit(778,662)==HanSelect+8);
 state.press(state.hit(778,662));assert(state.req.to==120&&state.wait);
 Book sample=initial;
 for(int i=0;i<6;i++){
   const wchar_t* people[]={L"엄안",L"왕보",L"마량",L"손건",L"미축",L"손례"};
   Man man{4300+i,0,4100,97,true,people[i]};
   for(int z=0;z<5;z++)man.stats[z]=86-i*6+z;
   sample.men.push_back(man);
 }
 sample.sortList();state.receive(sample,true);state.selectGroup(3);changed();compose();
 actOn(Post+8);assert(state.mode==1&&state.shuList());
 assert(state.hit(643,152)==SortHeader+OfficeCol&&state.hit(731,152)==SortHeader+FitCol);
 assert(!state.candidateHeader(MethodCol).w&&state.candidateHeader(OfficeCol).w==419);
 actOn(OnlyIdle);assert(state.pool.size()>=6);changed();compose();
 for(int i=0;i<6;i++){
    assert(state.b.get(state.pool[i])->idle());
    for(int y=184+i*40+5;y<184+i*40+34;y++)for(int x=300;x<700;x++)
       assert(surfacePixels[y*W+x]==surfacePixels[y*W+299]);
 }
 actOn(AllPeople);changed();assert(png(L"ShuCandidates.png"));
 actOn(SortHeader+OfficeCol);assert(state.sortColumn==OfficeCol);
 actOn(Back);state.receive(initial,true);state.selectGroup(3);changed();compose();
}
