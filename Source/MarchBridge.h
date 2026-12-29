#pragma once
// CE KO. Only the normal return of the shared mobility calculation is adjusted.
// Preserve the caller, original entry and step costs: SeasonRules uses the caller
// to distinguish terrain-only path weights from actual, weather-scaled speed.
extern "C" void CourtMarchGate();
#ifdef COURT_FIXTURE
extern "C" float CourtMarchFixture(shu::P,float);
#endif
namespace shuMarch {
using shu::P;
static volatile LONG seen[4]{};
static int inspect(P u,int& bucket){
 using namespace shu;
 __try{
    courts::View v{};
    const int id=field<WORD>(u,0x12);
    if(!(courts::bits(id)&0x80))return 0;
    P officer=nullptr;
    if((courts::aiBits[id]&0x80)&&courts::live&&id<courts::live->count&&courts::live->people)
       officer=courts::live->people[id];
    if(!courts::member(v,id,officer,true))return 0;
    if(v.b->isWu())return wuEffects::water(v.c.world,u)?wuEffects::navalEffect(v,2000):0;
    if(v.b->realm()!=0)return 0;
    bucket=(v.ai?2:0)+(field<BYTE>(u,0x10)==2);
    const auto& plan=v.ai?courts::live->houses[v.c.fid].march:playerMarch;
    const auto& c=v.c;
    const auto effect=plan.evaluate([&](int who){return who>0&&who<c.count&&bureau::current(c.people[who],c,who);});
    return (bucket&1)?effect.transport():effect.battle();
 }__except(EXCEPTION_EXECUTE_HANDLER){courtDiag::caught("caught-March",GetExceptionCode());return 0;}
}
static float scaled(float base,int bp){
 return bp>0&&bp<=2000&&base>0.f&&base<1000000.f?float(double(base)*(10000+bp)/10000.0):base;
}
static float apply(P u,float base){
 using namespace shu;
 if(!u||!(base>0.f)||!readInt(&headquarters::marchOnline)||!readInt(&ready))return base;
 __try{
    const int type=field<BYTE>(u,0x10);
    if((type!=1&&type!=2)||!(courts::bits(field<WORD>(u,0x12))&0x80))return base;
 }__except(EXCEPTION_EXECUTE_HANDLER){return base;}
 int bucket=0;
 AcquireSRWLockShared(&shu::lock);
 const int bp=inspect(u,bucket);
 ReleaseSRWLockShared(&shu::lock);
 if(!bp)return base;
 const float value=scaled(base,bp);
 if(!seen[bucket]&&!InterlockedExchange(seen+bucket,1)){
    char msg[155]{};
    std::snprintf(msg,sizeof msg,"shu-march %s %s bp=%d before-season=%.4f court=%.4f",bucket&2?"AI":"player",bucket&1?"transport":"troops",bp,base,value);
    note(msg);
 }
 return value;
}
constexpr int site=0x2b2a52;
constexpr BYTE stock[]={0x0f,0x28,0xc6,0x0f,0x28,0xb4,0x24,0xd0,0x02,0,0};
static bool attach(){
 if(!secretariat::supported()||readInt(&headquarters::marchOnline))return false;
 const auto core=shu::api;
 constexpr BYTE owner[]={0x48,0x8b,0xf9};
 constexpr BYTE prior[]={0x0f,0x28,0xbc,0x24,0xc0,2,0,0};
 constexpr BYTE after[]={0x48,0x8b,0x9c,0x24,0x38,3,0,0};
 auto check=[&](int at,const auto& bytes){
   const auto p=shu::image+at;
   return core->Readable(p,sizeof(bytes))&&!memcmp(p,bytes,sizeof(bytes));
 };
 if(!check(0x2b2584,owner)||!check(site-8,prior)||!check(site,stock)||!check(site+sizeof(stock),after))return false;
 S14_Hook h{};h.target=shu::image+site;h.length=sizeof(stock);
 memcpy(h.expected,stock,sizeof stock);
 auto relay=core->MakeRelay(h.target,(const void*)&CourtMarchGate);
 if(!relay)return false;
 const auto d=intptr_t(relay)-intptr_t(h.target+5);
 if(d<INT32_MIN||d>INT32_MAX){core->FreeRelay(relay);return false;}
 const int32_t rel=int32_t(d);
 memset(h.replacement,0x90,sizeof stock);h.replacement[0]=0xe8;memcpy(h.replacement+1,&rel,4);
 if(!core->InstallHooks("SAN14CE.CourtView.ShuMarch",&h,1)){core->FreeRelay(relay);return false;}
 if(memcmp(h.target,h.replacement,sizeof stock))return false;
 InterlockedExchange(&headquarters::marchOnline,1);return true;
}
}
extern "C" float CourtMarchValue(shu::P unit,float source){return shuMarch::apply(unit,source);}
