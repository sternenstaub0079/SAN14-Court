// Full-width Shu list. Filter and sort once per roster, redraw only changed rows on hover.
 void shuTable(const Model& m,int old=-2){
    const auto& b=m.b;const auto& r=m.roll;
    const bool chiefs=m.shuChief();
    const auto* entries=r.row;const int start=chiefs?m.offset:r.start,last=std::min(start+shuRoster::rows,r.size),group=r.filter;
    constexpr int rh=shuRoster::step,beginY=shuRoster::top;
    constexpr int xs[]={42,186,388,580,815,1058,1166,1274,1382};
    const C muted=0xFFBDC7C1,bright=accent();
    const auto prior=g.GetSmoothingMode();g.SetSmoothingMode(SmoothingModeNone);
    auto num=[](int v){return std::to_wstring(v);};
    auto cell=[&](int col,int y,const S& s,int sz,C color){
       textAt(s,xs[col]+3,y,xs[col+1]-xs[col]-6,sz,color,1);
    };
    const int selected=chiefs?m.hover-HanSelect:m.detailIndex();
    if(old==-2){
       if(chiefs){
          box(shuRoster::panel,0xFF1E1815);rect(shuRoster::panel,0xFFA48E65,1);
          textAt(L"개부 장군 선택",42,183,283,25,silk);
          textAt(L"선택 즉시 개부  ·  속관 유지",324,185,500,17,muted);
          textAt(num(start+1)+L" – "+num(last)+L"  /  "+num(r.size)+L"직",956,184,274,17,silk,2);
          btn(shuRoster::dismiss,L"닫기",m.hover==Cancel,false,true,18);
          if(!m.note.empty())textAt(m.note,46,708,1330,18,silk);
          else textAt(L"속관은 개부 장군보다 낮은 군직만 겸직 가능",46,708,1330,17,muted);
       }else{
       for(int t=0;t<3;t++){
          auto chip=shuRoster::chip(t);bool hot=!m.mode&&m.hover==shuRoster::firstFilter+t;
          box(chip,t==group?enamel():hot?0xFF51382A:0xFF29261F);
          if(t==group)box({chip.x,chip.y,3,36},bright);
          atBox((t==2?L"공석   ":t==1?L"재임   ":L"전체   ")+num(r.totals[t]),chip,18,t==group||hot?snow:muted);
       }
       if(group!=2){
          box({508,183,7,7},0xFFFFC294);
          textAt(L"겸직 시 병력 변동",526,186,369,16,muted);
       }
       if(r.locked)textAt(L"미개방  "+num(r.locked)+L"직",945,186,195,16,muted,2);
       textAt((r.size?num(start+1)+L" – "+num(last)+L"  /  ":S())+num(r.size)+(group==1?L"명":L"직"),1180,186,202,17,silk,2);
       }
       box({42,211,1340,36},0xFF35312B);
       const wchar_t* labels[]={L"위계",L"병력",L"무장",L"군직",L"겸직",L"통솔",L"무력",L"지력"};
       for(int q=0;q<8;q++)cell(q,229,labels[q],18,silk);
       if(!r.size)textAt(group==1?L"재임 중인 무장이 없습니다":L"임명할 수 있는 공석이 없습니다",42,441,1340,21,grey,1);
       for(int col=0;col<=1;col++){
          for(int i=start,j;i<last;i=j){
             const auto& a=entries[i];j=i+1;
             while(j<last&&entries[j].g==a.g&&(!col||entries[j].cap==a.cap))++j;
             const int y=beginY+(i-start)*rh,h=(j-i)*rh;
             box({xs[col],y,xs[col+1]-xs[col]-1,h},col?0xFF282520:0xFF332E24);
             cell(col,y+h/2,col?digits(a.cap)+L"명":num(a.g)+L"위계",20,col?(a.cap!=a.base?0xFFFFC294:snow):bright);
          }
       }
       if(r.last()){
          int h=std::max(38,shuRoster::rows*rh*shuRoster::rows/r.size);
          int y=beginY+(start*(shuRoster::rows*rh-h)+r.last()/2)/r.last();
          box({1392,beginY,6,shuRoster::rows*rh},0xFF343C38);
          box({1392,y,6,h},(!m.mode||chiefs)&&m.hover==ScrollBar?snow:bright);
       }
    }
    for(int i=start;i<last;i++){
       const auto& a=entries[i];
       if(old!=-2&&old!=(chiefs?HanSelect:Post)+a.idx&&a.idx!=selected&&(chiefs||a.idx!=m.index))continue;
       const int y=beginY+(i-start)*rh,yc=y+rh/2;
       const auto& slot=b.office[a.k];const auto* p=b.get(slot.who);
       bool on=a.idx==selected;
       const bool blocked=chiefs&&p&&slot.open&&!a.canLead&&a.k!=b.head;
       box({388,y,994,rh},on?enamel():i%2?0xFF211F1C:0xFF1A1816);
       if(on)box({388,y,3,rh},bright);
       if(p)cell(2,yc,p->name,20,blocked?muted:snow);
       cell(3,yc,b.title(a.k),19,(!slot.open||blocked)?0xFFA4ADA9:on?0xFFFFE3AC:silk);
       if(a.k==b.head){box({763,y+6,42,24},0xFF54442C);textAt(L"개부",764,yc,41,14,silk,1);}
       else if(!slot.open)textAt(titles::title[b.need(a.k)],758,yc,50,15,muted,1);
       else if(blocked)textAt(L"제한",758,yc,50,14,0xFFFFC294,1);
       if(p){
          cell(4,yc,a.other?b.title(a.other):S(L"–"),18,a.other?0xFFDCE2DA:0xFF748079);
          for(int z=0;z<3;z++)cell(z+5,yc,p->measured()?num(p->stats[z]):S(L"–"),19,z?0xFFE0E6E1:snow);
       }
       int x=i==start||entries[i-1].g!=a.g?42:entries[i-1].cap!=a.cap?186:0;
       if(x){if(old!=-2)x=388;box({x,y,1382-x,1},0xFF654638);}
    }
    g.SetSmoothingMode(prior);
 }
