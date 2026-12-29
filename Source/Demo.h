static Record saved[6];
static void sampleRatings(Book& b){
 // Synthetic preview data only. Real ratings are read in Runtime.h.
 int n=0;
 for(auto& m:b.men){for(int j=0;j<5;++j)m.stats[j]=45+(n*37+j*13+n*j*3)%49;++n;}
}
static void demoStart(){
 Book b;b.preview=b.ok=b.crown=true;b.ruler=945;b.force=1;b.cities=11;b.date=2250101;b.king=L"유선";b.homeName=L"성도";b.homeId=1;b.gold=defaultCrownCost+18400;
 const wchar_t* people[]={L"제갈량",L"장예",L"장완",L"비의",L"동윤",L"향랑",L"마속",L"양의",L"등지",L"곽유지",L"조운",L"위연",L"장익",L"마대",L"진진",L"이엄",L"왕평",L"진도"};
 for(int i=0;i<18;++i)b.men.push_back({i==0?440:i==8?729:i+1,0,9200-i*335,100-i,true,people[i]});
 sampleRatings(b);b.unlock();
 for(int i=0;i<3;++i)change(b,{1,945,0,(i==0?14:i==1?15:17),i==0?440:i+1});
 b.info=L"도시 수를 눌러 작위 변경을 시험할 수 있습니다.";state.receive(b,true);
}
static void demoWei(bool alternate=false){
 Book b;b.preview=b.ok=true;b.ruler=521;b.force=2;b.cities=10;b.date=2190101;b.king=L"조조";b.homeName=L"업";b.homeId=2;b.gold=defaultCrownCost+25000;
 const wchar_t* people[]={L"유방",L"손자",L"조휴",L"한호",L"허저",L"화흠",L"왕랑",L"가후",L"진군",L"동소",L"하후돈",L"조인",L"장료",L"서황",L"장합",L"우금",L"순유",L"만총"};
 auto officer=[&](int i){return !alternate&&i==0?960:!alternate&&i==1?559:i+1;};
 for(int i=0;i<18;++i)b.men.push_back({officer(i),0,9400-i*279,100-i,true,people[i]});
 sampleRatings(b);b.unlock();int ids[]={20,21,53,25,128,39,40,41,34,38};
 for(int i=0;i<10;++i)change(b,{2,521,0,ids[i],officer(i)});
 b.info=L"도시 수를 눌러 작위 변경을 시험할 수 있습니다.";state.receive(b,true);state.note=b.info;
}
static void demoHan(){
 Book b;b.preview=b.ok=b.crown=true;b.ruler=599;b.force=2;b.cities=12;b.date=2000101;b.king=L"원소";b.homeName=L"업";b.homeId=2;b.gold=1050000;
 const wchar_t* people[]={L"문추",L"한거자",L"장홍",L"고람",L"진진",L"장합",L"왕찬",L"저수",L"안량",L"전풍",L"순심",L"허유",L"국의",L"원담",L"신평",L"심배",L"곽도",L"진림",L"장양",L"장연",L"장막",L"원희"};
 for(int i=0;i<22;i++)b.men.push_back({i+1,0,9400-i*279,100-i,true,people[i]});
 sampleRatings(b);b.unlock();
 change(b,{2,599,0,44,1});change(b,{2,599,0,49,2});
 designate(b,openRequest(b,49));
 int seats[]={93,94,95,96,99,3,2,9,10,21,48,52,30,33};
 for(int j=0;j<14;j++)change(b,{2,599,0,seats[j],j+3});
 state.receive(b,true);state.focus(100);state.refresh();
}
static void submit(){
 auto b=state.b;auto x=state.req;bool ok=false;
 if(x.event==2){saved[x.slot]=snapshot(b);ok=true;}
 else if(x.event==3){ok=restore(b,saved[x.slot]);}
 else if(x.event==4){Record empty{};empty.ruler=b.ruler;empty.checksum=digest(empty);ok=restore(b,empty);}
 else if(x.event==han::openEvent)ok=designate(b,x);
 else if(isRelease(x.event))ok=releaseAll(b,x);
 else if(x.event==5)ok=staffApply(b,x);
 else if(x.event==army::event){
    ok=army::build(state.b,x,b);
    if(ok)for(auto& m:b.men)m.loyal=state.estimate.quote.value(m.id,m.loyal);
 }
 else ok=change(b,x);
 if(ok&&b.isWei()&&(x.event==0||x.event==5||isRelease(x.event))){
   for(auto& m:b.men)if(auto a=state.b.get(m.id)){
     int diff=loyalty::effective(state.b,*a)-loyalty::effective(b,m);
     m.loyal=loyalty::adjusted(a->loyal,headquarters::forecastDelta(state.b,2*diff),false);
   }
 }
 if(ok)saved[0]=snapshot(b);
 for(int i=0;i<=5;++i)if(intact(saved[i]))b.logs[i]=summary(saved[i]);
 b.info=ok&&x.event==kingdoms::grant?L"국호 지정 완료  ·  추가 비용 없음":ok&&x.event==releaseTabEvent?S(departmentName(b,x.slot))+L" 해임 완료  ·  미리보기":ok&&x.event==releaseEvent?L"전체해임 완료  ·  미리보기":ok&&x.event==1?L"가상 칭제 완료   ·   잔액 "+digits(b.gold):L"미리보기  ·  파일 저장 안 함"; if(x.event==0&&b.isWu()&&ok)b.info.clear();
 if(x.event==5)b.info=ok?L"":L"배치 실패";
 if(x.event==han::openEvent&&ok)b.info=L"장군 지정 완료  ·  자동임명으로 속관 충원";
 state.receive(b,false);
}

static void demoHanToolbar(){
 demoHan();
 const int fill[]={5,4,7,11,16,18};
 for(int i=0;i<6;++i)assert(change(state.b,{2,599,0,fill[i],17+i}));
 state.focus(9);state.refresh();state.hover=-1;
}
static void demoKingMenu(){
 Book b{};b.ok=b.preview=true;b.ruler=987;b.force=7;b.king=L"여포";b.cities=10;b.date=1970701;
 b.homeName=L"하비";b.homeId=2;b.gold=1050000;b.unlock();
 const wchar_t* names[]={L"장료",L"고순",L"장패",L"송헌",L"위속",L"후성",L"성렴",L"조성",L"학맹",L"위월",L"진궁",L"진등",L"미축",L"장양",L"진규",L"허사"};
 for(int j=0;j<16;++j)b.men.push_back({1000+j,0,9600-j*360,96-j,true,names[j]});
 sampleRatings(b);
 int positions[]={44,45,46,48,49,50,52,54,57,59,21,22,33};
 for(int j=0;j<13;++j)assert(change(b,{7,987,0,positions[j],1000+j}));
 state.receive(b,true);state.focus(44);state.refresh();state.hover=-1;
}
static void demoWu(){
 Book b{};b.ok=b.preview=b.crown=true;b.ruler=553;b.force=7;b.king=L"손권";b.cities=10;b.date=2290401;b.floor=3;
 b.homeName=L"건업";b.gold=defaultCrownCost;b.unlock();
 const wchar_t* names[]={L"육손",L"주환",L"주연",L"전종",L"손소",L"보즐",L"제갈각",L"여대",L"여몽",L"능통",L"주태",L"감녕",L"장소",L"주유",L"노숙",L"태사자",L"황개"};
 for(int i=0;i<17;i++)b.men.push_back({i==12?631:2101+i,0,6500-i*150,100-i,true,names[i]});
 sampleRatings(b);
 change(b,{7,553,0,41,2101});
 designate(b,openRequest(b,41));
 for(int i=0;i<13;i++)change(b,{7,553,0,wuViews[4].seats[i],i==11?631:2102+i});
 state.receive(b,true);state.selectGroup(4);
}

static void demoDirectory(){
 std::vector<Book> sample;
 auto add=[&](int id){
    auto& b=state.b;b.force=id;b.readOnly=true;b.info.clear();b.sortList();
    sample.push_back(b);
 };
 demoWu();add(7);demoWei();add(2);demoStart();add(1);demoHan();add(8);
 state.openDirectory(std::move(sample));
 state.press(Tab+5);
}

static void demoLiuKingdom(){
 demoStart();
 Book b=state.b;b.ruler=952;b.king=L"유비";b.cities=10;b.gold=239500;
 b.country.busy=kingdoms::bit(1)|kingdoms::bit(2);b.info=L"국호 선택 미리보기  ·  실제 게임과 무관";
 state.receive(b,true);state.press(Tab);
}

static void demoWater(){
 Book b;b.preview=b.ok=b.crown=true;b.ruler=553;b.force=7;b.cities=11;b.date=2290401;b.king=L"손권";b.homeName=L"건업";b.homeId=1;b.gold=defaultCrownCost+18400;
 const wchar_t* names[]={L"육손",L"주유",L"여몽",L"노숙",L"장소",L"손책",L"태사자",L"감녕",L"능통",L"주태",L"황개",L"정보",L"한당",L"주연",L"육항",L"주환",L"장굉",L"장승",L"장휴",L"장분",L"우번",L"보즐",L"제갈근",L"제갈각",L"여대",L"여범",L"전종",L"손소",L"손환",L"손유",L"손교",L"손익",L"손정",L"손분",L"손노반",L"손노육",L"손상향",L"오국태",L"대교",L"소교",L"서성",L"정봉",L"능조",L"반장",L"장흠",L"진무",L"동습",L"장제",L"마충",L"육적",L"화흠",L"엄준",L"장온",L"낙통",L"고옹",L"고담",L"고승",L"전상",L"전단",L"전의",L"하제",L"소비",L"주치",L"주거",L"주이",L"시적",L"주방",L"여거",L"손준",L"손침",L"등윤",L"정자",L"문흠",L"문앙",L"문호",L"위소",L"설종",L"설영",L"육개",L"육경",L"육윤",L"부사인",L"미방",L"범강",L"장달",L"한종",L"반준",L"보협",L"보천",L"감택",L"제갈정",L"호종",L"유찬",L"유략",L"유평",L"진표",L"장포",L"서상",L"봉칙",L"풍희",L"전규",L"여일",L"심우",L"사섭",L"사휘",L"사광",L"구련",L"공협"};
 int stats[][5]={{96,69,95,90,90},{97,72,96,87,94},{91,81,90,80,85},{86,59,93,94,94},{35,22,84,97,82},{94,94,69,65,92},{89,94,67,58,79},{88,93,73,28,61},{84,89,60,48,72},{82,91,52,38,70}};
 for(int i=0;i<int(sizeof(names)/sizeof(*names));i++){
   Man man{i==4?631:2101+i,0,9600-65*i,98,true,names[i]};
   for(int j=0;j<5;j++)man.stats[j]=i<10?stats[i][j]:36+(i*37+j*17+i*j*3)%52;
   b.men.push_back(man);
 }
 b.unlock();b.sortList();b.info=L"동오 시안  ·  자동임명으로 시작하세요";state.receive(b,true);state.press(Tab);
}

static void demoWest(){
 Book b;b.preview=b.ok=b.crown=true;b.ruler=945;b.force=1;b.cities=11;b.date=2250101;b.king=L"유선";b.homeName=L"성도";b.homeId=1;b.gold=defaultCrownCost+18400;
 const wchar_t* names[]={L"제갈량",L"조운",L"이엄",L"관우",L"장비",L"마초",L"황충",L"위연",L"강유",L"관평",L"관흥",L"장포",L"마대",L"왕평",L"장억",L"장익",L"오의",L"오반",L"진도",L"유봉",L"맹달",L"요화",L"엄안",L"장완",L"비의",L"동윤",L"등지",L"마속",L"마량",L"법정",L"방통",L"서서",L"손건",L"미축",L"간옹",L"이적",L"이회",L"유파",L"허정",L"진진",L"양의",L"곽유지",L"향총",L"향랑",L"황권",L"장송",L"비시",L"제갈첨",L"제갈균",L"장예",L"장남",L"풍습",L"부첨",L"부동",L"관색",L"하후패",L"장평",L"유민",L"왕보",L"양홍",L"양희",L"왕련",L"진식",L"고상",L"오란",L"뇌동",L"황숭",L"곽준",L"곽익",L"마충",L"종예",L"동화",L"진지",L"진수",L"초주",L"두경",L"이복",L"동궐",L"번건",L"장빈",L"이구",L"염우",L"하후씨",L"황월영",L"관은병",L"포삼랑",L"마운록",L"성채",L"오국태",L"손상향",L"이풍",L"비관",L"윤묵",L"장준",L"이조",L"내민",L"장유",L"장임",L"요립",L"장표",L"황호",L"진등",L"두기",L"맹획",L"축융",L"맹우",L"고정",L"옹개"};
 int stats[][5]={{93,38,100,96,93},{91,95,76,65,81},{83,82,76,74,52},{96,97,75,63,94},{87,98,31,22,79},{89,96,44,26,83},{86,93,62,52,73},{86,92,69,47,66},{90,89,90,67,80}};
 for(int i=0;i<108;i++){
   Man man{i?1000+i:440,0,9700-65*i,98,true,names[i]};
   for(int j=0;j<5;j++)man.stats[j]=i<9?stats[i][j]:35+(i*37+j*17+i*j*3)%54;
   b.men.push_back(man);
 }
 b.unlock();b.sortList();b.info=L"시안  ·  자동임명으로 시작하세요";state.receive(b,true);state.press(Tab);
}

static void demoCommon(int w){
 state=Model{};for(auto& x:saved)x={};
 if(w==0){demoWest();return;}if(w==2){demoWater();return;}
 Book b{};b.preview=b.ok=b.crown=true;b.ruler=w==1?521:599;b.force=7;b.cities=11;b.date=2210101;b.king=w==1?L"조조":L"원소";b.homeName=w==1?L"허창":L"업";b.homeId=1;b.gold=defaultCrownCost+18000;
 const wchar_t* weiNames[]={L"유방",L"손자",L"사마의",L"순욱",L"장료",L"장합",L"서황",L"하후돈",L"하후연",L"조인",L"곽가",L"정욱",L"순유",L"조진",L"조홍",L"허저",L"전위",L"가후"};
 const wchar_t* hanNames[]={L"전풍",L"저수",L"심배",L"허유",L"장합",L"안량",L"문추",L"고람",L"국의",L"장남",L"곽도",L"봉기",L"진림",L"원담",L"원상",L"장연",L"순심",L"장양"};
 for(int j=0;j<108;j++){
  Man m{w==1&&j<2?(j?559:960):3001+j,0,9800-j*72,97,true,j<18?S(w==1?weiNames[j]:hanNames[j]):L"무장 "+std::to_wstring(j+1)};
  for(int k=0;k<5;k++)m.stats[k]=j<4?(k==2||k==3?97-j:55+j):j<10?(k<2?98-j:58+j):38+(j*37+k*17+j*k*3)%49;
  b.men.push_back(m);
 }
 b.unlock();b.sortList();b.info=L"시안  ·  자동임명으로 시작하세요";state.receive(b,true);state.press(Tab+state.nav(0));
}
