#pragma once
// Inside shu. Strategy-thread sampling keeps full map scans out of list rendering.
// A fresh scenario gets one opening turn. Loads use the current holdings immediately.
namespace cityRanks {
struct Snapshot {
 P world{},clock{};
 int date{},opening{},player{};
 P faction[52]{};
 WORD ruler[52]{};
 BYTE cities[52]{},native[52]{};
 int tier(int i)const{
   const int base=titles::base(native[i]);
   return date==opening?base:std::max(base,titles::level(cities[i],false));
 }
 bool normal(int i)const{return native[i]>=1&&native[i]<=9&&ruler[i]>0&&ruler[i]<=6000;}
};
static SRWLOCK guard=SRWLOCK_INIT;
static Snapshot ranks{};
static void reset(){
 AcquireSRWLockExclusive(&guard);ranks={};ReleaseSRWLockExclusive(&guard);
}
static bool collect(const Context& c,int day,Snapshot& s){
 __try{
    if(!c.world||!c.clock||day<=0||c.fid<1||c.fid>=52)return false;
    s.world=c.world;s.clock=c.clock;s.date=day;s.player=c.fid;
    BYTE owner[52]{};
    for(int i=1;i<52;++i){
       P force=field<P>(c.world,0xdf30+8*i);
       if(valid(force)){
          s.faction[i]=force;s.ruler[i]=field<WORD>(force,0x10);s.native[i]=force[0x47];
       }
       P unit=field<P>(c.world,0xe0d0+8*i);
       if(valid(unit))owner[i]=field<BYTE>(unit,0x10);
    }
    for(int j=1;j<=46;++j){
       P city=field<P>(c.world,0xdd38+8*j);
       if(!city)continue;
       int unit=field<BYTE>(city,0x30);
       if(unit>0&&unit<52&&owner[unit]>0&&owner[unit]<52)++s.cities[owner[unit]];
    }
    return s.cities[c.fid]>0&&s.faction[c.fid]==c.force;
 }__except(EXCEPTION_EXECUTE_HANDLER){courtDiag::caught("caught-CityRanks",GetExceptionCode());return false;}
}
static void observe(const Context& c,int day,scenario::Signal signal){
 Snapshot now{},old{};
 if(!collect(c,day,now))return;
 AcquireSRWLockExclusive(&guard);
 old=ranks;
 const bool same=signal==scenario::Signal::none&&old.world==c.world&&old.clock==c.clock&&old.date<=day;
 now.opening=same?old.opening:signal==scenario::Signal::load?0:day;
 ranks=now;
 ReleaseSRWLockExclusive(&guard);
 if(!same||old.date!=day){
    char msg[104]{};
    std::snprintf(msg,sizeof msg,"city-ranks date=%d mode=%s player=%d",day,now.opening==day?"opening":"active",c.fid);note(msg);
 }
 for(int i=1;i<52;++i){
    if(!now.normal(i)||!now.cities[i]||(i==c.fid&&supported(c.ruler)&&nation(c.ruler)!=3))continue;
    const bool continuing=same&&old.normal(i)&&old.faction[i]==now.faction[i]&&
        old.ruler[i]==now.ruler[i]&&old.cities[i]&&(i==c.fid)==(i==old.player);
    const int level=now.tier(i),before=continuing?old.tier(i):-1;
    if(level==before||level<=titles::base(now.native[i]))continue;
    char line[144]{};
    std::snprintf(line,sizeof line,"city-rank owner=%s force=%d ruler=%d cities=%d tier=%d date=%d",
         i==c.fid?"player":"ai",i,now.ruler[i],now.cities[i],level,day);note(line);
    if(continuing&&i==c.fid&&level>before&&!(sameSession(c,day)&&current.declared))announce({c.ruler,before,level,now.cities[i],true});
 }
}
static bool firstDay(const Context& c,int date){
 AcquireSRWLockShared(&guard);
 bool opening=ranks.world==c.world&&ranks.clock==c.clock&&ranks.opening==date&&ranks.player==c.fid;
 ReleaseSRWLockShared(&guard);return opening;
}
static bool playing(const Context& c){
 if(c.fid<1||c.fid>=52)return false;
 const int day=dateAt(c);
 AcquireSRWLockShared(&guard);
 const bool ok=ranks.world==c.world&&ranks.clock==c.clock&&day>=ranks.date&&ranks.player==c.fid&&
             ranks.faction[c.fid]==c.force&&ranks.ruler[c.fid]==c.ruler;
 ReleaseSRWLockShared(&guard);
 return ok;
}
// Resolve a rank without changing the native field. The first AI command of a
// new date can precede the next strategy callback; read that force directly then.
static int resolve(const Context& c,int fid,P force,int raw){
 const int base=titles::base(raw);
 if(!c.clock||fid<1||fid>=52)return base;
 const int day=dateAt(c);
 const WORD ruler=field<WORD>(force,0x10);
 AcquireSRWLockShared(&guard);
 const bool known=ranks.world==c.world&&ranks.clock==c.clock&&day>=ranks.date&&
        ranks.faction[fid]==force&&ranks.ruler[fid]==ruler;
 const bool active=known&&day!=ranks.opening;
 const bool current=day==ranks.date;
 int total=ranks.cities[fid];
 ReleaseSRWLockShared(&guard);
 if(!active)return base;
 if(!current){
    Context actor=c;actor.fid=fid;actor.force=force;actor.ruler=ruler;
    bool mine[52]{};total=countOwned(actor,mine);
 }
 return std::max(base,titles::level(total,false));
}
}


