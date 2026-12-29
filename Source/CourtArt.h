// Original ink landscape, cloud ornament and metalwork for the court.
// Cache the painting as raw pixels. No handles survive the GDI+ session.
 void corners(RectI r,int d,C c){
   for(int i:{-1,1})for(int j:{-1,1}){
     int x=i>0?r.x:r.x+r.w,y=j>0?r.y:r.y+r.h;
     line(x,y,x+d*i,y,c,2);line(x,y,x,y+d*j,c,2);
     line(x+4*i,y+4*j,x+4*i,y+(d-3)*j,c);
     line(x+4*i,y+4*j,x+(d-3)*i,y+4*j,c);
     if(d>12)gem(x+8*i,y+8*j,2,c);
   }
 }
 void rule(int x,int y,int x2,C color){
   int m=(x+x2)/2;
   line(x,y,m-9,y,color);line(m+9,y,x2,y,color);
   gem(m,y,4,color);gem(m-7,y,2,color);gem(m+7,y,2,color);
 }
 void scrollwork(int x,int y,int s,C color){
   Pen p(Color(color),1.25f);
   g.DrawBezier(&p,x,y,x+14*s,y-14,x+32*s,y-8,x+42*s,y-7);
   g.DrawBezier(&p,x+42*s,y-7,x+65*s,y-4,x+77*s,y-27,x+53*s,y-26);
   g.DrawBezier(&p,x+53*s,y-26,x+33*s,y-26,x+37*s,y-11,x+51*s,y-13);
   g.DrawBezier(&p,x+51*s,y-13,x+61*s,y-15,x+54*s,y-22,x+49*s,y-19);
   g.DrawBezier(&p,x+24*s,y-9,x+40*s,y-14,x+34*s,y-37,x+63*s,y-31);
   g.DrawBezier(&p,x+63*s,y-31,x+79*s,y-29,x+76*s,y-3,x+102*s,y-6);
   line(x+29*s,y-2,x+109*s,y-2,color);
   line(x+57*s,y+2,x+86*s,y+2,color);
 }
 // Match the upper and lower wash of the native list without a yellow overlay.
 void sheet(RectI r){
   if(dialogInk){box(r,0xFF202522);return;}
   int n=r.h*2/5;
   box(r,officePaper);
   if(n>0){
      grad({r.x,r.y,r.w,n},officeTop,officePaper);
      grad({r.x,r.y+r.h-n,r.w,n},officePaper,officeBottom);
   }
 }
 void columnFace(RectI r){
   if(dialogInk){box(r,0xFF353932);return;}
   const int n=r.h/2;
   grad({r.x,r.y,r.w,n},0xFFDDE1E0,0xFFC6C6BA);
   grad({r.x,r.y+n,r.w,r.h-n},0xFFC6C6BA,0xFFE2DDBF);
 }
 void shuBanner(RectI r){
   int n=std::max(1,r.h/3);
   box(r,shuFlag);
   box({r.x,r.y,r.w,n},shuFlagTop);
   grad({r.x,r.y+n,r.w,n},shuFlagTop,shuFlag);
 }
 void lacquer(RectI r,bool on,bool hot,bool enabled,bool danger=false){
   if(dialogInk){
      C color=!enabled?0xFF30332D:danger?(hot?0xFF9D5034:0xFF753D2E):hot?(enamel()):on?(enamel()):0xFF393A32;
      box(r,color);rect(r,!enabled?0xFF56584E:hot||on?0xFFE4C889:0xFF857A60);return;
   }
   bool focus=enabled&&(hot||on);
   C rim=enabled?(danger?0xFF873521:focus?0xFF5F4723:0xFF776747):0xFF9F9582;
   C first=!enabled?0xFFD2D1C4:danger?(hot?0xFFFFD7B1:0xFFE8C9B4):on?(hot?0xFFFFEE9E:0xFFFFE77A):hot?0xFFFFF6C6:0xFFFFEEC0;
   C last=!enabled?0xFFBDBBAF:danger?(hot?0xFFDE8256:0xFFD3967D):on?0xFFEDC04E:hot?0xFFEBD584:0xFFD8AF68;
   box({r.x+1,r.y+2,r.w,r.h},0x524D3211);
   if(enabled&&!danger&&!focus)columnFace(r);else grad(r,first,last);
   rect(r,rim,focus?2:1);
   line(r.x+2,r.y+2,r.x+r.w-2,r.y+2,enabled?0xD9FFFFEA:0x55FFF7D6);
   line(r.x+2,r.y+r.h-2,r.x+r.w-2,r.y+r.h-2,0x465A3E18);
   if(enabled&&r.h>=43)corners({r.x+2,r.y+2,r.w-4,r.h-4},8,focus?0xFF6D4214:0xAC916228);
 }
 void command(RectI r,S text,int type,bool hot,bool enabled){
   lacquer(r,false,hot,enabled,type==1);
   C c=enabled?(type==1?0xFF752916:0xFF4E3619):disabledInk;
   int x=r.x+35,y=r.y+r.h/2;
   if(type<=1){
     ring(x-5,y-6,5,c,2);
     Pen p(Color(c),2.0f);g.DrawArc(&p,x-14,y+1,18,18,180,180);
     line(x+5,y+3,x+15,y+3,c,2);if(!type)line(x+10,y-2,x+10,y+8,c,2);
   }else if(type==2){
     rect({x-9,y-11,17,22},c);line(x-5,y-11,x-5,y+11,c);
     for(int i:{-6,0,6})line(x-12,y+i,x-7,y+i,c,2);
     line(x-2,y-5,x+5,y-5,c);line(x-2,y-1,x+4,y-1,c);
   }else{
     txt(L"Esc",r.x+16,y-13,39,25,14,c,1,true);
     rect({r.x+16,y-12,39,24},c);
   }
   txt(text,r.x+55,r.y-1,r.w-66,r.h,19,enabled?ink:disabledInk,1,true);
 }
 void seal(int x,int y,bool wei,bool isWu=false,bool isHan=false){
   rect({x-1,y-1,64,64},0xFF473D32,2);
   if(isHan)grad({x,y,62,62},0xFF895099,0xFF472355);
   else if(isWu)grad({x,y,62,62},0xFFB44228,0xFF6F231A);
   else if(wei){
      box({x,y,62,62},0xFF164984);box({x,y,62,20},0xFF102C59);
      grad({x,y+20,62,20},0xFF102C59,0xFF164984);
   }else shuBanner({x,y,62,62});
   rect({x,y,62,62},0xFF644E28);
   rect({x+4,y+4,54,54},0xFFD6BF7B);corners({x+3,y+3,56,56},10,0xFFE0C478);
   txt(isHan?L"漢":isWu?L"吳":wei?L"魏":L"蜀",x+1,y+1,61,63,39,sealLetter,1,true,true);
 }
 void panelFrame(RectI r){
   if(dialogInk){sheet(r);rect(r,0xFFBDA574,2);return;}
   sheet(r);
   rect(r,0xFF514031,2);rect({r.x+5,r.y+5,r.w-10,r.h-10},0xAA7F704F);
   corners({r.x+4,r.y+4,r.w-8,r.h-8},17,gold);
 }
 void drawRanks(int tier){
   for(int j=0;j<5;++j){
     int x=224+j*109,y=650;
     bool now=j==tier,done=j<tier;
     Point pts[]={{x,y},{x+95,y},{x+107,y+20},{x+95,y+40},{x,y+40},{x+11,y+20}};
     LinearGradientBrush b(Point(x,y),Point(x,y+40),Color(now?0xFFFFDD79:done?0xFFE3E6D7:0xFFD3D3C5),
       Color(now?0xFFE69C2E:done?0xFFCDCCB7:0xFFBFBEAF));
     g.FillPolygon(&b,pts,6);Pen p(Color(now?0xFF865519:done?0xFFA78347:0xFFB09C72),1.f);g.DrawPolygon(&p,pts,6);
     txt(titles::title[j],x+7,y-1,92,40,j?20:16,now?ink:done?white:sub,1,now);
   }
 }
 void landscape(RectI area){
   static constexpr int w=988,h=441;
   static std::vector<C> pixels=[](){
      std::vector<C> px(w*h);
      unsigned seed=189156u;
      auto randn=[&](int a){seed=seed*1664525u+1013904223u;return int((seed>>8)%a);};
      auto val=[](int n){return std::clamp(n,0,255);};
      for(int y=0;y<h;y++){
        for(int x=0;x<w;++x){
          float side=std::abs(x-494)/494.f;
          int n=randn(5)-2+int(2*sin(y*.056)+sin(.035*x+.11*y))-int(side*side*10+7.f*y/h);
          px[y*w+x]=0xFF000000u|(val(219+n)<<16)|(val(222+n)<<8)|val(205+n);
        }
      }
      Bitmap canvas(w,h,w*4,PixelFormat32bppARGB,(BYTE*)px.data());
      Graphics a(&canvas);a.SetSmoothingMode(SmoothingModeAntiAlias);
      SolidBrush sun(Color(0xA2C97855));a.FillEllipse(&sun,734,64,54,54);
      // Ink-wash crags leave a band of river mist in the middle distance.
      for(int k=0;k<4;k++){
        int y0=165+63*k;
        std::vector<Point> ridge{{0,h}};double wave=0;
        for(int x=0;x<w;++x){
          double u=x*.006+k*5.83;
          wave=wave*.82+.43*(randn(17)-8);
          int y=y0+int(38*sin(u*1.45)+21*sin(u*4.4+1)+10*cos(u*9.8)+5*sin(u*24)+wave-45*std::abs(x-494)/494.);
          ridge.emplace_back(x,y);
        }
        ridge.emplace_back(w,h);
        LinearGradientBrush wash(Point(0,y0-106),Point(0,y0+119),Color(0x60344746u+k*0x13000000u),Color(0x041F4141));
        wash.SetWrapMode(WrapModeTileFlipY);
        a.FillPolygon(&wash,ridge.data(),int(ridge.size()));
        Pen hair(Color(0x15344745),1.f);
        for(int x=0;x<w;x+=1+randn(4)){
          auto pt=ridge[x+1];int d=9+randn(42);
          a.DrawLine(&hair,pt.X,pt.Y+2,pt.X-d/3,pt.Y+d);
        }
      }
      for(int k=0;k<80;k++){
        int x=randn(w),y=180+randn(260);Pen mist(Color(0x27FFF2D9),float(randn(2)+1));
        a.DrawLine(&mist,x,y,x+24+randn(175),y);
      }
      for(int i=0;i<8;i++){
        int x=185+i*14,y=93+int(9*sin(i*.85))-i*3;
        Pen brush(Color(0xB3354343),1.15f);a.DrawBezier(&brush,x-6,y-3,x-4,y-4,x-1,y-2,x,y);
        a.DrawBezier(&brush,x,y,x+2,y-3,x+5,y-6,x+8,y-5);
      }
      // Small lookout and cedars on the right bank.
      SolidBrush pigment(Color(0xA82F4242));Pen stem(Color(0x9A253E42),1.35f);
      for(int i=0;i<3;i++){
        int x=880,y=100+i*17,d=20+5*i;
        Point roof[]={{x-d,y-4},{x-d+6,y-2},{x-6,y-8},{x,y-13},{x+6,y-8},{x+d-6,y-2},{x+d,y-4},{x+d-5,y+2},{x-d+5,y+2}};
        a.FillPolygon(&pigment,roof,9);a.FillRectangle(&pigment,x-8,y,16,12);
        for(int j:{-1,1})a.DrawLine(&stem,x+j*(d-10),y,x+j*(d-10),y+12);
      }
      a.DrawLine(&stem,880,76,880,94);
      for(int i=0;i<34;i++){
        int x=799+randn(215),y=144+(880-x)*(880-x)/260+randn(21);
        int length=16+randn(46);
        a.DrawLine(&stem,x,y,x-3,y+length);
        for(int k=0;k<8;k++){
          int q=2+k/2+randn(5),yy=y+k*3;
          Point b[]={{x-q,yy+5},{x,yy-2},{x+q,yy+4},{x,yy+3}};
          a.FillPolygon(&pigment,b,4);
        }
      }
      return px;
   }();
   Bitmap image(w,h,w*4,PixelFormat32bppARGB,(BYTE*)pixels.data());
   g.DrawImage(&image,area.x,area.y,area.w,area.h);
   rect(area,0xFF887456,2);rect({area.x+4,area.y+4,area.w-8,area.h-8},0x886A5236);
   corners({area.x+3,area.y+3,area.w-6,area.h-6},16,0xFF665234);
 }


