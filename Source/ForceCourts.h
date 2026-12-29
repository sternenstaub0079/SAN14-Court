#pragma once
// Included inside shu. The strategy thread is the only writer. Readers run under
// shu::lock and use the actual force, never just a matching officer number.
namespace courts {
struct Office {
 int owner=0,cap=0;
 WORD pay=0;
 BYTE grade=0,bits=0;
 const wchar_t* label=nullptr;
 WORD position=0;
};
struct Council {
 Book book;
 headquarters::MarchPlan march{};
 commandStaff::Plan command{};
 headquarters::Staff staff[6]{};
};
struct Frame {
 cityRanks::Snapshot map{};
 P* people=nullptr;int count=0;
 Council houses[46];
 Office index[6001]{};
 int total=0,filled=0;bool recovery=false;
};
static Frame pool[2];
static Frame* live=nullptr;
static volatile LONG aiBits[6001]{},aiRecovery{};
static std::set<S> labels;
inline unsigned bits(int id){return id>0&&id<=6000?unsigned(teamBits[id])|unsigned(aiBits[id]):0;}
struct View {
 Context c{};
 const Book* b=nullptr;
 const headquarters::Staff* teams=nullptr;
 bool ai=false;
 const Office* entry(int id)const{return ai?&live->index[id]:nullptr;}
 bool services(int id)const{
    if(!b||id<=0||id>=c.count||id==c.ruler)return false;
    return ai?entry(id)->owner==c.fid&&entry(id)->label:byOfficer[id]!=nullptr;
 }
};
static bool select(View& v,Context user,int fid){
 if(fid<1||fid>=46)return false;
 if(fid==user.fid){
   if(!detailLinked||!published.ok||!teamTable||teamLimit<2||teamLimit>6001||
      user.world!=detailWorld||user.clock!=detailClock||user.force!=detailForce||
      user.ruler!=published.ruler||user.fid!=published.force||dateAt(user)<published.date)return false;
   user.people=teamTable;user.count=teamLimit;
   v={user,&published,shu::teams,false};
 }else{
   if(!live||!live->people||live->count<2||live->count>6001)return false;
   const auto& s=live->map;
   if(user.world!=s.world||user.clock!=s.clock||user.fid!=s.player||dateAt(user)<s.date||
      s.faction[user.fid]!=user.force||s.ruler[user.fid]!=user.ruler)return false;
   const auto& h=live->houses[fid];
   if(!h.book.ok||h.book.force!=fid||h.book.ruler!=s.ruler[fid]||!s.cities[fid])return false;
   P force=field<P>(user.world,0xdf30+8*fid);
   if(!force||force!=s.faction[fid]||!valid(force)||field<WORD>(force,0x10)!=s.ruler[fid])return false;
   v={{user.world,force,user.clock,fid,s.ruler[fid],live->count,live->people},&h.book,h.staff,true};
 }
 return true;
}
static bool byForce(View& v,int fid){
 Context user{};return session(user)&&select(v,user,fid);
}
static bool owner(View& v,P force,bool* draft=nullptr){
 Context user{};if(!force||!session(user))return false;
 if(force==user.force)return select(v,user,user.fid);
 for(int i=1;i<=51;i++)if(field<P>(user.world,0xdf30+8*i)==force)return select(v,user,i);
 if(!draft||!api->Readable||!api->Readable(force,0x12)||field<WORD>(force,0x10)!=user.ruler)return false;
 if(!select(v,user,user.fid))return false;
 *draft=true;return true;
}
static bool member(View& v,int id,P p=nullptr,bool ruler=false){
 if(id<1||id>6000)return false;
 Context user{};if(!session(user))return false;
 if(!p){
    if(live&&live->map.world==user.world&&live->map.clock==user.clock&&id<live->count&&live->index[id].owner)p=live->people[id];
    else if(detailLinked&&user.world==detailWorld&&user.clock==detailClock&&teamTable&&id<teamLimit)p=teamTable[id];
 }
 if(!p||field<WORD>(p,0x10)!=id)return false;
 const int army=field<BYTE>(p,0xe0);
 if(army<1||army>=52)return false;
 P unit=field<P>(user.world,0xe0d0+8*army);
 if(!unit||!valid(unit)||!select(v,user,field<BYTE>(unit,0x10))||
    id>=v.c.count||v.c.people[id]!=p||!valid(p))return false;
 const int state=field<BYTE>(p,0xe6);
 if(id==v.c.ruler)return ruler&&state==1;
 return state>=2&&state<=4&&v.services(id);
}
static bool lookup(P p,Office& o,bool& dual,P& world,bool visible=false,uint32_t* order=nullptr){
 __try{
    if(!p)return false;
    const int id=field<WORD>(p,0x10);View v{};
    if(!member(v,id,p))return false;
    if(v.ai){
#ifndef COURT_FIXTURE
       // Preserve native hidden / undiscovered person rules for enemy lists.
       if(visible&&(fn<int(*)(P)>(0x234520)(p)||fn<int(*)(P,int)>(0x234ab0)(p,0)))return false;
#endif
       o=*v.entry(id);dual=false;
    }else{
       o={v.c.fid,capacityById[id],payById[id],sortGradeById[id],BYTE(teamBits[id]),byOfficer[id],listOrder::player[id]};
       dual=bothById[id];
    }
    if(order)*order=uint32_t(o.position)*listOrder::nameStride+listOrder::names[id];
    world=v.c.world;return o.label!=nullptr;
 }__except(EXCEPTION_EXECUTE_HANDLER){courtDiag::caught("caught-ForceCourts",GetExceptionCode());return false;}
}
static void publish(Frame* next){
 AcquireSRWLockExclusive(&lock);
 live=next;
 listOrder::refreshNames(published);listOrder::refreshPositions(published);
 for(int i=1;i<=6000;i++){
    LONG n=next?next->index[i].bits:0;
    if(aiBits[i]!=n)InterlockedExchange(aiBits+i,n);
 }
 InterlockedExchange(&aiRecovery,next&&next->recovery);
 ReleaseSRWLockExclusive(&lock);
}
static int season(int date){
 const int month=(date/100)%100;
 return (date/10000)*4+(month-1)/3;
}
static bool fill(Book& b){
 auto plan=planStaff(b,0,2);
 return plan.event==5&&(!staffCount(plan)||staffApply(b,plan));
}
static bool appoint(Book& b,const Book* old){
 b.vacanciesOnly=old!=nullptr;
 b.unlock();
 if(old){
   // Keep incumbents, including those whose offices have temporarily closed.
   for(int k=1;k<=N;k++)if(int id=old->office[k].who){
      for(auto& m:b.men)if(m.id==id){
         if(!b.attach(m,k))return false;break;
      }
   }
   if(old->head&&b.office[old->head].who)b.head=old->head;
   b.unlock();
 }
 b.sortList();
 if(!old){
    auto joint=planStaff(b,0,4);
    if(staffCount(joint)&&!staffApply(b,joint))return false;
 }else if(!fill(b))return false;
 if(!b.hasHead()&&b.tier>=2){
    for(int j=0;j<headCount(b.realm());j++){
       const int seat=generalAt(b.realm(),j);
       if(!mayOpen(b,seat))continue;
       if(!designate(b,openRequest(b,seat)))return false;
       b.vacanciesOnly=true;
       break;
    }
 }
 if(b.hasHead()){
   auto aides=planStaff(b,4,5);
   if(staffCount(aides)&&!staffApply(b,aides))return false;
 }
 return intact(snapshot(b))&&std::none_of(b.men.begin(),b.men.end(),[](const Man& m){return m.extra!=0;});
}
static void index(Frame& f,Council& h){
 const auto& b=h.book;
 h.march=headquarters::makeMarch(b);h.command=commandStaff::make(b);
 if(h.command.chief&&b.ruler>0&&b.ruler<6001)f.index[b.ruler].bits|=0x40;
 if((h.march.chief||(b.isWu()&&b.tier>=3))&&b.ruler>0&&b.ruler<6001)f.index[b.ruler].bits|=0x80;
 for(auto& m:b.men){
    const int k=b.suspended(m.old)?0:m.old;
    auto& e=f.index[m.id];e.owner=b.force;if((h.march.chief||(b.isWu()&&b.tier>=3)))e.bits|=0x80;if(h.command.chief)e.bits|=0x40;
    e.cap=commandLimit::seatLimit(b,k);e.pay=WORD(commandLimit::salary(b,k,0));
    e.grade=BYTE(commandLimit::gradeFor(b.realm(),k));
    e.position=listOrder::post(b.realm(),k);
    e.label=labels.emplace(b.combined(k,0)).first->c_str();
 }
 for(int t:headquarters::panels){
    auto& g=h.staff[t];g=headquarters::collect(b,t);
    if(g.level())for(int id:g.id)if(id){
       f.index[id].bits|=BYTE(1u<<t);

    }
 }
 if(b.isWu()&&h.staff[0].level())f.recovery=true;
 ++f.total;f.filled+=b.filled();
}
static bool capture(const Context& c,const cityRanks::Snapshot& map,Frame& dst){
 S14_Limits lim{};
 if(!api||!api->resolved||!api->resolved->ReadLimits||api->resolved->ReadLimits(&lim)<0||
    lim.officer_max<2||lim.officer_max>6001||!api->Readable)return false;
 dst.count=int(lim.officer_max);dst.people=reinterpret_cast<P*>(c.world+lim.person_table);
 if(!api->Readable(dst.people,dst.count*sizeof(P)))return false;
 BYTE corp[52]{};
 for(int i=1;i<52;i++){
    P q=field<P>(c.world,0xe0d0+i*8);if(valid(q))corp[i]=field<BYTE>(q,0x10);
 }
 for(int fid=1;fid<46;fid++){
    auto& b=dst.houses[fid].book;b=Book{};
    int r=map.ruler[fid];if(fid==c.fid||!map.cities[fid]||!map.normal(fid)||r>=dst.count)continue;
    auto king=dst.people[r];if(!valid(king)||field<WORD>(king,16)!=r||king[0xe6]!=1)continue;
    b.ok=true;b.force=fid;b.ruler=r;b.date=map.date;b.cities=map.cities[fid];
    b.king=nameOf(king);
    if(api->Readable(map.faction[fid],0x54))b.advisor=field<WORD>(map.faction[fid],0x52);
    b.country.id=map.faction[fid][0x48];
    if(b.king.empty())b.king=L"군주 "+std::to_wstring(r);
    b.native=map.native[fid];b.floor=b.initial=titles::base(b.native);b.crown=b.floor==4;
    b.hanOpening=map.date==map.opening;
 }
 originalStats::Reader condition;
 for(int id=1;id<dst.count;id++){
    P p=dst.people[id];if(!p||p[0xe6]<2||p[0xe6]>4||p[0xe0]>=52)continue;
    int fid=corp[p[0xe0]];if(!fid||fid>=46)continue;
    auto& b=dst.houses[fid].book;
    if(!b.ok||id==b.ruler||field<WORD>(p,16)!=id||!valid(p))continue;
    Man m{id,0,field<short>(p,0x1be),p[0xe8],true,nameOf(p)};
    if(m.name.empty())continue;
    for(int k=0;k<5;k++)m.stats[k]=p[0xec+k];
    if(!b.realm())condition.extract(m,p);
    b.men.push_back(std::move(m));
 }
 return true;
}
static bool guardedCapture(const Context& c,const cityRanks::Snapshot& map,Frame& dst){
 __try{return capture(c,map,dst);}__except(EXCEPTION_EXECUTE_HANDLER){courtDiag::observe("ai-courts-capture-error");return false;}
}
static void observe(const Context& c,int day){
 const auto& map=cityRanks::ranks;
 if(day!=map.date||map.world!=c.world||map.clock!=c.clock||map.player!=c.fid)return;
 const bool same=live&&live->map.world==c.world&&live->map.clock==c.clock&&
    live->map.player==c.fid&&live->map.date<=day;
 if(same&&live->map.date==day&&
    !memcmp(map.cities,live->map.cities,sizeof(map.cities))&&!memcmp(map.native,live->map.native,sizeof(map.native))&&
    !memcmp(map.ruler,live->map.ruler,sizeof(map.ruler))&&!memcmp(map.faction,live->map.faction,sizeof(map.faction)))return;
 const bool reset=!same||season(day)!=season(live->map.date);
 auto& dst=pool[live==pool?1:0];
 try{
   dst.map=map;std::fill_n(dst.index,6001,Office{});dst.filled=dst.total=0;dst.recovery=false;
   if(!guardedCapture(c,map,dst)){
      if(!same)publish(nullptr);
      return;
   }
   const bool monthly=day%100==1&&day!=dst.map.opening&&(!same||live->map.date!=day);
   int missed=0;
   for(int i=1;i<46;i++){
      auto& h=dst.houses[i];auto& b=h.book;if(!b.ok)continue;
      const auto prior=!reset&&live->map.faction[i]==map.faction[i]?&live->houses[i].book:nullptr;
      const bool keep=prior&&prior->ok&&prior->realm()==b.realm();
      bool paid=false;
      if(monthly&&dst.map.tier(i)==3){
         b.unlock();
         paid=autoCrown::begin(c,dst.map,dst.people,dst.count,b);
      }
      const bool staffed=appoint(b,keep?prior:nullptr);
      if(paid)ceremonies::push(b);
      if(!staffed){b.ok=false;++missed;continue;}
      index(dst,h);
   }
   publish(&dst);
   char text[164];std::snprintf(text,sizeof(text),"ai-courts day=%d mode=%s forces=%d assigned=%d skipped=%d",day,
       !same?"initial":reset?"season":"vacancies",dst.total,dst.filled,missed);
   note(text);
 }catch(...){note("ai-courts-sample-failed");}
}
}
