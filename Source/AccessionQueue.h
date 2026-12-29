#pragma once
// One writer (strategy) and one reader (UI). One possible accession per force.
namespace ceremonies {
static SRWLOCK gate=SRWLOCK_INIT;
static accession::Scene batch[52]{};
static int first=0,n=0;
static accession::Scene awaiting{};
static volatile LONG promptReady=0;
static bool nameDue(const Context& c,int day){
 AcquireSRWLockExclusive(&gate);
 const bool due=awaiting.ruler&&awaiting.force==c.fid&&awaiting.ruler==c.ruler&&awaiting.date==day;
 awaiting={};InterlockedExchange(&promptReady,0);ReleaseSRWLockExclusive(&gate);
 return due&&c.force&&c.force[0x48]==0;
}
static void clear(){
 AcquireSRWLockExclusive(&gate);first=n=0;awaiting={};InterlockedExchange(&promptReady,0);ReleaseSRWLockExclusive(&gate);
}
static bool pendingEvent(){
 AcquireSRWLockShared(&gate);bool available=n>0;ReleaseSRWLockShared(&gate);return available;
}
static void push(const Book& b,bool ai=true){
 auto e=accession::make(b,ai);e.detached=true;
 AcquireSRWLockExclusive(&gate);
 const bool ok=e.valid()&&n<52;
 if(ok)batch[(first+n++)%52]=e;
 ReleaseSRWLockExclusive(&gate);
 if(!ok)note("accession-queue-unavailable");
}
static bool peek(accession::Scene& e){
 AcquireSRWLockShared(&gate);
 const bool ok=n>0;if(ok)e=batch[first];
 ReleaseSRWLockShared(&gate);return ok;
}
static bool pop(accession::Scene& e){
 AcquireSRWLockExclusive(&gate);
 bool ok=n>0;
 if(ok){
    e=batch[first];first=(first+1)%52;--n;
    if(!e.ai&&!e.country){awaiting=e;InterlockedExchange(&promptReady,1);}
 }
 ReleaseSRWLockExclusive(&gate);
 return ok;
}
}
