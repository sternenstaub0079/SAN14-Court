// Static, original artwork for the three beats of the court ritual.
 void proclamation(const Model& m){
    const auto& e=m.ceremony;const int w=e.realm,j=e.step;
    green=w==0;plum=w==3;crimson=w==2;
    const S ruler=e.king, name=kingdoms::list[e.country].name;
    const S speaker=e.envoy[0]?e.envoy:L"백관 대표";
    static constexpr const wchar_t* audience[]={
      L"한실의 옛 신하들이 전하를 바라보고 있사옵니다.",
      L"중원의 여러 고을에서 한뜻으로 표문을 올렸사옵니다.",
      L"강동의 장수들과 백성이 함께 옥새를 받들고 왔사옵니다.",
      L"신들이 전하를 모시고 단을 쌓아 하늘에 고하고자 하옵니다."};
    static constexpr const wchar_t* oath[]={
      L"한실을 잇고 난세에 흩어진 백성을 다시 모으리라.",
      L"중원에 새 법도를 세워 오랜 전란에 지친 백성을 쉬게 하리라.",
      L"장강을 지키고 강동의 백성과 더불어 이 나라를 세우리라.",
      L"천하가 아직 갈라져 있으나 이제 짐이 스스로 제위에 오르노라."};
    static constexpr const wchar_t* chapter[]={L"권진",L"즉위",L"반포"};
    static constexpr const wchar_t* go[]={L"옥새를 받들다",L"조서를 내리다",L"확인"};
    const auto num=[](int x){return std::to_wstring(x);};
    const auto date=num(e.date/10000)+L"년 "+num(e.date/100%100)+L"월 "+num(e.date%100)+L"일";
    const C metal=0xFFBE995A,bronze=0xFF886D41;
    g.Clear(Color(0xA00B0D12));g.SetSmoothingMode(SmoothingModeAntiAlias);
    grad({184,81,1072,648},0xFF28251F,0xFF0C1218);
    rect({184,81,1072,648},metal,2);rect({191,88,1058,634},bronze);
    corners({190,87,1060,636},27,silk);
    grad({198,95,1044,293},enamel(),0xFF24222A);
    // Distant sun, mountain ridges, tiled eaves and palace steps.
    const int horizon=299,sun=273-24*j;
    for(int i=3;i>0;i--){
       SolidBrush haze(Color(0x0DFFCF85));int radius=72+27*i;
       g.FillEllipse(&haze,720-radius,sun-radius,radius*2,radius*2);
    }
    SolidBrush disc(Color(0xFFEBC78E));g.FillEllipse(&disc,652,sun-68,136,136);
    auto poly=[&](C c,std::initializer_list<Point> a){SolidBrush brush{Color(c)};g.FillPolygon(&brush,a.begin(),int(a.size()));};
    for(int side: {-1,1}){
       auto x=[&](int i){return 720+side*i;};
       poly(0xA51A2329,{{x(522),229},{x(414),268},{x(340),243},{x(216),302},{x(160),278},{720,331},{720,388},{x(522),388}});
       poly(0xFF14202A,{{x(522),277},{x(412),312},{x(340),276},{x(316),280},{x(199),338},{720,356},{720,388},{x(522),388}});
       for(int k=0;k<2;++k){
          int d=288+110*k,y=horizon+12*k;
          box({x(d)-49,y,98,70},0xFF111820);
          for(int z=-40;z<=40;z+=20)line(x(d+z),y,x(d+z),y+53,0xFF805D37,2);
          poly(0xFF0D151D,{{x(d-73),y-11},{x(d-54),y-7},{x(d-29),y-14},{x(d),y-34},{x(d+29),y-14},{x(d+54),y-7},{x(d+73),y-11},{x(d+52),y+4},{x(d-52),y+4}});
          line(x(d-52),y+3,x(d+52),y+3,bronze);gem(x(d),y-34,3,silk);
       }
       box({std::min(x(522),x(141)),351,381,37},0xFF10161C);
       line(x(522),351,x(141),351,bronze);
       for(int i=0;i<=8;i++){line(x(505-43*i),335,x(505-43*i),352,bronze,2);gem(x(505-43*i),335,2,metal);}
    }
    box({609,276,222,77},0xFF18191B);
    for(int i=-100;i<=100;i+=25)line(720+i,279,720+i,349,0xFFA46E40,4);
    for(int k=0;k<2;++k){
       int d=155-32*k,y=274-37*k;
       poly(0xFF101A21,{{720-d,y-13},{720-d+26,y-5},{688,y-34},{752,y-34},{720+d-26,y-5},{720+d,y-13},{720+d-21,y+7},{720-d+21,y+7}});
       line(720-d+21,y+6,720+d-21,y+6,metal,2);line(684,y-34,756,y-34,silk,2);
    }
    for(int k=0;k<7;k++){int d=131+k*8;box({720-d,346+k*6,2*d,6},0xFF14191E);line(720-d,346+k*6,720+d,346+k*6,bronze);}
    poly(enamel(),{{689,346},{751,346},{775,388},{665,388}});
    seal(239,128,w==1,w==2,w==3);
    textAt(accession::title[w],323,158,215,35,snow);
    line(536,142,536,174,metal);
    textAt(ruler,556,158,280,26,silk);
    textAt(date,851,140,346,20,snow,2);
    textAt(e.city,878,175,319,22,silk,2);
    line(198,388,1242,388,metal,2);
    grad({198,390,1044,326},0xFF202327,0xFF11161C);
    for(int k=0;k<3;k++){
       int x=581+139*k;
       if(k)line(x-91,432,x-48,432,bronze);
       textAt(chapter[k],x-49,432,98,20,j==k?silk:0xFFB0ADA4,1);
       if(k==j)gem(x,457,4,silk);
    }
    textAt(j==0?speaker:j==1?ruler:L"사관",249,493,942,25,accent(),1);
    const int jong=name.empty()?0:(name.back()-0xAC00)%28;
    const S particle=jong?L"을":L"를";
    S first=j==0?audience[w]:j==1?oath[w]:ruler+(w==3?L", 황제를 자칭하다.":L", 황제의 자리에 오르다.");
    S second=j==0?L"부디 제위에 오르시어 천하의 뜻을 받으소서.":j==1?L"오늘부터 이 나라를 「"+name+L"」"+(jong?L"이라":L"라")+L" 부르라.":L"천하에 조서를 내려 새 국호 「"+name+L"」"+particle+L" 선포했다.";
    if(name.empty()&&j!=0)second=j==1?L"백관은 예를 갖추어 하늘에 고하라.":L"이제 새 나라의 국호를 정할 때입니다.";
    textAt(first,230,546,980,27,snow,1);textAt(second,230,590,980,25,snow,1);
    const auto r=accession::next;bool hot=m.hover==accession::advance;
    grad(r,hot?0xFF986934:enamel(),0xFF171C24);rect(r,hot?silk:metal);corners(r,9,silk);
    atBox(name.empty()&&j==2?L"국호 선택":e.ai&&j<2?L"다음":go[j],r,22,silk);
 }
