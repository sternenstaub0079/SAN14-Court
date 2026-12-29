// Shared ink, tiles and labels. Paint uses the same private face for every panel.
 static constexpr C champagne=0xFFF8D394;
 bool green=false;
 void inscription(const S& text,RectI area,int size,C tint,int depth=0,bool strong=true,int align=1) {
   if(text.empty()||area.w<1||area.h<1||hiddenByChooser(area.x,area.y,area.w,area.h))return;
   if(lettering::cache.print(g,bodyFont,text,{area.x,area.y-1,area.w,area.h},std::min(47,size),tint,align,true))return;
   strong=true;
   StringFormat fmt(StringFormat::GenericTypographic());
   fmt.SetAlignment(align==1?StringAlignmentCenter:align==2?StringAlignmentFar:StringAlignmentNear);
   fmt.SetLineAlignment(StringAlignmentCenter);
   fmt.SetFormatFlags(StringFormatFlagsNoWrap);
   fmt.SetTrimming(StringTrimmingEllipsisCharacter);
   RectF r(REAL(area.x),REAL(area.y)-1,REAL(area.w),REAL(area.h));
   // Fit unusually long names. Measure at most once per label, never per shadow pass.
   int sz=std::min(47,size);
   auto face=[&](int n){
      auto& f=fonts[0][strong][n];
      if(!f)f=std::make_unique<Font>(bodyFont,REAL(n),strong&&bodyFont->IsStyleAvailable(FontStyleBold)?FontStyleBold:FontStyleRegular,UnitPixel);
      return f.get();
   };
   Font* f=face(sz);
   if(int(text.size())*(sz+2)>=area.w-2){
      RectF z{};
      if(g.MeasureString(text.c_str(),-1,f,PointF(),&fmt,&z)==Ok&&z.Width>area.w)
         f=face(std::max(12,int(sz*(area.w-1)/z.Width)));
   }
   auto drawAt=[&](int dx,int dy,C color){
      auto loc=r;loc.X+=REAL(dx);loc.Y+=REAL(dy);
      SolidBrush brush{Color(color)};g.DrawString(text.c_str(),-1,f,loc,&fmt,&brush);
   };
   if(depth==2){
      drawAt(0,2,0x9F021321);
      drawAt(-1,0,0x97051B2A);drawAt(1,0,0x97051B2A);
      drawAt(0,-1,0x8B051B2A);drawAt(0,1,0xD1031420);
   }else if(depth==1)drawAt(0,1,0xBD061C2A);
   drawAt(0,0,tint);
 }
 void tile(RectI r,bool on){
   if(on){
     if(green)grad(r,0xFF427711,0xFF558924);else grad(r,0xFF578BD2,0xFF257888,false);
     rect(r,0xFF725831,3);
     rect(r,0xFFFFD994,2);
     rect({r.x+3,r.y+3,r.w-6,r.h-6},0xC4FFEAB7);
   }else{
     if(green)shuBanner(r);else grad(r,0xFF375F92,0xFF12353F,false);
     rect(r,0xFF786B50,2);
     rect({r.x+1,r.y+1,r.w-2,r.h-2},0xCDA99A78);
     rect({r.x+3,r.y+3,r.w-6,r.h-6},green?0x92E0C478:0x457FA7BA);
   }
 }
 void lit(const S& name,int x,int y,int w,int h,int sz,C tint,bool bold=true){
    inscription(name,{x,y,w,h},sz,tint,1,bold);
 }
 void placard(RectI r,const S& title){
   tile(r,false);
   inscription(title,r,20,champagne,1);
 }
 void seatCard(const Model& m,int i){
    const auto& b=m.b;
    const auto r=m.cardRect(i);
    if(!r.w||!r.h||hiddenByChooser(r.x,r.y,r.w,r.h))return;
    const int k=m.views()[m.group].seats[i],mid=r.y+r.h/2,h=r.h/2;
    const auto& post=b.office[k];
    const auto* p=b.get(post.who);
    const bool on=i==m.index||m.hover==Post+i,dual=p&&p->extra,held=p&&b.suspended(k);
    const bool locked=!post.open&&!p;
    if(!m.military())box({r.x+2,r.y+4,r.w,r.h},0x7600070D);
    tile(r,on);
    if(locked&&!on)box({r.x+2,r.y+2,r.w-4,r.h-4},0x640B141B);
    if(on)for(int edgeX:{r.x+2,r.x+r.w-2}){
       gem(edgeX,mid,5,0xFF765D39);gem(edgeX,mid,4,0xFFFFE2A6);
    }
    const int pad=std::max(19,r.w/7);
    line(r.x+pad,mid,r.x+r.w-pad,mid,green?(on?0xFFE8DFAE:0xFF88965B):(on?0xFFC6D9CC:0xFF707A7B));
    const int gap=dual?24:0;
    lit(b.title(k),r.x+5,r.y+1,r.w-10-gap,h-1,m.isChief(i)?22:20,
        on?0xFFFFF5D1:locked?0xFFD3CBBB:champagne);
    if(dual){
       RectI badge{r.x+r.w-29,r.y+(h-19)/2,20,19};
       box(badge,0xD5242A21);rect(badge,champagne);
       inscription(L"겸",badge,14,champagne);
    }
    RectI row{r.x+5,mid,r.w-10,h-1};
    if(p){
       inscription(p->name+(held?L" · 보류":L""),row,held?18:22,held?0xFFF7D6AE:0xFFFFFFFF,2);
    }else{
       S desc=!b.ok?L"확인 불가":locked?S(titles::title[b.need(k)])+L" 필요":L"공석";
       inscription(desc,row,locked?16:17,green?0xFFD1D9B9:0xFFC0D0D9,1,false);
    }
 }
 void weiSplitHeader(const Model& m){
    const auto& b=m.b;
    for(int j:{0,9})placard({j?780:56,190,90,36},m.divisionAt(j));
    const bool central=m.tab()==0;
    const int count=central?headquarters::centralRoster(b).count:headquarters::collect(b,2).count;
    const int total=central?headquarters::centralSeats:headquarters::capacity(2,true);
    const int pts=(count*1000+total/2)/total;
    const auto n=[](int v){return std::to_wstring(v);};
    const S pct=n(pts/10)+(pts%10?L"."+n(pts%10):S())+L"%";
    if(central){
       inscription(L"충원  "+n(count)+L" / "+n(total),{175,188,128,42},18,ink);
       for(int i=0;i<total;++i)box({321+18*i,203,15,9},i<count?0xFF254B77:0x475F513A);
       inscription(pct,{549,188,84,42},17,0xFF143F42);
    }else{
       inscription(n(count)+L" / "+n(total),{150,188,75,42},17,ink);
       inscription(pct,{223,188,73,42},16,0xFF143F42);
       line(298,196,298,215,0xFF516066);
       inscription(headquarters::caption(b,2),{307,188,439,42},16,ink);
    }
 }
