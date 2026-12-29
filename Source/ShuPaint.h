 bool navigation=false,armyRestored=false;
 // When patching a picker, the upper controls and result footer are independent.
 bool headerOnly=false,footerOnly=false;
 int oldSelection=0;
 void chooserBase(){
   dialogInk=true;
   if(typography::shuSheet){sheet(chooser);rect(chooser,0xFFCEAF6D,2);rect({122,37,1196,736},0xFF80653D);
     grad({127,40,1186,91},0xFF2F291E,0xFF1B1915);return;}
   panelFrame(chooser);
   sheet({119,34,1202,97});
 }
 void drawSlider(const Model& m){
   RectI track=m.track(),knob=m.thumb();
   box(track,0xFF131915);
   if(!m.limit())return;
   rect(track,0xFF80592A);
   const bool active=m.hover==ScrollBar;
   box({knob.x+3,knob.y,knob.w-6,knob.h},active?0xFFE9CE96:0xFFAA9671);
   for(int y:{-4,0,4})line(knob.x+7,knob.y+knob.h/2+y,knob.x+knob.w-7,knob.y+knob.h/2+y,ink);
 }
 void drawCandidates(const Model& m,bool partial=false,int oldHover=-1,int delta=0){
     // These are pixel-aligned strips. Do not blend a row into the one above it.
     g.SetSmoothingMode(SmoothingModeNone);
     const auto& b=m.b;int hover=m.hover,id=m.seat();
     const auto& duty=roleOf(b,id);
     int highest=*std::max_element(duty.w,duty.w+5);
     auto str=[](int v){return std::to_wstring(v);};
     for(int i=0;i<candidateRows&&i+m.offset<int(m.pool.size());i++){
       auto p=b.get(m.pool[i+m.offset]);if(!p)continue;auto z=candidate(i);
       if(partial){
          int prior=i+delta;
          bool selectedChanged=oldSelection!=m.req.person&&(oldSelection==p->id||m.req.person==p->id);
          if(!selectedChanged&&prior>=0&&prior<candidateRows&&oldHover!=Choose+prior&&hover!=Choose+i)continue;
          if(!selectedChanged&&!delta&&m.req.person==p->id)continue;
       }
       bool selected=m.req.person==p->id;
       if(selected)box(z,b.isHan()?0xFF724480:b.isWu()?0xFF913922:b.isWei()?0xFF225677:0xFF235942);
       else if(hover==Choose+i)box(z,0xFF49483A);
       else if(m.shuUI())box(z,0xFF1B1916);else sheet(z);
       if(!selected)box({z.x,z.y+38,z.w,2},0xFF353B34);
       if(selected){box({z.x,z.y,4,z.h},gold);rect({z.x,z.y,z.w-1,z.h-1},gold);}
       int from=b.replaceFor(*p,id);
       txt(p->name,157,z.y,138,z.h,19,selected?gold:white,0,true);
       if(!p->idle()||!m.shuUI()){
          const S post=b.label(*p);
          txt(post,298,z.y,m.shuUI()?397:315,z.h,post.size()>(m.shuUI()?20:15)?16:18,p->idle()?sub:white);
       }
       if(!m.shuUI())txt(m.methodOf(*p),615,z.y,86,z.h,17,p->idle()?sea:from?white:gold,1,true);
       txt(p->measured()?points(fitOf(b,id,*p)):L"—",711,z.y,97,z.h,19,sea,1,true);
       for(int j=0;j<5;j++)txt(p->measured()?str(p->stats[j]):L"—",825+j*64,z.y,64,z.h,18,duty.w[j]==highest?gold:white,1,duty.w[j]==highest);
       txt(str(p->merit),1149,z.y,98,z.h,17,sub,2);
     }
   g.SetSmoothingMode(SmoothingModeAntiAlias);
 }
 void patchCandidates(const Model& m,int oldHover,int delta){
   dialogInk=true;selectCourtColor(m.b);
   // Recreate the exact gradient behind the thumb and page counter, not the modal backdrop.
   if(delta||oldHover==ScrollBar||m.hover==ScrollBar){
      g.SetClip(Rect(1264,182,31,486));sheet({116,31,1208,748});g.ResetClip();
      drawSlider(m);
   }
   if(delta){
      g.SetClip(Rect(145,681,192,40));sheet({116,31,1208,748});g.ResetClip();
      txt(m.rangeText(),146,682,190,38,19,sea,0,true);
   }
   drawCandidates(m,true,oldHover,delta);
 }
 void draw(const Model& m,int oldCard=-2,bool panelOnly=false,bool backdrop=false,bool paintedField=false,void(*saveTree)()=nullptr){
   if(m.mode==army::mode){armyDraw(m);return;}
   if(m.mode==accession::mode){proclamation(m);return;}
   const auto& b=m.b;int t=m.tab(),id=m.seat(),hover=m.mode==1?-1:m.hover;
   const auto& o=b.office[id];auto active=b.get(o.who);bool pending=m.pending();
   auto str=[](int v){return std::to_wstring(v);};
   auto commandText=[&](int k,const Man* holder){
     if(pending&&k==id&&m.req.person&&b.get(m.req.person)){
        auto p=b.get(m.req.person);
        return commandLimit::description(commandLimit::combined(b,p->other(m.req.from),m.req.to));
     }
     if(!holder&&b.ok&&!b.office[k].open&&(b.realm()||!m.military())&&InterlockedCompareExchange(&commandLimit::online,0,0)){
        const auto cap=commandLimit::bySeat(b.realm(),k);
        return S(L"임명 시 기본 지휘 ")+digits(cap)+L"명";
     }
     return commandLimit::description(holder?commandLimit::currentCap(b,*holder):commandLimit::seatLimit(b,k));
   };
   const bool weiCourt=b.isWei();
   // The Shu departments unlock as a whole. One requirement serves all seats.
   selectCourtColor(b);
   const Man* shown=pending?b.get(m.req.person):active;
   S combined=pending&&shown?b.combined(shown->other(m.req.from),m.req.to):active?b.label(*active):b.title(id);
   if(!panelOnly){
     glassCourt(m,oldCard,backdrop,saveTree);
     if(!m.mode)return;
   }
   dialogInk=true;
   if(!panelOnly){
   if(m.mode==5){
     if(m.shuChief()){
        box({0,0,W,H},0xBA050906);
        shuTable(m);
        return;
     }
     box({0,0,W,H},0xB0061013);RectI frame{166,89,1108,632};
     grad(frame,0xFF263438,0xFF111B20);rect(frame,0xFFC7A969,2);
     textAt(L"개부할 장군 선택",194,134,394,27,silk);
     textAt(L"군부 직책 유지   ·   속관 인사 유지",577,134,504,18,grey,2);
     btn(hanExit,L"닫기",hover==Cancel,false,true,19);
     for(int i=0;i<headCount(b.realm());i++){
       int k=generalAt(b.realm(),i);auto r=hanRow(i);auto p=b.get(b.office[k].who);
       bool yes=mayOpen(b,k),cur=b.head==k;
       box(r,cur?0xFF78432B:yes?0xFF345154:0xFF182428);
       rect(r,cur||hover==HanSelect+i?0xFFF0D192:0xFF576962,cur?2:1);
       textAt(b.title(k),r.x+6,r.y+26,r.w-12,21,yes?silk:grey,1);
       S name=!b.office[k].open?S(titles::title[b.need(k)])+L" 필요":!p?S(L"공석"):!p->eligible?S(L"임명 불가"):aide(b.realm(),p->other(k))?S(L"속관 겸직 중"):!yes?S(L"속관 위계 충돌"):p->name;
       textAt(name+(cur?L"   ·   개부 중":L""),r.x+4,r.y+66,r.w-8,19,yes?snow:grey,1);
     }
     textAt(m.note.empty()?L"속관은 개부 장군보다 낮은 군직만 겸할 수 있습니다. 장군을 선택하면 즉시 적용됩니다.":m.note,191,674,1050,18,silk,1);
     return;
   }
   if(m.mode==4){
     box({0,0,W,H},0x8F070905);
     RectI panel{186,65,1068,673};panelFrame(panel);
     bool list=m.autoScope==3;const bool optimize=!list&&!m.optimizerNote.empty();
     txt(list?L"재임 명부":b.realm()?L"자동임명 검토":m.autoScope==4?L"전체임명 검토":L"관부임명 검토",211,78,320,56,28,gold,0,true);
     bool available=m.canToggleLiang();
     S priority,replaced;
     if(!list&&b.isWu()&&(m.autoScope==2||m.tab()==4)&&b.office[56].open&&
        availableChief(b,{56,631})){
       priority=L"수원장군  "+b.get(631)->name;
       const int old=b.office[56].who;
       if(old&&old!=631&&m.req.plan[56]==631){
         const auto* prev=b.get(old);int to=0;for(int j=1;j<=N;j++)if(m.req.plan[j]==old)to=j;
         if(prev)replaced=prev->name+L"   수원장군 → "+(to?b.title(to):S(L"해임"));
       }
     }
     if(!list&&weiChiefScope(b,m.group,m.autoScope)){
       for(auto c:weiChiefs)if(availableChief(b,c)){
         if(!priority.empty())priority+=L"   ·   ";
         priority+=b.title(c.seat)+L"  "+b.get(c.person)->name;
         int who=b.office[c.seat].who;
         if(who&&who!=c.person&&m.req.plan[c.seat]==c.person){
           const auto* prev=b.get(who);
           if(!prev)continue;
           int to=0;for(int j=1;j<=N;++j)if(m.req.plan[j]==who)to=j;
           if(!replaced.empty())replaced+=L"     ·     ";
           replaced+=prev->name+L"   "+b.title(c.seat)+L" → "+(to?b.title(to):S(L"해임"));
         }
       }
     }
     if(!priority.empty())txt(L"우선 임명    "+priority,513,84,700,42,18,gold,2,true);
     else if(available){
       btn(liangToggle,m.req.preferLiang?L"제갈량 우선  켬":L"제갈량 우선  끔",hover==LiangToggle,m.req.preferLiang,true,18);
       const Man* current=b.get(b.office[chancellor].who);
       S text=m.req.preferLiang?current?L"승상    "+current->name+L"  →  제갈량":L"승상    제갈량 우선 임명":m.autoScope==4?L"통합 재배치   ·   개부 및 겸직 유지":optimize?L"관부 내 재배치  ·  겸직 유지":L"기존 임명 유지  ·  공석만 배치";
       txt(text,499,83,474,44,19,m.req.preferLiang?gold:white,2,true);
     }else txt(list?L"무장 "+str(b.people())+L"명   ·   재임 "+str(b.filled())+L"석":
         m.autoScope==4?L"통합 재배치   ·   개부 및 겸직 유지":optimize?L"관부 내 재배치   ·   겸직 유지":L"기존 임명 유지   ·   무관직자만 배치   ·   겸직은 수동",526,84,687,42,18,white,2);
     S labels[]={L"현재 화면",L"선택 관부",b.realm()?L"전체 관직":L"전체임명",L"재임 명부"};
     for(int j=0;j<4;++j)btn(scopeButton(j),labels[j],hover==Scope+j,(m.autoScope==4?2:m.autoScope)==j,true,18);
     txt(list?str(int(m.staffRows.size()))+L"명":str(staffCount(m.req))+L"명 임명 예정",1030,150,188,47,18,sea,2,true);
     auto hdr=[&](int x,int w,S value){txt(value,x,210,w,36,16,sub,0,true);};
     hdr(230,128,L"무장");hdr(list?352:380,295,list?L"현재 관직":L"임명할 관직");
     if(list){hdr(642,100,L"기본 지휘");hdr(757,90,L"공적");}else hdr(683,157,m.autoScope==4?L"기준    점수":L"직능    적합도");
     for(int j=0;j<5;++j){const wchar_t* n[]={L"통솔",L"무력",L"지력",L"정치",L"매력"};txt(n[j],855+j*72,210,68,35,16,sub,1,true);}
     for(int i=0;i<9&&i+m.offset<int(m.staffRows.size());i++){
       int y=248+41*i,k=m.staffRows[i+m.offset];auto p=b.get(list?k:m.req.plan[k]);if(!p)continue;
       sheet({212,y,1009,39});line(212,y+39,1220,y+39,0xAA4E3C3C);
       txt(p->name,229,y,149,39,18,white,0,true);
       S post=list?b.label(*p):!p->idle()?b.label(*p)+L" → "+b.title(k):b.title(k);
       txt(post,list?352:380,y,list?284:296,39,post.size()>14?15:18,(list&&p->extra)||(!list&&(!p->idle()||(k==14&&!b.realm())))?gold:white);
       if(list){
          int limit=commandLimit::currentCap(b,*p);
          txt(commandLimit::online&&limit?digits(limit):L"—",642,y,100,39,17,ink,0,true);
          txt(str(p->merit),757,y,90,39,17,sub);
       }
       else{
         if(m.autoScope==4&&(courtTab(0,k)==4||courtTab(0,k)==1)){
            bool war=courtTab(0,k)==4;
            txt(war?L"통+무":L"정치",683,y,71,39,17,sub);
            txt(str(war?p->stats[0]+p->stats[1]:p->stats[3]),747,y,90,39,18,sea,0,true);
         }else{
         txt(optimize&&m.tab()==5?(commandStaff::job(b,k).admin?L"행정":L"군무"):roleOf(b,k).title,683,y,71,39,17,sub);
         txt(p->measured()?points(optimize?optimal::raw(b,k,*p):fitOf(b,k,*p)):S(L"—"),747,y,90,39,18,sea,0,true);
         }
       }
       for(int j=0;j<5;++j)txt(p->measured()?str(p->stats[j]):L"—",855+72*j,y,68,39,17,
           (!list&&roleOf(b,k).w[j]>=50)?gold:white,1);
     }
     if(m.staffRows.empty()){
       int open=0,idle=0,measured=0;
       for(const auto& p:b.men)if(p.eligible&&p.idle()){++idle;if(p.measured())++measured;}
       for(int j=0;j<m.viewCount();++j){
         if((m.autoScope==0&&m.group!=j)||(m.autoScope==1&&m.views()[j].tab!=m.tab()))continue;
         for(int k:m.views()[j].seats)if(k&&b.office[k].open&&!b.office[k].who)++open;
       }
       txt(list?L"재임 중인 무장이 없습니다.":optimize?L"현재 배치가 최적입니다.":!open?L"임명 가능한 공석이 없습니다.":!idle?L"임명 가능한 무관직자가 없습니다.":!measured?L"능력치를 확인할 수 없어 자동임명을 보류했습니다.":L"배치할 후보가 없습니다.",230,355,977,80,21,white,1,true);
     }
     S foot=list?L"겸직자는 군직을 먼저 표시합니다.":!b.logs[0].empty()&&!b.filled()?L"이전 인사를 유지하려면 먼저 자동 기록을 불러오십시오.":L"직능과 관직 등급에 따른 배치입니다. 확정 시 자동 저장됩니다.";
     if(!list&&reserveLiang(b,m.group,m.autoScope)&&(b.logs[0].empty()||b.filled()))foot=L"승상 공석으로 제갈량은 승상부에 우선 배정됩니다.";
     if(!list&&m.req.preferLiang){
       const auto* prior=b.get(b.office[chancellor].who);
       const auto* z=b.get(liangId);
       if(prior){
         int next=0;for(int k=1;k<=N;k++)if(m.req.plan[k]==prior->id)next=k;
         foot=prior->name+L"    승상 → "+b.title(next)+L"      ·      제갈량    "+b.label(*z)+L" → 승상";
       }else if(z->old)foot=L"제갈량    "+b.label(*z)+L" → 승상     ·     나머지 공석은 직능에 따라 배치합니다.";
       else if(b.logs[0].empty()||b.filled())foot=L"제갈량을 승상에 먼저 임명하고 나머지 공석은 직능에 따라 배치합니다.";
     }
     if(!priority.empty())foot=replaced.empty()?S(L"지정 인물을 먼저 배치합니다. 새 겸직은 만들지 않습니다."):replaced;
     if(optimize)foot=m.optimizerNote;
     txt(foot,215,618,1001,32,16,gold);
     drawSlider(m);
     txt(m.rangeText(),215,660,207,48,18,sea,0,true);
     txt(L"휠로 이동  ·  스크롤 막대 드래그",421,660,410,48,17,sub);
     btn(staffExit,list?L"닫기":L"취소",hover==Cancel,false,true,18);
     if(!list)btn(staffConfirm,b.realm()?L"자동임명 확정":m.autoScope==4?L"전체임명 확정":L"관부임명 확정",hover==Yes,staffCount(m.req)>0,staffCount(m.req)>0,18);
     return;
   }

   if(m.mode==2){
     box({0,0,W,H},0x8F070905);RectI r{298,103,844,559};panelFrame(r);
     txt(b.isHan()?L"한 관제 기록":b.isWu()?L"동오 관제 기록":b.isWei()?L"조위 관제 기록":L"촉한 관제 기록",326,116,430,62,26,gold,0,true);txt(L"원작 세이브와 별도 저장",742,122,358,50,16,sub,2);
     for(int j=0;j<6;++j){
        int y=194+60*j;sheet({324,y,784,48});rect({324,y,784,48},edge);
        txt(j?str(j):L"자동",331,y,71,46,17,gold,1,true);
        txt(b.logs[j].empty()?L"빈 기록":b.logs[j],419,y,393,46,17,white);
        if(j)btn({835,y,116,46},L"저장",hover==Save+j,false,true,17);
        btn({961,y,136,46},L"불러오기",hover==Load+j,false,!b.logs[j].empty(),17);
     }
     btn({335,581,179,52},L"새 관제",hover==Clear);
     btn({920,581,177,52},L"돌아가기",hover==Cancel);return;
   }
   if(m.mode==6){
     box({0,0,W,H},0xB806090B);
     const RectI panel{134,52,1172,680};
     box(panel,0xFF1C201F);rect(panel,0xFFB59960);
     corners({141,59,1158,666},17,0xFFCFB780);
     const bool free=m.req.event==kingdoms::grant;
     textAt(L"국호 선택",173,104,218,30,silk);
     textAt(b.king,383,104,195,21,snow);
     textAt(free?L"황제  ·  추가 비용 없음":L"왕  →  황제     금 100만",753,104,513,21,silk,2);
     line(169,139,1271,139,0x92CEAE73);
     for(int id=1;id<=kingdoms::count;id++){
        const auto& choice=kingdoms::list[id];
        auto r=kingdoms::row(id);
        const bool used=(b.country.busy&kingdoms::bit(id))!=0;
        const bool reserved=b.reservedName(id);
        const bool enabled=b.canChooseName(id);
        const bool on=m.req.country==id,hot=m.hover==kingdoms::rowAction+id;
        box(r,!enabled?0xFF232525:on?enamel():hot?0xFF544B36:0xFF303630);
        rect(r,!enabled?0xFF48493F:on?accent():hot?0xFFF2D398:0xFF71654C,on?2:1);
        textAt(choice.name,r.x+3,r.y+18,r.w-6,20,!enabled?0xFFB3B3AB:on?silk:snow,1);
        textAt(reserved?kingdoms::exclusive(id):used?L"사용 중":!enabled?L"확인 불가":choice.hint,r.x+3,r.y+43,r.w-6,14,reserved?silk:used?peach:!enabled?grey:on?snow:0xFFC6CFBD,1);
     }
     const int hoverId=m.hover-kingdoms::rowAction;
     int target=kingdoms::known(hoverId)?hoverId:m.req.country;
     S prompt=L"국호를 선택하세요. 같은 이름은 아래 설명으로 구별할 수 있습니다.";
     if(!b.country.available)prompt=L"원작 국호 표를 확인하지 못했습니다. 금은 차감되지 않습니다.";
     else if(target){
        bool taken=(b.country.busy&kingdoms::bit(target))!=0;
        if(b.reservedName(target))prompt=S(kingdoms::exclusive(target))+L" 국호입니다. 한 관제에서는 선택할 수 없습니다.";
        else prompt=S(taken?L"다른 세력이 사용 중   ":!b.canChooseName(target)?L"확인 불가   ":target==m.req.country?L"선택   ":L"국호   ")+kingdoms::label(target);
     }
     textAt(prompt,174,601,1090,19,silk,1);
     btn(kingdoms::close,L"취소",hover==Cancel,false,true,19);
     const bool enabled=b.canChooseName(m.req.country);
     btn(kingdoms::next,L"다음",hover==kingdoms::nextAction,enabled,enabled,19);
     return;
   }
   if(m.mode==3&&kingdoms::action(m.req.event)){
     const bool ready=legalName(b,m.req),known=b.hasTreasury(),rank=b.tier==3;
     const bool free=m.req.event==kingdoms::grant;
     box({0,0,W,H},0x8F070905);
     RectI panel{315,117,810,563};
     panelFrame(panel);
     sheet({318,120,804,95});line(326,214,1121,214,edge);
     box({318,120,7,95},b.isHan()?0xFF724480:b.isWu()?0xFF913922:b.isWei()?0xFF487DC8:0xFF225802);
     txt(free?L"국호":L"칭제",356,133,140,66,34,gold,0,true,true);
     txt(S(b.isHan()?L"한":b.isWu()?L"동오":b.isWei()?L"조위":L"촉한")+L"    "+b.king,484,143,359,48,23,white,0,true);
     txt(ready?(free?L"즉위 완료":L"즉위 가능"):L"조건 미충족",847,143,234,48,20,ready?sea:gold,2,true);
     auto row=[&](int y,S label,S value,C color){
       txt(label,364,y,288,47,19,sub,0,true);
       txt(value,648,y,424,47,22,color,2,true);
     };
     row(229,free?L"선택한 국호":L"국호",m.req.nameAfter?
        (b.isHan()?L"황제 자칭 후 선택":L"사용 중 · 즉위 후 선택"):
        free?kingdoms::label(m.req.country):S(kingdoms::list[m.req.country].name),gold);
     if(free){
       row(310,L"현재 작위",L"황제",white);
       row(390,L"추가 비용",L"금 0",sea);
       line(361,449,1079,449,0xFF986A30);
       txt(L"국호만 정합니다. 확정 후 게임을 저장하세요.",337,487,766,64,20,white,1,true);
       btn(crownCancel,L"다시 선택",hover==Cancel,false,true,19);
       btn(crownConfirm,L"국호 확정",hover==Yes,ready,ready,19);return;
     }
     row(282,L"군주 도시 우선 차감",known?b.homeName+L"   "+digits(b.homeShare()):L"확인 불가",known?white:gold);
     const int available=b.usableGold();
     row(335,L"세력 총액  /  사용 가능",known?digits(b.gold)+L"  /  "+digits(available):L"—",white);
     row(388,L"즉위식 비용",digits(b.crownCost),gold);
     line(361,447,1079,447,0xFF986A30);
     row(457,known&&available<b.crownCost?L"부족한 금":L"지출 후 세력 총액",
         !known?L"—":available<b.crownCost?digits(b.crownCost-available):digits(b.gold-b.crownCost),
         known&&available>=b.crownCost?sea:gold);
     S help=!known?L"군주 도시와 세력의 보유 금을 확인할 수 없습니다.":!rank?L"왕이 되면 세력의 금으로 칭제할 수 있습니다.":
        !ready&&available>=b.crownCost?L"지정할 수 있는 국호를 확인하지 못했습니다. 금은 차감되지 않습니다.":
        !ready?L"도시마다 금 1만을 남기려면 금 "+digits(b.crownCost-available)+L"이 더 필요합니다.":
        b.homeShare()<b.crownCost?L"도시별 금 1만 보존  ·  나머지 금 "+digits(b.crownCost-b.homeShare())+L"은 금이 많은 도시부터 차감합니다.":
        L"도시별 금 1만 보존  ·  "+b.homeName+L"에서 금 "+digits(b.crownCost)+L"을 지출합니다.";
     txt(help,333,517,774,45,18,ready?gold:white,1,true);
     btn(crownCancel,L"취소",hover==Cancel,false,true,19);
     btn(crownConfirm,ready?L"금 "+digits(b.crownCost)+L" 지출 · 칭제":L"칭제 불가",hover==Yes,ready,ready,19);
     return;
   }
   if(m.mode==3){
     box({0,0,W,H},0x8F070905);RectI r{348,213,744,365};panelFrame(r);
     if(isRelease(m.req.event)){
       const bool single=m.req.event==releaseTabEvent;
       const auto total=countHeld(b,single?m.req.slot:-1);
       const S department=single?departmentName(b,m.req.slot):L"";
       scrollwork(373,281,1,0x74855522);scrollwork(1067,281,-1,0x74855522);
       txt(single?department+L" 해임":L"전체해임",378,236,684,61,33,gold,1,true,true);
       rule(394,308,1046,edge);
       const S scope=single?department+L"에서만 ":S(b.isHan()?L"한":b.isWu()?L"동오":weiCourt?L"조위":L"촉한")+L"의 모든 관직에서 ";
       const bool closeOffice=single&&m.req.slot==5&&b.head;
       txt(closeOffice?(total.people?S(L"개부를 해제하고 속관 ")+str(total.people)+L"명을 해임하시겠습니까?":S(L"개부를 해제하시겠습니까?")):scope+L"무장 "+str(total.people)+L"명을 해임하시겠습니까?",378,318,684,51,23,white,1,true);
       S counts=str(total.seats)+L"자리   ·   겸직 "+str(total.dual)+L"명 포함";
       if(!total.dual)counts=str(total.seats)+L"자리";
       if(total.held)counts+=L"   ·   보류 "+str(total.held)+L"자리 포함";
       if(closeOffice&&!total.people)counts=L"장군의 군직은 유지됩니다.";
       txt(counts,378,371,684,37,19,gold,1,true);
       S warning=L"충성이 하락할 수 있습니다. 해임 결과는 자동 저장됩니다.";
       if(single){
          warning=L"다른 관부의 겸직 유지   ·   충성 하락 가능   ·   자동 저장";
          if(m.req.slot==4&&b.head)warning=L"개부 속관 보류   ·   다른 관직 유지   ·   충성 하락 가능   ·   자동 저장";
          if(closeOffice&&!total.people)warning=L"자동 저장";
          else if(m.req.slot==5)warning=L"개부 장군의 군직 유지   ·   충성 하락 가능   ·   자동 저장";
       }
       txt(warning,364,413,712,40,17,sub,1);
       btn(releaseCancel,L"취소",hover==Cancel);
       lacquer(releaseYes,false,hover==Yes,releaseMatches(b,m.req),true);
       txt(single?L"해임 확정":L"전체해임 확정",releaseYes.x,releaseYes.y-1,releaseYes.w,releaseYes.h,19,white,1,true);
       return;
     }
     int k=m.req.event;S name=m.req.slot?str(m.req.slot)+L"번":L"자동";
     txt(k==2?name+L" 기록 저장":k==3?name+L" 기록 불러오기":S(L"새 관제 시작"),370,247,700,66,32,gold,1,true);
     txt(k==2?L"이전 기록을 덮어쓰고 현재 배치를 저장하시겠습니까?":k==3?L"선택한 기록으로 현재 배치를 바꾸시겠습니까?":L"자동 기록을 비우고 인사를 새로 시작하시겠습니까?",378,340,684,47,21,white,1);
     txt(L"도시의 금은 변동되지 않습니다.",373,397,694,40,17,sub,1);
     btn({502,478,200,56},L"취소",hover==Cancel);btn({738,478,200,56},L"확인",hover==Yes,true);return;
   }
   }
   if(m.mode==1){
     hover=m.hover;
     if(panelOnly){
        // compose() has already restored this rectangle from the static frame.
        if(!headerOnly&&!footerOnly){auto r=chooserInner;g.SetClip(Rect(r.x,r.y,r.w,r.h));}
     }else{
        box({0,0,W,H},0x8F070905);
        chooserBase();
     }
     if(masked){
       // The outside edge of the frame was just drawn over the dimmed
       // board. Its opaque interior is already in the backing store.
       g.ResetClip();masked=false;
     }
     if(!footerOnly){
     box({119,34,7,97},b.isHan()?0xFF724480:b.isWu()?0xFF913922:b.isWei()?0xFF447CC5:0xFF225802);
     txt(b.title(id)+(active?L" 교체":L" 임명"),151,41,301,51,29,gold,0,true);
     S order=m.sortColumn==NameCol?(m.nameDescending?L"무장 가나다 역순":L"무장 가나다순"):m.sortColumn==OfficeCol?L"관직 위계순":m.sortColumn==MethodCol?L"방식 가나다순":S(columnText[m.sortColumn])+L" 높은 순";
     txt(!martial(b.realm(),id)?civilWeights(b,id)+L"   ·   "+order:S(L"직능  ")+roleOf(b,id).title+L"   ·   "+order,456,45,321,45,16,sea,2,true);
     S now=active?L"현임  "+active->name+(active->extra?L"    ·    "+b.label(*active):S()):S(L"현재 공석");
     txt(now,153,88,510,33,now.size()>21?15:17,white,0,true);
     txt(commandText(id,active),697,103,578,28,16,ink,2,true);
     btn(allButton,L"전체",hover==AllPeople,!m.onlyDual&&!m.onlyIdle,true,18);
     btn(idleButton,L"무관직",hover==OnlyIdle,m.onlyIdle,true,18);
     btn(filterButton,L"겸직 가능",hover==OnlyDual,m.onlyDual,true,18);
     const auto& duty=roleOf(b,id);
     int highest=*std::max_element(duty.w,duty.w+5);
     columnFace({145,135,1116,46});
     line(144,181,1290,181,0xFF564531);
     for(int j=0;j<CandidateColumns;++j){
       const auto h=m.candidateHeader(j);if(!h.w)continue;
       const bool sorted=j==m.sortColumn,hot=hover==SortHeader+j;
       C tint=ink;
       if(j>=LeadCol&&j<=CharmCol&&duty.w[j-LeadCol]==highest)
          box({h.x+1,h.y+2,h.w-2,h.h-4},0x65D58B22);
       if(sorted||hot)grad({h.x+1,h.y+2,h.w-2,h.h-3},hot?0xFF8A6D3C:0xFF705D3D,0xFF594A32);
       if(j)line(h.x,135,h.x,180,officeRule,2);
       int left=h.x+2,width=h.w-4,align=1,arrow=h.x+h.w-10;
       if(j<=OfficeCol){left=h.x+12;width=h.w-25;align=0;arrow=left+(j==NameCol?58:116);}
       else if(j==MeritCol){width-=sorted?29:12;align=2;arrow=h.x+h.w-15;}
       else if(sorted)width-=13;
       txt(columnText[j],left,138,width,40,17,hot?white:sorted?gold:tint,align,true);
       if(sorted){
          const int dir=((j==NameCol&&!m.nameDescending)||j==MethodCol)?-1:1;
          Point mark[]={{arrow-5,158-3*dir},{arrow+5,158-3*dir},{arrow,158+4*dir}};
          SolidBrush brush{Color(0xFFFFDB96)};g.FillPolygon(&brush,mark,3);
          box({h.x+2,179,h.w-4,3},gold);
       }
     }
     }
     if(headerOnly)return;
     if(!footerOnly){
     drawCandidates(m);
     drawSlider(m);
     if(m.pool.empty())txt(m.onlyDual?L"겸직 가능한 무장이 없습니다.":m.onlyIdle?L"임명 가능한 무관직자가 없습니다.":L"임명 또는 교체 가능한 무장이 없습니다.",170,352,1060,78,22,sub,1,true);
     }
     line(144,675,1288,675,0xFF6D5941);
     txt(m.rangeText(),146,682,190,38,19,sea,0,true);
     txt(L"휠 또는 막대 드래그",146,721,193,33,16,sub);
     line(339,690,339,744,0xFF96713D);
     if(pending&&shown){
       const int end=active?825:945;
       auto outcome=[&](const Man& officer,const S& title,int after,int y,bool first){
          const int prior=officer.loyal;
          const int delta=after-prior;
          const S who=officer.name+L" → "+title;
          const int col=end-215,space=col-362;
          txt(who,353,y,space,37,who.size()>15?14:who.size()>11?16:18,first?gold:white,0,true);
          S label;C color=sub;
          if(after<0)label=L"충성 "+str(prior)+(m.estimateTicket?L" …":L" (미확인)");
          else{
             label=L"충성 "+str(prior);
             if(!delta)label+=L" 유지";
             else{
               label+=L" → "+str(after)+L" ("+(delta>0?S(L"+"):S())+str(delta)+L")";
               color=delta>0?loyaltyUp:loyaltyDown;
             }
          }
          txt(label,col,y,215,37,label.size()>18?14:label.size()>16?15:17,color,2,true);
       };
       outcome(*shown,combined,m.estimate.selected,681,true);
       if(m.req.to&&active)outcome(*active,b.position(active->other(id)),m.estimate.incumbent,719,false);
       else{
         S effect=!m.req.to?b.title(id)+L" 공석":m.req.from?b.title(m.req.from)+L" 공석":
                   m.joining()?L"기존 관직 유지":L"확정 시 자동 저장";
         txt(effect,353,719,end-353,37,17,sub);
       }
     }else{
       auto forecast=m.commandHover();
       txt(forecast.empty()?S(L"후보를 선택하면 인사 결과를 미리 볼 수 있습니다."):forecast,358,681,active?462:538,39,18,white,0,true);
       txt(m.tab()==5?L"사마 겸직 권장 100%  ·  기타 속관 50%":m.tab()==0&&(!m.b.realm()||m.b.isWu())?L"승상사마 겸직 권장 100%  ·  기타 속관 50%":active?L"전임자가 겸하고 있던 다른 관직은 유지됩니다.":L"굵은 숫자로 표시한 능력치가 적합도에 가장 크게 반영됩니다.",358,721,active?462:592,32,16,sub);
     }
     if(active)btn(pickRelease,L"해임",hover==Release,pending&&!m.req.to,m.canRemove(),19);
     btn(pickCancel,L"취소",hover==Cancel,false,true,19);
     btn(pickConfirm,pending&&!m.req.to?L"해임 확정":active?L"교체 확정":m.joining()?L"겸직 확정":L"임명 확정",hover==Apply,pending,pending,19);
     return;
   }
 }



