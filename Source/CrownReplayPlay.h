#pragma once
namespace crownReplay {
static bool qualified(const accession::Scene& e,const shu::Context& c){
 using namespace shu;
 if(!fits(e)||!c.world||!c.clock||dateAt(c)!=e.date||e.ai==(e.force==c.fid)||nation(e.ruler)!=e.realm)return false;
 P f=field<P>(c.world,0xdf30+8*e.force);
 if(!valid(f)||field<WORD>(f,16)!=e.ruler||f[0x48]!=e.country||(e.ai&&f[0x47]!=1))return false;
 S14_Limits lim{};
 if(!api||!api->resolved||!api->resolved->ReadLimits||api->resolved->ReadLimits(&lim)<0||lim.officer_max>6001||
    int(lim.officer_max)<=std::max(e.ruler,e.envoyId))return false;
 auto people=reinterpret_cast<P*>(c.world+lim.person_table);
 P officer=people[e.envoyId],king=people[e.ruler];
 if(!valid(king)||king[0xe6]!=1||field<WORD>(king,16)!=e.ruler||field<WORD>(king,0xe2)!=e.home||
    !valid(officer)||field<WORD>(officer,16)!=e.envoyId||officer[0xe6]<2||officer[0xe6]>4||
    !officer[0xe0]||officer[0xe0]>=52)return false;
 P corps=field<P>(c.world,0xe0d0+8*officer[0xe0]);
 if(!valid(corps)||corps[0x10]!=e.force)return false;
 if(e.realm==1){
    int emperor=field<WORD>(c.clock,0x1654);
    if(!emperor||emperor>=int(lim.officer_max)||!valid(people[emperor])||emperor==e.ruler)return false;
 }
 return true;
}
static bool readyScript(const accession::Scene& e){
 using namespace shu;
 P eventData=field<P>(image,0x27872f0);
 P interval[2]{};
 if(!eventData||!field<P>(eventData,0))return false;
 fn<P*(*)(P,P*,int)>(0x3da480)(eventData,interval,e.id());
 const auto size=rows[e.realm]*sizeof(Row);
 return interval[0]&&interval[1]==interval[0]+size&&api->Readable(interval[0],size)&&
        script(e.realm,reinterpret_cast<const int*>(interval[0]),rows[e.realm],image+table);
}
using QueueView=void(__fastcall*)(P,const char*,const int*,uintptr_t*);
static bool enqueue(const accession::Scene& e,const shu::Context& c,P engine,QueueView send){
 using namespace shu;
 // Same constructor record and empty continuation as the event gallery.
 // The normal scenario event entry point is intentionally never used.
 int args[8]={e.id(),3,0,0,0,0,1,0};
 alignas(16) uintptr_t done[8]{};
 send(engine,"CCollectionEventPlaybackState",args,done);
 P v=field<P>(image,0x27d6c88);
 if(!v||field<P>(v,0)!=image+viewer||field<int>(v,0x808)!=e.id()||
    field<int>(v,0x9e8)!=1||field<P>(v,0x850)!=v)return false;
 current={v,c.world,field<P>(c.world,0xdf30+8*e.force),c.clock,e};
 char msg[176]{};
 std::snprintf(msg,sizeof msg,"accession-replay event=%d owner=%s ruler=%d speaker=%d kingdom=%d date=%d",
     e.id(),e.ai?"ai":"player",e.ruler,e.envoyId,e.country,e.date);note(msg);
 return true;
}
static bool start(void* menu,const shu::Context& c,const accession::Scene& e){
 using namespace shu;
 if(!installed||!menu||!image||!layout(image)){note("accession-fallback-layout");return false;}
 __try{
   if(!fits(e)){note("accession-fallback-name-or-envoy");return false;}
   if(!qualified(e,c)){note("accession-fallback-cast");return false;}
   if(field<P>(image,0x27d6c88)){note("accession-fallback-playback");return false;}
   if(!fn<bool(*)(void*)>(0x572670)(menu)||fn<bool(*)()>(0x335110)()){note("accession-fallback-menu");return false;}
   if(!readyScript(e)){note("accession-fallback-script");return false;}
   P engine=fn<P(*)()>(0x11040)();
   if(!engine||field<uint64_t>(engine,0x30)!=0){note("accession-fallback-transition");return false;}
   if(!enqueue(e,c,engine,fn<QueueView>(0x589d20))){note("accession-fallback-view");return false;}
   return true;
 }__except(EXCEPTION_EXECUTE_HANDLER){installed=false;courtDiag::caught("accession-replay-failed",GetExceptionCode());return false;}
}
}
