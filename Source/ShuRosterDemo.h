static void demoShuRoll(){
struct Example{int seat;const wchar_t* who;int lead,war,brain,other=0;};
const Example examples[]={
 {52,L"조운",96,96,76,16},{53,L"관우",97,97,75},{54,L"장비",87,98,30},{55,L"마초",94,97,44},
 {56,L"황충",86,93,62},{58,L"위연",91,92,69,17},{59,L"왕평",84,79,76},
 {120,L"강유",93,89,90,39},{121,L"마대",77,84,65},{125,L"장익",76,73,73},{122,L"장억",80,76,78},
 {126,L"관평",80,82,69},{117,L"관흥",77,86,68},{118,L"장포",76,87,48},{119,L"이엄",83,84,75,29},
 {124,L"오의",82,73,70},{24,L"법정",82,47,95,15},{127,L"진도",81,84,67},{128,L"유봉",76,79,49},
 {123,L"등지",75,52,80},{62,L"곽준",80,70,73},{130,L"장완",74,39,84},{131,L"요화",76,76,64},
 {129,L"마충",78,69,74},{136,L"진식",71,72,60},{133,L"풍습",73,70,60},{132,L"장남",71,72,53},
 {66,L"고상",70,71,62},{65,L"오반",73,72,63},{64,L"부융",72,78,61},
 {106,L"관색",72,88,52},{107,L"마속",66,67,87},{110,L"장위",63,70,58},{157,L"하후패",84,87,74},
 {153,L"장준",62,55,71},{61,L"부첨",71,81,70},{67,L"나헌",83,71,74},{68,L"황숭",69,68,72}
};
 Book b{};b.ok=b.preview=b.crown=true;b.force=1;b.ruler=945;b.king=L"유선";b.date=2250101;b.cities=14;b.unlock();
 int id=2100;
 for(auto e:examples){
    Man p{++id,0,8000,95,true,e.who};p.stats[0]=e.lead;p.stats[1]=e.war;p.stats[2]=e.brain;p.stats[3]=65;p.stats[4]=78;
    assert(b.attach(p,e.seat));
    if(e.other)assert(b.attach(p,e.other));b.men.push_back(p);
 }
 b.sortList();assert(designate(b,openRequest(b,52)));assert(intact(snapshot(b)));
 // Other panels in this offline layout share the same fictional roster.
 const Example staff[]={
   {14,L"제갈량",98,38,100},{19,L"비의",76,30,86},{26,L"방통",78,32,97},
   {27,L"양의",61,38,82},{22,L"동윤",65,34,80},{18,L"장예",54,26,81},
   {20,L"곽유지",62,45,76},{21,L"향랑",62,32,79},{38,L"장표",62,38,70},
   {78,L"허정",47,32,77},{40,L"황권",78,58,87},
   {43,L"유파",45,35,82},{44,L"간옹",49,36,76},{46,L"이적",50,33,78},
   {30,L"진진",52,37,84},{34,L"동화",52,34,78},{33,L"여개",63,51,74},
   {160,L"비관",62,45,76},{159,L"이회",71,53,81},{158,L"종예",73,74,78},
 };
 for(auto e:staff){
    Man m{++id,0,7500,93,true,e.who};
    m.stats[0]=e.lead;m.stats[1]=e.war;m.stats[2]=e.brain;m.stats[3]=85;m.stats[4]=81;
    assert(b.office[e.seat].open&&b.attach(m,e.seat));b.men.push_back(m);
 }
 b.sortList();assert(intact(snapshot(b)));
 state.receive(b,true);state.selectGroup(3);state.index=8;state.hover=-1;state.note.clear();state.refresh();
}
