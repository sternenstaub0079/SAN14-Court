#pragma once
// Korean CE unit defense. The native float result is consumed by the battle
// pair, forecasts, roster and inspection panels. Never modify a unit record.
namespace wuDefense {
using shu::P;
using Calc=float(__fastcall*)(float,P,P,P,int,int);
static Calc stock{};
enum Path { Battle, Panel, Estimate };
struct Site {int at; Path path;};
constexpr int target=0x2ac0a0;
constexpr Site sites[]={
 {0x464c5,Estimate},{0x4857a,Estimate},{0x4a03d,Estimate},{0x4d3f5,Estimate},
 {0x87e9a,Panel},{0xc02a2,Estimate},{0x16ba55,Battle},{0x192dbf,Estimate},
 {0x342fbb,Panel},{0x3430ba,Panel},{0x7fc9c1,Estimate},{0x7fca3d,Estimate},
 {0x916382,Estimate},{0x9163e5,Estimate},{0x9261d5,Panel},{0x9261fe,Panel},
 {0x929b2e,Estimate},{0x929b91,Estimate}
};
constexpr int count=int(sizeof(sites)/sizeof(*sites));
struct Marker{int site,len; BYTE bytes[16];};
constexpr Marker markers[]={
 {0x2ac0a0,9,{0x40,0x55,0x57,0x41,0x54,0x41,0x56,0x41,0x57}},
 {0x2ac0cb,16,{0x48,0x8b,0xca,0x49,0x8b,0xe9,0x4d,0x8b,0xf0,0x48,0x8b,0xfa,0x44,0x0f,0x28,0xd8}},
 {0x16ba5a,7,{0x83,0x7b,0x04,0x1b,0x0f,0x28,0xc8}},
 {0x16bab5,7,{0xf3,0x42,0x0f,0x11,0x4c,0xbf,0x08}},
 {0x16b841,13,{0xf3,0x0f,0x10,0x45,0x1c,0x49,0x8b,0xca,0xf3,0x0f,0x10,0x55,0x08}},
 {0x16b86c,5,{0xe8,0x0f,0xf9,0xff,0xff}},
 {0x16b434,5,{0xf3,0x0f,0x5c,0x45,0x77}},
 {0x342fd4,8,{0xf3,0x0f,0x2c,0xc0,0x41,0x89,0x46,0x10}}
};
template<int path> static float __fastcall calc(float power,P u,P structure,P form,int flags,int preview){
 return fieldCommand::apply(u,stock(power,u,structure,form,flags,preview),true);
}
static bool profile(){
 auto core=shu::api;
 if(!core||!core->Readable||!shu::image)return false;
 for(auto& m:markers){
   P p=shu::image+m.site;if(!core->Readable(p,m.len)||memcmp(p,m.bytes,m.len))return false;
 }
 for(auto& s:sites){
   P p=shu::image+s.at;int32_t rel=target-(s.at+5);
   if(!core->Readable(p,5)||*p!=0xe8||memcmp(p+1,&rel,4))return false;
 }
 return true;
}
static bool attach(){
 auto core=shu::api;
 if(!profile()||!wuEffects::terrainProfile()){note("wu-defense-profile-mismatch");return false;}
 if(!core->InstallHooks||!core->MakeRelay||!core->FreeRelay||readInt(&headquarters::defenseOnline))return false;
 stock=shu::fn<Calc>(target);
 const Calc fun[]={calc<Battle>,calc<Panel>,calc<Estimate>};
 S14_Hook set[count]{};P relay[count]{};bool ok=true;
 for(int j=0;j<count;j++){
   const auto& s=sites[j];auto& h=set[j];
   h.target=shu::image+s.at;h.length=5;h.expected[0]=0xe8;
   int32_t from=target-(s.at+5);memcpy(h.expected+1,&from,4);
   auto p=relay[j]=core->MakeRelay(h.target,(const void*)fun[s.path]);
   auto dist=intptr_t(p)-intptr_t(h.target+5);
   if(!p||dist<INT32_MIN||dist>INT32_MAX){ok=false;break;}
   int32_t rel=int32_t(dist);h.replacement[0]=0xe8;memcpy(h.replacement+1,&rel,4);
 }
 // R43 accepts 1..16 sites per registration. Keep the native result until
 // both groups are live. Registered relays are owned by the core.
 constexpr int group=9;
 static_assert(count==2*group&&group<=16);
 if(!ok||!core->InstallHooks("SAN14CE.CourtView.WuDefenseA",set,group)){
    note(ok?"wu-defense-group-a-rejected":"wu-defense-relay-unavailable");
    for(auto p:relay)if(p)core->FreeRelay(p);
    return false;
 }
 if(!core->InstallHooks("SAN14CE.CourtView.WuDefenseB",set+group,group)){
    for(int i=group;i<count;i++)core->FreeRelay(relay[i]);
    note("wu-defense-group-b-rejected");return false;
 }
 InterlockedExchange(&headquarters::defenseOnline,1);return true;
}
}
