// A single edit surface. Hover updates repaint only affected opaque row strips.
 void armyRow(const Model& m,int side,int j){
    g.SetSmoothingMode(SmoothingModeNone);
    const auto& e=m.editor;const auto& b=e.draft;
    auto r=army::row(side!=0,j);int y=r.y+20,i=e.offset(side)+j;
    const bool active=!m.editor.discard;
    int h=active?m.hover:-1;
    C base=i%2?0xFF1B2221:0xFF151C1B;
    bool hot=h==(side?army::Pick:army::Select)+j||(side&&h==army::Mark+j);
    box(r,hot?0xFF354039:base);
    if(i>=e.length(side))return;
    if(!side){
       int k=e.slots[i];auto p=b.get(b.office[k].who);
       bool selected=k==e.selected,changed=m.b.office[k].who!=b.office[k].who;
       if(selected){box(r,enamel());rect({r.x+1,r.y+1,r.w-2,r.h-2},silk);}
       if(changed)box({r.x+2,r.y+5,4,30},silk);
       textAt(std::to_wstring(band(b.realm(),k)),40,y,47,17,selected?snow:grey,1);
       textAt(b.title(k),96,y,162,19,selected?snow:silk);
       textAt(p?p->name:S(L"공석"),263,y,126,19,p?snow:accent());
       if(k==b.head)textAt(L"개부",361,y,51,15,silk);
       int cap=commandLimit::bySeat(b.realm(),k);
       textAt(digits(cap),412,y,106,19,snow,2);
    }else{
       const auto& p=b.men[e.people[i]];
       bool mark=e.checked(p.id),here=e.selected&&b.office[e.selected].who==p.id;
       if(mark||here){box(r,hot?0xFF3D5149:enamel());box({575,r.y,4,40},mark?silk:accent());}
       if(p.idle()&&p.measured()){
          RectI check{588,y-10,20,20};
          rect(check,h==army::Mark+j?silk:grey);
          if(mark){line(592,y,597,y+5,silk,3);line(597,y+5,605,y-6,silk,3);}
       }else textAt(L"·",580,y,35,20,grey,1);
       textAt(p.name,624,y,120,19,snow);
       S label=b.label(p);
       textAt(label,748,y,224,label.size()>10?16:18,p.idle()?grey:silk);
       for(int z=2;z<=6;++z){
          auto area=army::col(z);area.y=r.y;
          S v=z==6?digits(p.merit):!p.measured()?S(L"—"):z==2?(e.selected?points(fitOf(b,e.selected,p)):S(L"—")):std::to_wstring(p.stats[z-3]);
          atBox(v,area,18,e.sort==z?silk:snow);
       }
    }
 }
 void armyBar(const Model& m,int side){
    g.SetSmoothingMode(SmoothingModeNone);
    const auto& e=m.editor;
    auto r=army::track(side,e.review);box(r,0xFF101614);
    if(e.limit(side))box(e.knob(side),m.hover==(side?army::RightBar:army::LeftBar)?silk:0xFF9FAD9F);
 }
 void armyDraw(const Model& m){
    const auto& e=m.editor;const auto& b=e.draft;
    selectCourtColor(b);
    g.Clear(Color(0xED101513u));box({1,1,W-2,83},0xFF101615);
    rect({1,1,W-2,H-2},0xFFBBA578);corners({7,7,W-14,H-14},19,0xFFCFB780);
    seal(32,10,!green,crimson,plum);
    auto num=[](int n){return std::to_wstring(n);};
    auto diff=[](int v){return (v>0?S(L"+"):v<0?S(L"−"):S())+digits(std::abs(v));};
    auto button=[&](RectI r,int id,const S& s,bool on=false,bool enabled=true){
       bool hot=enabled&&m.hover==id;
       box(r,!enabled?0xFF1E2423:hot?0xFF415249:on?enamel():0xFF272F2E);
       rect(r,!enabled?0xFF454A45:hot?silk:on?accent():0xFF737E75,hot?2:1);
       atBox(s,r,18,enabled?(on?snow:silk):0xFFA4ACA8);
    };
    auto head=[&](const S& a,int x,int w,int y=161){textAt(a,x,y,w,17,silk,1);};
    textAt(e.review?L"군부 인사 검토":L"군부 인사편집",113,43,228,30,0xFFFAEDCC);
    line(352,27,352,61,0x88CFB780);
    textAt(b.king+L"    ·    개방 "+num(e.capacity)+L"직",377,43,256,20,grey);
    if(e.review)textAt(L"변경 "+num(int(e.changes.size()))+L"명    ·    확정하기 전까지 적용되지 않습니다",589,43,645,19,accent(),2);
    else{
       textAt(e.selected?L"선택    "+b.title(e.selected)+L"    ·    "+digits(commandLimit::bySeat(b.realm(),e.selected))+L"명":S(L"왼쪽에서 관직을 선택하세요"),666,43,565,21,silk,2);
    }
    button(army::exitBtn,army::Exit,e.review?L"편집으로":L"닫기");
    line(15,83,1425,83,0x97DCC18C);
    auto bar=[&](int side){armyBar(m,side);};
    S message=e.hint;
    if(!e.review){
       textAt(L"공석  "+num(e.free),39,113,150,21,accent());
       button(army::emptyBtn,army::Vacancies,L"공석만",e.empty);
       button(army::swapBtn,army::Switch,L"맞교환",e.swap,e.selected!=0);
       button(army::removeBtn,army::Remove,L"해임",false,e.selected&&e.plan.plan[e.selected]);
       static constexpr const wchar_t* types[]={L"전체",L"무관직",L"문관만",L"군직 보유"};
       for(int i=0;i<4;++i)button(army::filterBtn(i),army::Filter+i,types[i],e.filter==i);
       textAt(num(e.length(1))+L"명",1024,113,103,18,grey,1);
       button(army::bulkBtn,army::Fill,L"통솔순 배치   "+num(int(e.marked.size()))+L"명",true,!e.marked.empty());
       box({32,141,502,40},0xFF2D3432);box({575,141,812,40},0xFF2D3432);
       head(L"위계",36,55);textAt(L"관직",96,161,156,17,silk);
       textAt(L"재임자",263,161,106,17,silk);textAt(L"기본 지휘",399,161,120,17,silk,2);
       textAt(L"해제",578,161,42,16,m.hover==army::Clear?snow:silk,1);
       for(int j=0;j<7;++j){
          RectI a=army::col(j);
          if(m.hover==army::Sort+j)box(a,0xFF474E47);
          S text=columnText[army::columns[j]];
          if(e.sort==j)text+=(e.sort==0?!e.reverse:e.reverse)?L" ↑":L" ↓";
          atBox(text,a,17,e.sort==j?accent():silk);
       }
       for(int j=0;j<army::rows;++j)for(int i=0;i<2;++i)armyRow(m,i,j);
       bar(0);bar(1);
       if(e.slots.empty())textAt(L"열린 공석이 없습니다",43,383,480,20,grey,1);
       if(e.people.empty())textAt(L"해당하는 무장이 없습니다",575,383,812,20,grey,1);
       if(message.empty())message=e.swap?L"왼쪽에서 교환할 상대 관직을 선택하세요. 같은 관직을 다시 누르면 취소합니다.":
         !e.marked.empty()?L"체크한 무관직자를 통솔순으로 상위 공석부터 배치합니다. 위의 해제를 누르면 선택이 풀립니다.":
         L"관직을 고르고 무장을 누르면 다음 공석으로 이동합니다. 무관직자는 체크해서 한꺼번에 배치할 수 있습니다.";
    }else{
       const auto& quote=m.estimate.quote;
       textAt(L"지휘 상한에는 겸직을 반영했습니다. 봉록은 개성 보정 전 금액입니다.",40,113,1160,18,grey);
       textAt(num(e.reviewPos+1)+L"–"+num(std::min(e.reviewPos+army::rows,e.length(1)))+L" / "+num(e.length(1)),1200,113,177,18,silk,2);
       const int xs[]={32,162,321,483,725,990,1219,1387};
       const wchar_t* labels[]={L"무장",L"이전 군직",L"변경 군직",L"유지 관직",L"지휘 상한",L"예상 충성",L"월 봉록 증감"};
       box({32,141,1355,40},0xFF303634);
       for(int i=0;i<7;i++)head(labels[i],xs[i],xs[i+1]-xs[i]);
       int up=0,down=0;
       for(int i=0;i<e.length(1);++i){
          auto& d=e.changes[i];auto p=m.b.get(d.id);int z=quote.value(d.id,p->loyal);
          up+=z>p->loyal;down+=z<p->loyal;
          int j=i-e.reviewPos;if(j<0||j>=army::rows)continue;
          int y=army::top+40*j;box({32,y,1355,40},i%2?0xFF1B2221:0xFF151C1B);
          auto cell=[&](int c,const S& text,C color){atBox(text,{xs[c],y,xs[c+1]-xs[c],40},18,color);};
          cell(0,p->name,snow);cell(1,d.from?m.b.title(d.from):S(L"—"),grey);
          cell(2,d.to?b.title(d.to):S(L"해임"),d.to?accent():loyaltyDown);
          cell(3,d.keep?b.title(d.keep):S(L"—"),grey);
          auto cap=[](int v)->S{return v?digits(v):S(L"기본");};
          cell(4,cap(d.before)+L" → "+cap(d.after),snow);
          cell(5,quote.proof?num(p->loyal)+L" → "+num(z):S(L"—"),z>p->loyal?loyaltyUp:z<p->loyal?loyaltyDown:snow);
          cell(6,diff(d.pay),silk);
       }
       bar(1);
       message=quote.proof?L"충성 상승  "+num(up)+L"명      하락  "+num(down)+L"명      ·      확정 시 최종 인사만 반영하고 자동 저장합니다.":
          m.estimateTicket?L"게임에서 예상 충성을 확인하고 있습니다.":L"예상 충성을 확인하지 못했습니다. 편집으로 돌아가 다시 검토하세요.";
    }
    textAt(message,40,688,1354,18,e.hint.empty()?grey:silk);
    line(24,712,1416,712,0x88CFB780);
    textAt(L"임명 "+num(e.appointed)+L"명     교체 "+num(e.moved)+L"명     해임 "+num(e.removed)+L"명",39,754,467,21,snow);
    textAt(L"월 기본 봉록  "+diff(e.pay),531,754,453,21,silk);
    button(army::undoBtn,e.review?army::Return:army::Revert,e.review?L"돌아가기":L"되돌리기",false,e.review||!e.history.empty());
    button(army::applyBtn,e.review?army::Commit:army::Review,e.review?L"일괄 확정":L"변경 내역",true,!e.changes.empty()&&(!e.review||m.estimate.quote.proof));
    if(e.discard){
       box({0,0,W,H},0xA0080B0A);RectI r{409,300,622,211};box(r,0xFF17201F);rect(r,silk,2);
       textAt(L"확정하지 않은 변경을 모두 버릴까요?",435,368,570,25,snow,1);
       button(army::noBtn,army::Return,L"계속 편집",true);
       button(army::yesBtn,army::Discard,L"변경 취소");
    }
 }
