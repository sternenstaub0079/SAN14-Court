#pragma once
namespace wuEffects {static bool water(shu::P,shu::P);inline int navalEffect(const shu::courts::View&,int);}
namespace fieldCommand {
using shu::P;
constexpr int poolOffset=0x7e838,slots=501;
static volatile LONG seen[2][2][2]{};
static bool registered(P world,P u){
 const auto first=uintptr_t(shu::field<P>(world,poolOffset));
 const auto off=uintptr_t(u)-first;
 if(!first||off<512||off>=slots*512u||off%512u)return false;
 return shu::field<P>(world,poolOffset+8*int(off/512))==u;
}
static bool deployed(P u,int id){
 return u&&shu::field<BYTE>(u,0x10)==1&&shu::field<WORD>(u,0x12)==id&&
        shu::field<WORD>(u,0x16)>0&&shu::field<WORD>(u,0x2a)<48400&&shu::valid(u);
}
static P find(P world,int id){
 // Hint only. Revalidate both the slot and the leader on every use.
 static volatile LONG last[6001]{};
 const int old=last[id];
 if(old>0&&old<slots){
   P u=shu::field<P>(world,poolOffset+old*8);
   if(deployed(u,id))return u;
 }
 for(int j=1;j<slots;++j){
   P u=shu::field<P>(world,poolOffset+8*j);
   if(deployed(u,id)){InterlockedExchange(last+id,j);return u;}
 }
 return nullptr;
}
struct Reading{int bp=0,dist=0,radius=0,eff=0;bool ai=false;};
static void inspect(P u,int id,Reading& r){
 using namespace shu;
 __try{
   courts::View v{};
   if(!(courts::bits(id)&0xc0))return;
   P p=nullptr;
   if((courts::aiBits[id]&0x40)&&courts::live&&courts::live->people&&id<courts::live->count)p=courts::live->people[id];
   if(!courts::member(v,id,p,true)||!registered(v.c.world,u)||!deployed(u,id))return;
   if(v.b->isWu()&&wuEffects::water(v.c.world,u)){r.bp=wuEffects::navalEffect(v,1000);r.ai=v.ai;}
   const auto& plan=v.ai?courts::live->houses[v.c.fid].command:playerCommand;
   const auto& c=v.c;
   int head=plan.chief;
   if(head<=0||head>=c.count||!bureau::current(c.people[head],c,head))return;
   P chief=head==id?u:find(c.world,head);
   if(!chief)return;
   const int d=commandStaff::distance(field<WORD>(u,0x2a),field<WORD>(chief,0x2a));
   if(d>6||(!d&&id!=head))return;
   auto power=plan.evaluate([&](int who){return who==head||(who>0&&who<c.count&&bureau::current(c.people[who],c,who));});
   if(!power.eff||d>power.range)return;
   r={r.bp+power.eff*(id==head?10:5),d,power.range,power.eff,v.ai};
 }__except(EXCEPTION_EXECUTE_HANDLER){courtDiag::caught("caught-Command",GetExceptionCode());}
}
static float apply(P u,float base,bool defense){
 if(!u||!(base>0.f)||!readInt(&ready)||!readInt(&headquarters::attackOnline)||!readInt(&headquarters::defenseOnline))return base;
 int id=0;
 __try{
    id=shu::field<WORD>(u,0x12);
    if(!(shu::courts::bits(id)&0xc0)||shu::field<BYTE>(u,0x10)!=1)return base;
 }__except(EXCEPTION_EXECUTE_HANDLER){return base;}
 Reading r{};
 AcquireSRWLockShared(&shu::lock);
 inspect(u,id,r);
 ReleaseSRWLockShared(&shu::lock);
 if(!r.bp)return base;
 float value=float(double(base)*(10000+r.bp)/10000.);
 auto& flag=seen[defense][r.ai][r.dist!=0];
 if(!flag&&!InterlockedExchange(&flag,1)){
   char text[178]{};
   std::snprintf(text,sizeof text,"field-command %s %s %s eff=%d range=%d dist=%d bp=%d base=%.4f result=%.4f",
      r.ai?"AI":"player",defense?"defense":"attack",r.dist?"ally":"chief",r.eff,r.radius,r.dist,r.bp,base,value);
   note(text);
 }
 return value;
}
}
