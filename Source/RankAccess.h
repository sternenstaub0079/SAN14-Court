#pragma once
// Korean CE force rank representatives. Never write the force's rank or shared rank records.
// Keep the stock checks for each command, replacing only the rank input of the acting force.
namespace rankAccess {
using shu::P;
constexpr int byTier[5]={9,4,3,2,1};
constexpr int tierFor(int raw){
 for(int t=0;t<5;t++)if(raw==byTier[t])return t;
 return -1;
}
constexpr int allowed(int tier){return tier==0?0:tier==1?7:15;}
constexpr int native(int n){return n>=0&&n<=12?n:0;}
constexpr bool lower(int raw){return raw>=4&&raw<=8;}
static volatile LONG connected{},seen[10]{};
// A real force in a scenario may be controlled by the player or by the AI.
// Preserve editor stand-ins, empty entries and special titles.
static int ordinary(P world,P force){
 if(!world||!force||!shu::valid(force))return false;
 const int ruler=shu::field<WORD>(force,0x10);
 if(ruler<1||ruler>6000)return false;
 for(int i=1;i<=51;++i)if(shu::field<P>(world,0xdf30+8*i)==force)return i;
 return false;
}
static int resolve(const shu::Context& c){
 using namespace shu;
 const auto cached=readAccess();
 const int day=dateAt(c);
 if(day<=0||!supported(c.ruler))return -1;
 const bool known=cached.sample.continues(c,day);
 const int floor=known?cached.floor:titles::base(c.force[0x47]);
 bool mine[52]{};
 const int cities=countOwned(c,mine);
 if(cities<1||floor<0||floor>4)return -1;
 return std::max(floor,titles::level(cities,known&&cached.declared));
}
static void mark(int where,int tier){
 if(where<0||where>=10||tier<0||tier>4)return;
 const LONG bit=1L<<tier;
 if(seen[where]&bit||InterlockedOr(seen+where,bit)&bit)return;
 static const char* const stage[]={"area","enclose","attack","surrender","expedition","hire","research","research-ui","command","ai"};
 char line[120]{};
 std::snprintf(line,sizeof(line),"rank-check path=%s tier=%d reference=%d",stage[where],tier,byTier[tier]);note(line);
}
static int mapped(P force,int path){
 using namespace shu;
 const int raw=native(force?force[0x47]:0);
 if(!force||!readInt(&connected)||!readInt(&ready))return raw;
 __try{
    Context c{};
    const bool active=session(c,false);
    if(active&&force==c.force&&nation(c.ruler)==3){
      const auto cache=readAccess();
      if(cache.sample.continues(c,dateAt(c))&&cache.declared&&raw>=1&&raw<=9)return byTier[4];
    }
    if(!active||c.force!=force||!supported(c.ruler)||nation(c.ruler)==3){
      if(raw<1||raw>9)return raw;
      const int fid=ordinary(c.world,force);
      if(!fid)return raw;
      const int level=cityRanks::resolve(c,fid,force,raw);
      mark(path,level);return byTier[level];
    }
    const int level=resolve(c);
    if(level<0)return raw;
    mark(path,level);return byTier[level];
 }__except(EXCEPTION_EXECUTE_HANDLER){courtDiag::caught("caught-RankAccess",GetExceptionCode());return raw;}
}
template<int I>static int __fastcall id(P force){return mapped(force,I);}
static P record(P world,int slot){return shu::field<P>(world,0x78490+8*native(slot));}
template<int I>static P __fastcall diplomacy(P world,P force){return record(world,mapped(force,I));}
template<int I>static P __fastcall research(P force){
 P world=shu::field<P>(shu::image,0x2780f60);
 return record(world,mapped(force,I));
}
// The game's command allowance lives on the player's clock. Use its existing setter
// after a board sample rather than writing to the clock or touching any troop data.
using Allowance=int(__fastcall*)(P,int);
static Allowance commandSet{};
static ULONGLONG nextRead{};
static void syncCommand(){
 using namespace shu;
 if(!readInt(&connected)||!readInt(&ready)||!commandSet)return;
 const auto now=GetTickCount64();if(now<nextRead)return;nextRead=now+500;
 __try{
    Context c{};
    if(!session(c,false)||!api->Readable(c.clock,0x165e))return;
    const bool special=supported(c.ruler)&&nation(c.ruler)!=3;
    if(!special&&!lower(c.force[0x47])&&(c.force[0x47]<1||c.force[0x47]>9||!cityRanks::playing(c)))return;
    const auto cache=readAccess();
    if(special&&!cache.sample.continues(c,dateAt(c)))return;
    const int t=special?resolve(c):tierFor(mapped(c.force,-1));if(t<0)return;
    const int slot=byTier[t];P row=record(c.world,slot);
    if(!row||!valid(row)||row[0xb3]>5)return;
    if(c.clock[0x165d]!=row[0xb3]&&commandSet(c.force,slot))mark(8,t);
 }__except(EXCEPTION_EXECUTE_HANDLER){return;}
}
struct Site{unsigned at;int len,offset;BYTE stock[16],replacement[16];};
// All sites use the existing ModCore relay ABI and the caller's x64 home space.
// The indexed table reads and bit tests following these sites are native.
constexpr Site sites[]={
 {0x42e75d,9,3,{0x0f,0xb6,0x46,0x47,0x83,0xf8,12,0x77,0x13},{0x48,0x8b,0xce,0xe8,0,0,0,0,0x90}},
 {0x4308a7,9,3,{0x0f,0xb6,0x47,0x47,0x83,0xf8,12,0x77,0x13},{0x48,0x8b,0xcf,0xe8,0,0,0,0,0x90}},
 {0x70e8c9,8,0,{0x48,0x8b,0x9c,0xc1,0x90,0x84,7,0},{0xe8,0,0,0,0,0x48,0x8b,0xd8}},
 {0x70ed98,8,0,{0x48,0x8b,0xbc,0xc1,0x90,0x84,7,0},{0xe8,0,0,0,0,0x48,0x8b,0xf8}},
 {0x8838a3,9,3,{0x0f,0xb6,0x43,0x47,0x83,0xf8,12,0x77,0x25},{0x48,0x8b,0xcb,0xe8,0,0,0,0,0x90}},
 {0x232842,9,3,{0x0f,0xb6,0x43,0x47,0x83,0xf8,12,0x77,0x13},{0x48,0x8b,0xcb,0xe8,0,0,0,0,0x90}},
 {0x2c66f9,5,0,{0xe8,2,0x29,0xd9,0xff},{0xe8,0,0,0,0}},
 {0x8a5ab9,16,3,{0x0f,0xb6,0x48,0x47,0x48,0x8b,5,0x9c,0xb4,0xed,1,0x83,0xf9,12,0x77,0x0a},
  {0x48,0x8b,0xc8,0xe8,0,0,0,0,0x48,0x8b,0xc8,0xeb,0x14,0x90,0x90,0x90}},
 // CE AI force-rank condition: use the same rank record for the existing bit test.
 {0xae70d,16,3,{0x0f,0xb6,0x48,0x47,0x48,0x8b,5,0x48,0x28,0x6d,2,0x83,0xf9,12,0x77,0x0a},
  {0x48,0x8b,0xc8,0xe8,0,0,0,0,0x48,0x8b,0xd0,0xeb,0x14,0x90,0x90,0x90}}
};
constexpr BYTE setEntry[]={0x48,0x89,0x5c,0x24,8,0x57,0x48,0x83,0xec,0x20,0x48,0x63,0xda,0x48,0x8b,0xf9};
static bool install(){
 auto core=shu::api;
 if(!secretariat::supported()||readInt(&connected)||!courtCommand::match(0x2f0500,setEntry))return false;
 constexpr int count=sizeof sites/sizeof sites[0];
 const void* handlers[]={(const void*)&id<0>,(const void*)&id<1>,(const void*)&diplomacy<2>,(const void*)&diplomacy<3>,
                          (const void*)&id<4>,(const void*)&id<5>,(const void*)&research<6>,(const void*)&research<7>,(const void*)&research<9>};
 static_assert(sizeof handlers/sizeof handlers[0]==count);
 S14_Hook hooks[count]{};P relay[count]{};
 for(int i=0;i<count;++i){
   const auto& s=sites[i];auto& h=hooks[i];
   h.target=shu::image+s.at;h.length=s.len;
   if(!core->Readable(h.target,h.length)||memcmp(h.target,s.stock,h.length)){
     char msg[64]{};std::snprintf(msg,sizeof msg,"rank-profile-unavailable path=%d",i);note(msg);return false;
   }
   memcpy(h.expected,s.stock,h.length);memcpy(h.replacement,s.replacement,h.length);
 }
 bool ok=true;
 for(int i=0;i<count;++i){
   auto& h=hooks[i];auto off=sites[i].offset;
   auto* call=h.target+off;
   relay[i]=core->MakeRelay(call,handlers[i]);
   if(!relay[i]){ok=false;break;}
   auto d=intptr_t(relay[i])-intptr_t(call+5);
   if(d<INT32_MIN||d>INT32_MAX){ok=false;break;}
   int32_t rel=int32_t(d);memcpy(h.replacement+off+1,&rel,4);
 }
 if(!ok||!core->InstallHooks("SAN14CE.CourtView.RankAccess",hooks,count)){
   for(auto p:relay)if(p)core->FreeRelay(p);
   return false;
 }
 for(auto& h:hooks)if(memcmp(h.target,h.replacement,h.length))return false;
 commandSet=shu::fn<Allowance>(0x2f0500);InterlockedExchange(&connected,1);return true;
}
}
