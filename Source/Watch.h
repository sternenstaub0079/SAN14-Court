#pragma once
// The strategy callback is the sole producer. Never read game state on the UI thread.
static SRWLOCK mailLock=SRWLOCK_INIT;
static Promotion mail[8]{};
static unsigned head=0,used=0;
static void announce(Promotion e){
 if(!e.valid())return;
 AcquireSRWLockExclusive(&mailLock);
 if(used==8){head=(head+1)%8;--used;}
 mail[(head+used++)%8]=e;
 ReleaseSRWLockExclusive(&mailLock);
 char buf[128];std::snprintf(buf,sizeof(buf),"court-promotion ruler=%d from=%d to=%d cities=%d",e.ruler,e.before,e.after,e.cities);
 note(buf);if(wake)SetEvent(wake);
}
static bool takePromotion(Promotion& e){
 AcquireSRWLockExclusive(&mailLock);
 const bool found=used>0;
 if(found){e=mail[head];head=(head+1)%8;--used;}
 ReleaseSRWLockExclusive(&mailLock);return found;
}
struct StatusSample {
 P world{},clock{},force{};
 int fid=0,ruler=0,date=0,cities=0,native=0;
 bool continues(const Context& c,int now)const{
   return world&&world==c.world&&clock==c.clock&&force==c.force&&fid==c.fid&&ruler==c.ruler&&now>=date;
 }
};
static StatusSample last{};
static int lastTier=0,baseTier=0;
static ULONGLONG sampledAt=0;
struct AccessState{StatusSample sample;int floor;bool declared;};
static SRWLOCK accessLock=SRWLOCK_INIT;
static AccessState accessState{};
static void publishAccess(const StatusSample& sample,int floor,bool declared){
 AcquireSRWLockExclusive(&accessLock);accessState={sample,floor,declared};ReleaseSRWLockExclusive(&accessLock);
}
static AccessState readAccess(){
 AcquireSRWLockShared(&accessLock);const auto copy=accessState;ReleaseSRWLockShared(&accessLock);return copy;
}
static void baseline(const Book& b,const Context& c){
 if(!b.ok)return;
 last={c.world,c.clock,c.force,b.force,b.ruler,b.date,b.cities,b.native};
 baseTier=b.initial;lastTier=b.tier;publishAccess(last,b.floor,b.crown);
}
static void onBoard(const Context& c,const StatusSample& sample);
static bool readStatus(void* menu,Context& c,StatusSample& s){
 __try{
   if(!menu)return false;
   int phase=field<int>(static_cast<P>(menu),0x470);
   if((phase!=1&&phase!=2)||!field<P>(static_cast<P>(menu),0x478)||!session(c,false))return false;
   bool mine[52]{};
   s={c.world,c.clock,c.force,c.fid,c.ruler,dateAt(c),countOwned(c,mine),field<BYTE>(c.force,0x47)};
   return s.cities>0&&s.date>0;
 }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
static void observe(void* menu,bool opening=false){
 const auto now=GetTickCount64();
 if(!opening&&sampledAt&&now-sampledAt<500)return;
 Context c{};StatusSample sample{};
 if(!readStatus(menu,c,sample))return;
 sampledAt=now;
 onBoard(c,sample);
 if(!supported(c.ruler))return;
 const bool continuing=last.continues(c,sample.date);
 if(continuing&&last.date==sample.date&&last.cities==sample.cities)return;
 const bool linked=sameSession(c,sample.date);
 if(!continuing)baseTier=linked?originalTier:titles::base(sample.native);
 const int floor=linked?current.floor:baseTier;
 const int next=std::max(floor,titles::level(sample.cities,linked&&current.declared));
 if(continuing&&next>lastTier&&nation(c.ruler)!=3)announce({sample.ruler,lastTier,next,sample.cities});
 last=sample;lastTier=next;publishAccess(last,floor,linked&&current.declared);
}
