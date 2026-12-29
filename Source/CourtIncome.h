#pragma once
// All amounts are fed into the existing CE settlement routines. There is no
// second city debit, recurring timer, or independent grant on save/load.
extern "C" void CourtPayGate();
extern "C" void CourtScoutGate();
namespace courtIncome {
using shu::P;
using Eval=int(__fastcall*)(P,int);
using One=int(__fastcall*)(P);
using Home=int(__fastcall*)(P,P,P);
using Scout=int(__fastcall*)(P,P,P,int,int);
static Eval trait{};
static One playerForce{},turnOrders{},intelLimit{};
static Home homeInput{};
static Scout scoutInput{};
static volatile LONG observed[5]{};
static void report(int kind,int from,int to){
 if(readInt(&observed[kind])||InterlockedExchange(observed+kind,1))return;
 const char* tag[]={"pay-base","spy-home","spy-scout","orders","spy-forecast"};
 char line[120]{};
 std::snprintf(line,sizeof line,"court-%s before=%d after=%d",tag[kind],from,to);note(line);
}
// One base payment per officer, before CE applies traits and policy.
static int payLocked(P person,int prior){
 using namespace shu;
 courts::Office o{};bool dual=false;P worldRef=nullptr;
 return courts::lookup(person,o,dual,worldRef)&&o.pay?int(o.pay):prior;
}
static int pay(P person,int prior){
 if(!readInt(&ready)||!readInt(&headquarters::payOnline))return prior;
 AcquireSRWLockShared(&shu::lock);
 const int value=payLocked(person,prior);
 ReleaseSRWLockShared(&shu::lock);
 if(value!=prior)report(0,prior,value);
 return value;
}
static int liveLevel(const shu::courts::View& v,int tab){
 const auto& t=v.teams[tab];const auto& c=v.c;
 int validCount=0;
 for(int id:t.id)if(id>0&&id<c.count&&bureau::current(c.people[id],c,id))++validCount;
 if(tab==3)return bureau::hanEffect(v,3,2);
 if(tab==1)return validCount*10/11;
 return headquarters::grade(tab,validCount,false,t.wei);
}
static int levelLocked(P owner,P officer,P district,bool orders,P& actualDistrict){
 using namespace shu;
 __try{
   courts::View v{};const auto& c=v.c;
   if(orders){
     if(!district||!courts::byForce(v,field<BYTE>(district,0x10))||
        field<WORD>(district,0x12)!=c.ruler||c.ruler<1||c.ruler>=c.count||!c.people[c.ruler])return 0;
     const int d=field<BYTE>(c.people[c.ruler],0xe0);
     if(d<1||d>51||field<P>(c.world,0xe0d0+8*d)!=district)return 0;
     return liveLevel(v,v.b->realm()==3?3:1);
   }
   if(!officer||!courts::member(v,field<WORD>(officer,0x10),officer,true)||v.b->realm()!=1||owner!=c.force)return 0;
   const int d=field<BYTE>(officer,0xe0);
   actualDistrict=field<P>(c.world,0xe0d0+8*d);
   if(!actualDistrict||!valid(actualDistrict)||field<BYTE>(actualDistrict,0x10)!=c.fid)return 0;
   return liveLevel(v,0);
 }__except(EXCEPTION_EXECUTE_HANDLER){courtDiag::caught("caught-CourtIncome",GetExceptionCode());return 0;}
}
static int level(P owner,P officer,P district,bool orders,P& actualDistrict){
 if(!readInt(&ready))return 0;
 AcquireSRWLockShared(&shu::lock);
 int n=levelLocked(owner,officer,district,orders,actualDistrict);
 ReleaseSRWLockShared(&shu::lock);
 return n;
}
static int __fastcall issue(P district){
 const int base=turnOrders(district);
 if(base<0||base>=200||!readInt(&headquarters::orderOnline))return base;
 P unused{};
 int n=level(nullptr,nullptr,district,true,unused);
 int value=std::min(200,base+n);
 if(n)report(3,base,value);
 return value;
}
constexpr int increase(int n,int lv,int maxValue){
 if(n<=0||lv<1||lv>5||maxValue<=n)return n;
 return n+std::min(maxValue-n,int((static_cast<long long>(n)*lv)/20));
}
static int boosted(int n,P force,P agent,int kind,bool unbounded=false){
 if(n<=0||!readInt(&headquarters::spyOnline))return n;
 P district{};
 int lv=level(force,agent,nullptr,false,district);
 if(!lv)return n;
 int cap=INT_MAX;
 if(kind==1){
   int left=intelLimit(district),balance=shu::field<int>(district,0x24);
   if(balance<0||left<=balance)return n;
   cap=left-balance;
 }else if(!unbounded)cap=shu::field<int>(shu::image,0x1a4b5e8);
 int result=increase(n,lv,cap);
 if(result!=n)report(kind,n,result);
 return result;
}
static int __fastcall home(P force,P target,P person){
 return boosted(homeInput(force,target,person),force,person,1);
}
static int __fastcall forecast(P force,P target,P person,int days,int uncapped){
 return boosted(scoutInput(force,target,person,days,uncapped),force,person,4,uncapped!=0);
}
using wuEffects::Entry;
using wuEffects::Marker;
using wuEffects::markersOK;
static bool attachPay(){
 constexpr Marker signature[]={
 {0x2b6d90,9,{0x40,0x56,0x48,0x83,0xec,0x20,0x48,0x8b,0xf1}},
 {0x2b6e18,15,{0xba,0x2e,0,0,0,0x48,0x8b,0xce,0x0f,0x45,0x3d,0x21,0x64,0x79,0x01}},
 {0x2b6e2c,9,{0x8b,0x0d,0xc2,0x62,0x79,1,0x0f,0xaf,0xc8}},
 {0x2b6e8c,4,{0x2b,0xfa,0x2b,0xfb}}};
 if(!markersOK(signature))return false;
 constexpr Entry site[]={{0x2b6e27,0}};
 trait=shu::fn<Eval>(0x2b5120);
 auto cb=&CourtPayGate;
 if(!wuEffects::install(site,0x2b5120,&cb,"SAN14CE.CourtView.Pay"))return false;
 InterlockedExchange(&headquarters::payOnline,1);return true;
}
static bool attachOrders(){
 constexpr Marker signature[]={
 {0x267410,10,{0x40,0x55,0x56,0x57,0x41,0x54,0x41,0x55,0x41,0x56}},
 {0x259529,3,{0x48,0x8b,0xce}},
 {0x259531,8,{0x8b,0xf8,0x39,0x05,0x5f,0x3d,0x7f,1}}};
 if(!markersOK(signature))return false;
 constexpr Entry site[]={{0x25952c,0}};
 turnOrders=shu::fn<One>(0x267410);
 auto cb=&issue;
 if(!wuEffects::install(site,0x267410,&cb,"SAN14CE.CourtView.Orders"))return false;
 InterlockedExchange(&headquarters::orderOnline,1);return true;
}
static bool attachIntel(){
 constexpr Marker signature[]={
 {0x26cc10,10,{0x40,0x55,0x56,0x41,0x56,0x48,0x83,0xec,0x30,0x4c}},
 {0x305ae5,7,{0x44,0x8b,0xf8,0x85,0xc0,0x0f,0x8e}},
 {0x6be180,10,{0x48,0x89,0x5c,0x24,8,0x48,0x89,0x6c,0x24,0x10}},
 {0x1f97e7,10,{0x44,0x8b,0xf0,0x44,0x8b,0x44,0x24,0x74,0x89,0x84}},
 {0x1f9849,11,{0x48,0x8b,0xcd,0x85,0xd2,0x0f,0x84,0x30,0x04,0,0}},
 {0x1f9859,8,{0x85,0xc0,0x0f,0x84,0xe2,1,0,0}},
 {0x1f9c59,8,{0x41,3,0xfe,0x3b,0xc7,0x0f,0x4c,0xf8}}};
 if(!markersOK(signature))return false;
 constexpr Entry reportSites[]={{0x26d0fa,0},{0x305ae0,0},{0x6b2946,0},{0x6b29b1,0},{0x77b4cc,0}};
 constexpr Entry success[]={{0x1f9854,0}},display[]={{0x77aa7a,0}};
 intelLimit=shu::fn<One>(0x232c10);playerForce=shu::fn<One>(0x235150);
 homeInput=shu::fn<Home>(0x26cc10);scoutInput=shu::fn<Scout>(0x6be180);
 auto a=&home;auto b=&CourtScoutGate;auto c=&forecast;
 if(!wuEffects::install(reportSites,0x26cc10,&a,"SAN14CE.CourtView.SpyHome")||
    !wuEffects::install(success,0x235150,&b,"SAN14CE.CourtView.SpyAway")||
    !wuEffects::install(display,0x6be180,&c,"SAN14CE.CourtView.SpyPreview"))return false;
 InterlockedExchange(&headquarters::spyOnline,1);return true;
}
}
// Keep the native trait lookup and all subsequent CE trait / policy math intact.
// Gates consume the upper half of the pair, leaving the original return in EAX.
extern "C" uint64_t CourtPayPair(shu::P p,int which,int prior){
 int n=which==0x2e?courtIncome::pay(p,prior):prior;
 int v=courtIncome::trait(p,which);
 return (uint64_t(uint32_t(n))<<32)|uint32_t(v);
}
extern "C" uint64_t CourtScoutPair(shu::P force,shu::P agent,int amount){
 int n=courtIncome::boosted(amount,force,agent,2);
 int v=courtIncome::playerForce(force);
 return (uint64_t(uint32_t(n))<<32)|uint32_t(v);
}
