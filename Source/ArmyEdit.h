#pragma once
// One proposal, calculated from the original snapshot, never intermediate edits.
namespace army {
constexpr int mode=8,event=10,rows=12,top=181,rowH=40;
enum {Enter=600,Exit,Revert,Review,Commit,Return,Discard,Clear,Fill,Remove,Switch,Vacancies,
      Filter=620,Sort=630,LeftBar=640,RightBar,Select=650,Pick=670,Mark=690};
constexpr RectI launch{557,728,155,50},exitBtn{1270,20,139,48},
 swapBtn{315,93,110,41},removeBtn{434,93,100,41},emptyBtn{196,93,110,41},
 bulkBtn{1144,93,265,41},undoBtn{1050,730,138,51},applyBtn{1200,730,209,51};
constexpr RectI filterBtn(int i){return {575+i*113,93,105,41};}
constexpr RectI row(bool right,int j){return {right?575:32,top+j*rowH,right?812:502,rowH};}
constexpr RectI col(int i){
 constexpr int x[]={618,746,977,1064,1139,1220,1298,1387};
 return {x[i],141,x[i+1]-x[i],40};
}
constexpr int columns[]={NameCol,OfficeCol,FitCol,LeadCol,WarCol,IntCol,MeritCol};
constexpr RectI track(int side,bool review){return {side||review?1389:536,top,20,rows*rowH};}
constexpr RectI noBtn{490,431,221,52},yesBtn{727,431,221,52};
inline int seatOf(const Book& b,const Man& m){
 return courtTab(b.realm(),m.old)==4?m.old:courtTab(b.realm(),m.extra)==4?m.extra:0;
}
inline int other(const Book& b,const Man& m){
 const int k=seatOf(b,m);return k?m.other(k):m.old;
}
inline unsigned basis(const Book& b){
 unsigned hash=staffingBasis(b);
 for(auto& m:b.men)hash=(hash^unsigned(m.loyal))*16777619u;
 return hash;
}
inline Request start(const Book& b){
 Request x{b.force,b.ruler,0,0,0,event};
 x.basis=basis(b);x.quoteDay=b.date;
 for(int k:troops(b.realm()).seats)if(k)x.plan[k]=b.office[k].who;
 return x;
}
inline bool matches(const Book& b,const Request& x){
 return x.event==event&&b.ok&&!b.readOnly&&b.force==x.force&&b.ruler==x.ruler&&
        x.quoteDay==b.date&&x.basis==basis(b)&&!x.plan[0]&&!x.person&&!x.to&&!x.from&&!x.incumbent;
}
// Validate the simultaneous result so swaps never temporarily release a civil post.
// The designated general follows the officer, subject to all existing head rules.
inline bool build(const Book& src,const Request& x,Book& result,S* why=nullptr,bool allowEmpty=false){
 auto fail=[&](const S& s){if(why)*why=s;return false;};
 if(!matches(src,x))return fail(L"명부가 바뀌었습니다. 군부를 다시 열어 주세요.");
 const int w=src.realm();
 Book next=src;bool changed=false;
 for(int k=1;k<=N;++k){
    if(courtTab(w,k)!=4){if(x.plan[k])return false;continue;}
    int id=src.office[k].who;if(id==x.plan[k])continue;
    if(!src.office[k].open||src.suspended(k))return fail(src.title(k)+L"은 아직 임명할 수 없습니다.");
    changed=true;
    if(!id)continue;
    auto* m=const_cast<Man*>(next.get(id));
    if(!m||!m->eligible||!m->holds(k))return fail(src.title(k)+L" 재임자를 변경할 수 없습니다.");
    m->old=m->other(k);m->extra=0;next.office[k].who=0;
 }
 if(!changed&&!allowEmpty)return false;
 for(int k:troops(w).seats){
    if(!k)break;
    const int id=x.plan[k];
    if(!id||id==src.office[k].who)continue;
    auto* m=const_cast<Man*>(next.get(id));
    if(!m||id==src.ruler||!m->eligible||seatOf(next,*m)||!next.attach(*m,k))
       return fail(src.title(k)+L" 임명 불가 · 소속과 겸직 조건을 확인하세요.");
 }
 if(src.head){
    const int chief=src.office[src.head].who;
    auto* leader=next.get(chief);
    int head=leader?seatOf(next,*leader):0;
    if(!commander(w,head))return fail(L"개부 장군은 개부 가능한 군직만 맡을 수 있습니다. 먼저 개부 장군을 바꾸세요.");
    next.head=head;
    next.unlock();
    if(int post=next.hanBlocker(head)){
       auto* p=next.get(next.office[post].who);
       return fail((p?p->name+L" · ":S())+L"개부 속관의 군직은 "+next.title(head)+L"보다 낮아야 합니다.");
    }
    if(!mayOpen(next,head))return fail(L"개부 장군과 속관을 겸할 수 없습니다.");
 }
 next.sortList();result=std::move(next);return true;
}
struct Quote {
 int ids[104]{},values[104]{},count=0;
 unsigned proof=0;
 bool add(int id,int val){
    if(count>=104)return false;
    ids[count]=id;values[count++]=val;return true;
 }
 void seal(){
    unsigned h=2166136261u;
    for(int j=0;j<count;j++)h=((h^unsigned(ids[j]))*16777619u^unsigned(values[j]))*16777619u;
    proof=h?h:1;
 }
 int value(int id,int fallback)const{
    for(int j=0;j<count;j++)if(ids[j]==id)return values[j];return fallback;
 }
};
struct Diff {int id,from,to,keep,before,after,pay;};
struct Editor{
 Book draft;
 Request plan{};
 std::vector<Request> history;
 std::vector<int> slots,people,marked;
 std::vector<Diff> changes;
 int selected=0,side=1,pos[2]{},delta[2]{},reviewPos=0,filter=0,sort=3;
 int capacity=0,appointed=0,moved=0,removed=0,pay=0,free=0;
 bool swap=false,empty=false,reverse=false,review=false,discard=false;
 S hint;
 int length(int pane)const{return review?int(changes.size()):int(pane?people.size():slots.size());}
 int limit(int pane)const{return std::max(0,length(pane)-rows);}
 int offset(int pane)const{return review?reviewPos:pos[pane];}
 RectI knob(int pane)const{
    auto r=track(pane,review);
    int h=std::max(36,r.h*rows/std::max(rows,length(pane)));
    return {r.x+5,r.y+(limit(pane)?offset(pane)*(r.h-h)/limit(pane):0),10,h};
 }
 bool scroll(int pane,int p){
    if(discard)return false;
    side=pane;auto& at=review?reviewPos:pos[pane];int next=std::clamp(p,0,limit(pane));
    if(at==next)return false;at=next;return true;
 }
 bool wheel(int pane,int d){
    delta[pane]+=d;int steps=delta[pane]/WHEEL_DELTA;delta[pane]%=WHEEL_DELTA;
    return scroll(pane,offset(pane)-3*steps);
 }
 bool drag(int y,int grip){
    const auto r=track(side,review);int dist=r.h-knob(side).h;
    return dist>0&&scroll(side,((y-r.y-grip)*limit(side)+dist/2)/dist);
 }
 bool checked(int id)const{return std::find(marked.begin(),marked.end(),id)!=marked.end();}
 void roster(){
    people.clear();const int colId=columns[sort];
    int k=selected?selected:troops(draft.realm()).seats[0];
    for(int i=0;i<int(draft.men.size());i++){
       auto& m=draft.men[i];
       if(!m.eligible||m.id==draft.ruler||(filter==1&&!m.idle())||
          (filter==2&&(m.idle()||seatOf(draft,m)))||(filter==3&&!seatOf(draft,m)))continue;
       people.push_back(i);
    }
    auto score=[&](const Man& a){
       if(colId==OfficeCol)return precedence::highest(draft,a);
       if(colId==MeritCol)return a.merit;
       if(!a.measured())return -1;
       return colId==FitCol?fitOf(draft,k,a):a.stats[colId-LeadCol];
    };
    std::sort(people.begin(),people.end(),[&](int i,int j){
       auto& a=draft.men[i];auto& b=draft.men[j];
       if(colId==NameCol){
          if(a.name==b.name)return a.id<b.id;
          return reverse?koreanLess(b.name,a.name):koreanLess(a.name,b.name);
       }
       int av=score(a),bv=score(b);
       return av==bv?a.id<b.id:reverse?av<bv:av>bv;
    });
    pos[1]=std::min(pos[1],limit(1));
 }
 void reveal(){
    auto it=std::find(slots.begin(),slots.end(),selected);
    if(it==slots.end())return;
    int i=int(it-slots.begin());pos[0]=std::clamp(pos[0],std::max(0,i-rows+1),i);
 }
 void rebuild(const Book& base){
    slots.clear();free=capacity=0;
    for(int k:troops(draft.realm()).seats)if(k&&draft.office[k].open){
       ++capacity;if(!draft.office[k].who)++free;
       if(!empty||!draft.office[k].who)slots.push_back(k);
    }
    pos[0]=std::min(pos[0],limit(0));
    if(empty&&selected&&draft.office[selected].who)selected=0;
    reveal();roster();
    changes.clear();appointed=moved=removed=pay=0;
    // Only officers in the union of the two military rosters can have changed.
    auto add=[&](int id,int from,int to){
       const auto& a=*base.get(id);const auto& z=*draft.get(id);
       int diff=commandLimit::salary(draft,z.old,z.extra)-commandLimit::salary(base,a.old,a.extra);
       changes.push_back({id,from,to,other(draft,z),commandLimit::combined(base,a.old,a.extra),
           commandLimit::combined(draft,z.old,z.extra),diff});pay+=diff;
       if(!from)++appointed;else if(!to)++removed;else ++moved;
    };
    for(int k:troops(draft.realm()).seats)if(k&&base.office[k].who!=draft.office[k].who){
       int old=base.office[k].who,now=draft.office[k].who;
       if(now)add(now,seatOf(base,*base.get(now)),k);
       if(old&&!seatOf(draft,*draft.get(old)))add(old,k,0);
    }
    marked.erase(std::remove_if(marked.begin(),marked.end(),[&](int id){auto m=draft.get(id);return !m||!m->idle();}),marked.end());
 }
 int vacancy(int after=0)const{
    bool pass=!after;int first=0;
    for(int k:troops(draft.realm()).seats)if(k){
       if(draft.office[k].open&&!draft.office[k].who){if(pass)return k;if(!first)first=k;}
       if(k==after)pass=true;
    }
    return first;
 }
 void begin(const Book& b,int k){
    *this=Editor{};draft=b;plan=start(b);
    selected=b.office[k].open?k:vacancy();
    if(!selected)for(int j:troops(b.realm()).seats)if(j&&b.office[j].open){selected=j;break;}
    rebuild(b);
 }
 bool save(const Book& b,const Request& x,bool advance=true){
    Book out;
    if(!build(b,x,out,&hint,true))return false;
    history.push_back(plan);draft=std::move(out);plan=x;swap=false;
    if(advance)selected=vacancy(selected);
    rebuild(b);
    hint=advance&&!selected?L"공석이 없습니다. 교체할 관직을 선택하거나 변경 내역을 확인하세요.":S();
    return true;
 }
 void undo(const Book& b){
    if(history.empty())return;
    Book temp;if(!build(b,history.back(),temp,&hint,true))return;
    for(int k:troops(b.realm()).seats)if(k&&plan.plan[k]!=history.back().plan[k]){selected=k;break;}
    draft=std::move(temp);plan=history.back();history.pop_back();swap=false;marked.clear();hint.clear();
    if(selected&&draft.office[selected].who)empty=false;
    rebuild(b);
 }
 void put(const Book& b,int id){
    if(!selected){hint=L"왼쪽에서 관직을 먼저 선택하세요.";return;}
    auto m=draft.get(id);if(!m)return;
    int from=seatOf(draft,*m);
    if(from==selected){hint=L"이미 이 관직을 맡고 있습니다.";return;}
    Request x=plan;
    if(from)x.plan[from]=x.plan[selected];
    x.plan[selected]=id;
    save(b,x);
 }
 void fill(const Book& b){
    if(marked.empty()||int(marked.size())>free){hint=L"선택한 인원이 공석보다 많습니다. 체크를 줄여 주세요.";return;}
    auto ids=marked;
    std::stable_sort(ids.begin(),ids.end(),[&](int a,int c){return draft.get(a)->stats[0]>draft.get(c)->stats[0];});
    std::vector<int> open;
    for(int k:troops(b.realm()).seats)if(k&&draft.office[k].open&&!plan.plan[k])open.push_back(k);
    std::stable_sort(open.begin(),open.end(),[&](int a,int c){return band(b.realm(),a)<band(b.realm(),c);});
    Request x=plan;
    for(size_t i=0;i<ids.size();++i){
       auto p=draft.get(ids[i]);if(!p||!p->idle()||!p->measured())return;
       x.plan[open[i]]=ids[i];
    }
    int n=int(ids.size());
    if(save(b,x))hint=std::to_wstring(n)+L"명 배치 예정 · 통솔이 높은 순으로 상위 공석을 채웠습니다.";
 }

 int hit(int x,int y)const{
    if(discard)return noBtn.has(x,y)?Return:yesBtn.has(x,y)?Discard:-1;
    if(exitBtn.has(x,y))return Exit;
    if(undoBtn.has(x,y)&&(review||!history.empty()))return review?Return:Revert;
    if(applyBtn.has(x,y)&&!changes.empty())return review?Commit:Review;
    for(int j=review?1:0;j<=1;j++)if(limit(j)&&track(j,review).has(x,y))return j?RightBar:LeftBar;
    if(review)return -1;
    if(emptyBtn.has(x,y))return Vacancies;
    if(selected&&swapBtn.has(x,y))return Switch;
    if(selected&&plan.plan[selected]&&removeBtn.has(x,y))return Remove;
    for(int j=0;j<4;++j)if(filterBtn(j).has(x,y))return Filter+j;
    if(bulkBtn.has(x,y)&&!marked.empty())return Fill;
    if(RectI{575,141,43,40}.has(x,y))return Clear;
    for(int j=0;j<7;j++)if(col(j).has(x,y))return Sort+j;
    for(int j=0;j<rows;++j){
       if(j+pos[0]<length(0)&&row(false,j).has(x,y))return Select+j;
       if(j+pos[1]<length(1)&&row(true,j).has(x,y))return (x<618?Mark:Pick)+j;
    }
    return -1;
 }
 void act(const Book& b,int a){
    hint.clear();
    if(a==Revert){undo(b);return;}
    if(a==Switch){swap=!swap;return;}
    if(a==Remove&&selected&&plan.plan[selected]){auto x=plan;x.plan[selected]=0;save(b,x,false);return;}
    if(a==Vacancies){
       empty=!empty;swap=false;
       if(empty)selected=vacancy();
       pos[0]=0;rebuild(b);return;
    }
    if(a==Fill){fill(b);return;}
    if(a==Clear){marked.clear();return;}
    if(a>=Filter&&a<Filter+4){filter=a-Filter;pos[1]=0;roster();return;}
    if(a>=Sort&&a<Sort+7){reverse=sort==a-Sort&&!reverse;sort=a-Sort;pos[1]=0;roster();return;}
    if(a>=Select&&a<Select+rows){
       int i=pos[0]+a-Select;if(i>=length(0))return;
       int k=slots[i];
       if(swap&&selected&&k!=selected){
          Request x=plan;
          if(!x.plan[selected]&&!x.plan[k]){hint=L"두 자리 모두 공석입니다.";swap=false;return;}
          std::swap(x.plan[selected],x.plan[k]);
          save(b,x,false);
       }else{selected=k;swap=false;if(columns[sort]==FitCol)roster();}
       return;
    }
    bool mark=a>=Mark&&a<Mark+rows;
    if(mark||(a>=Pick&&a<Pick+rows)){
       int i=pos[1]+a-(mark?Mark:Pick);if(i>=length(1))return;
       const auto& m=draft.men[people[i]];
       if(mark){
          auto it=std::find(marked.begin(),marked.end(),m.id);
          if(it!=marked.end())marked.erase(it);
          else if(!m.idle()||!m.measured())hint=L"체크 배치는 통솔을 확인할 수 있는 무관직자만 가능합니다. 개별 임명은 이름을 누르세요.";
          else marked.push_back(m.id);
       }else if(!marked.empty())hint=L"체크한 무장을 먼저 배치하거나 맨 위 체크를 눌러 선택을 해제하세요.";
       else put(b,m.id);
    }
 }
};
}
