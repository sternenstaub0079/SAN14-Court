#pragma once
// Both CE calculations branch around the division while a regional officer is present.
// Adjust that contribution only. No changes to officer flags, global rates, or region data.
extern "C" void CourtDevGate();
extern "C" void CourtOrderGate();
#ifdef COURT_FIXTURE
extern "C" int CourtDevFixture(shu::P,shu::P,int,int);
extern "C" int CourtOrderFixture(shu::P,shu::P,int);
#endif
namespace hanAbsence {
using shu::P;
constexpr unsigned divisorAt=0x1a4d10c;
constexpr unsigned sites[]={0x268917,0x26c9c3};
constexpr unsigned char original[2][6]={{0x8b,0xc3,0x99,0x41,0xf7,0xfc},{0xf7,0x3d,0x43,0x07,0x7e,0x01}};
constexpr int recover(int normal,int reduced,int level){
 if(level<1||level>5||reduced<0||reduced>=normal)return reduced;
 // Round to the nearest ability point. Never return more than half of the loss.
 const auto gap=static_cast<long long>(normal)-reduced;
 return reduced+int(std::min(gap/2,(gap*level+5)/10));
}
static_assert(recover(100,50,0)==50&&recover(100,50,1)==55&&recover(100,50,5)==75);
static volatile LONG seen[2]{};
constexpr int relieved(int normal,int stock,int percent){
 if(percent<=0||percent>50||stock<0||normal<=stock)return stock;
 const long long gap=normal-stock;
 return stock+int(std::min(gap/2,(gap*percent+50)/100));
}
static int checked(P region,P person,int& id,int& members){
 using namespace shu;
 __try{
    courts::View v{};
    if(!region||!person||!courts::byForce(v,field<BYTE>(region,0x78)))return 0;
    const auto& c=v.c;auto teamTable=c.people;int teamLimit=c.count;auto teams=v.teams;
    const int w=v.b->realm(),t=w==3?1:0;
    if((w!=3&&w!=0)||v.b->tier<4||teams[t].wei!=w||!teams[t].count)return 0;
    id=field<WORD>(region,0x36);
    if(id<=0||id>=teamLimit||teamTable[id]!=person||field<WORD>(person,0x10)!=id)return 0;
    if(id==c.ruler){
       if(field<BYTE>(person,0xe6)!=1||!valid(person))return 0;
    }else if(!bureau::current(person,c,id))return 0;
    bool chief=false;
    for(int who:teams[t].id)if(who>0&&who<teamLimit&&bureau::current(teamTable[who],c,who)){
       ++members;chief|=who==teams[t].id[0];
    }
    if(!w){
       const auto& plan=v.ai?courts::live->houses[c.fid].march:playerMarch;
       return -plan.evaluate([&](int who){return who>0&&who<c.count&&bureau::current(c.people[who],c,who);}).relief();
    }
    return bureau::hanEffect(v,1,10);
 }__except(EXCEPTION_EXECUTE_HANDLER){courtDiag::caught("caught-HanAbsence",GetExceptionCode());return 0;}
}
static int apply(P region,P person,int normal,int divisor,int kind){
 if(divisor<=0)return normal;
 const int stock=normal/divisor;
 if(stock>=normal||normal<=0||!readInt(&headquarters::absenceOnline)||!readInt(&ready))return stock;
 int id=0,count=0;
 AcquireSRWLockShared(&shu::lock);
 const int percent=checked(region,person,id,count);
 ReleaseSRWLockShared(&shu::lock);
 if(!percent)return stock;
 const int value=percent<0?stock+int(((long long)(normal-stock)*(-percent)+5000)/10000):relieved(normal,stock,percent);
 // A preview and the settlement share this calculation. Limit logging to the first
 // actual change per tier, per calculation, in a session.
 const LONG bit=1L<<(percent<0?(-percent/100):(percent/2));
 if(value!=stock&&!(readInt(&seen[kind])&bit)&&!(InterlockedOr(&seen[kind],bit)&bit)){
    char line[172]{};
    std::snprintf(line,sizeof line,"han-absence calc=%s person=%d seats=%d relief=%d normal=%d stock=%d adjusted=%d",
      kind?"order":"development",id,count,percent<0?-percent/100:percent,normal,stock,value);
    note(line);
 }
 return value;
}
struct Check {unsigned addr,size;BYTE bytes[16];};
constexpr Check profile[]={
 {0x268615,12,{0x48,0x83,0xec,0x40,0x33,0xed,0xbe,0x01,0x00,0x00,0x00,0x41}},
 {0x268623,15,{0x48,0x8b,0xfa,0x4c,0x8b,0xe9,0x40,0x84,0xb2,0x5e,0x01,0x00,0x00,0x75,0x2d}},
 {0x268658,10,{0x44,0x8b,0xf5,0x85,0xc0,0x74,0x03,0x44,0x8b,0xf6}},
 {0x26866f,7,{0x44,0x8b,0x25,0x96,0x4a,0x7e,0x01}},
 {0x26890e,9,{0x89,0x44,0x24,0x34,0x45,0x85,0xf6,0x74,0x0d}},
 {0x26891d,10,{0x89,0x84,0x24,0x90,0x00,0x00,0x00,0x44,0x8b,0xfd}},
 {0x26c8d0,9,{0x48,0x83,0xec,0x20,0xbf,0x01,0x00,0x00,0x00}},
 {0x26c8d9,15,{0x48,0x8b,0xea,0x4c,0x8b,0xe9,0x40,0x84,0xba,0x5e,0x01,0x00,0x00,0x75,0x2e}},
 {0x26c90e,10,{0x85,0xc0,0x75,0x04,0x33,0xf6,0xeb,0x02,0x8b,0xf7}},
 {0x26c9b8,11,{0x89,0x4c,0x24,0x60,0x85,0xf6,0x74,0x0d,0x8b,0xc1,0x99}},
 {0x26c9c9,10,{0x89,0x44,0x24,0x60,0x45,0x33,0xff,0x4d,0x8d,0x75}},
};
static bool profileMatches(){
 for(const auto& c:profile)if(!shu::api->Readable(shu::image+c.addr,c.size)||memcmp(shu::image+c.addr,c.bytes,c.size))return false;
 return true;
}
static bool attach(){
 const auto* core=shu::api;
 if(!secretariat::supported()||readInt(&headquarters::absenceOnline)||!core->resolved||
    core->resolved->image_size<divisorAt+sizeof(int)||!core->Readable(shu::image+divisorAt,sizeof(int))||
    !profileMatches())return false;
 S14_Hook hooks[2]{};P relays[2]{};
 for(unsigned i=0;i<2;i++){
    auto& h=hooks[i];h.target=shu::image+sites[i];h.length=sizeof original[i];
    memcpy(h.expected,original[i],h.length);
    if(!core->Readable(h.target,h.length)||memcmp(h.target,h.expected,h.length))return false;
 }
 bool ok=true;
 for(unsigned i=0;i<2;i++){
    auto& h=hooks[i];relays[i]=core->MakeRelay(h.target,i?(const void*)&CourtOrderGate:(const void*)&CourtDevGate);
    if(!relays[i]){ok=false;break;}
    const auto rel=intptr_t(relays[i])-intptr_t(h.target+5);
    if(rel<INT32_MIN||rel>INT32_MAX){ok=false;break;}
    const auto d=int32_t(rel);
    h.replacement[0]=0xe8;memcpy(h.replacement+1,&d,4);h.replacement[5]=0x90;
 }
 if(!ok||!core->InstallHooks("SAN14CE.CourtView.HanAbsence",hooks,2)){
    for(auto r:relays)if(r)core->FreeRelay(r);
    return false;
 }
 for(const auto& h:hooks)if(memcmp(h.target,h.replacement,h.length))return false;
 InterlockedExchange(&headquarters::absenceOnline,1);
 return true;
}
}
extern "C" int CourtHanDevelopment(shu::P region,shu::P person,int normal,int divisor){
 return hanAbsence::apply(region,person,normal,divisor,0);
}
extern "C" int CourtHanOrder(shu::P region,shu::P person,int normal){
 return hanAbsence::apply(region,person,normal,shu::field<int>(shu::image,hanAbsence::divisorAt),1);
}
