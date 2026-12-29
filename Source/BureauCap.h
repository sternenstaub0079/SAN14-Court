#pragma once
// Korean CE. Restrict the extension to battle units. Keep the original unit
// getter intact: its other consumers (notably garrison merging) need stock limits.
namespace bureauCap {
using shu::P;
using Getter=int(__fastcall*)(P);
static Getter stock{};
static volatile LONG seen{};
enum Path { Store, Change, Combat, Panel };
static int add(P u,int limit){
 if(!u||limit<=0||limit>=255||shu::field<BYTE>(u,0x10)!=1)return limit;
 const int level=bureau::level(nullptr,shu::field<WORD>(u,0x12));
 return std::min(255,limit+level);
}
template<int path> static int __fastcall effective(P u){
 const int base=stock(u);
 if(!readInt(&headquarters::limitOnline))return base;
 const int result=add(u,base);
 if(result!=base){
    LONG bit=1L<<path;
    if(!(seen&bit)&&!(InterlockedOr(&seen,bit)&bit)){
       static constexpr const char* paths[]={"store","change","combat","panel"};
       char s[120]{};std::snprintf(s,sizeof(s),"bureau-limit path=%s person=%d base=%d max=%d",
          paths[path],int(shu::field<WORD>(u,0x12)),base,result);note(s);
    }
 }
 return result;
}
struct Entry {unsigned site; int path; BYTE after[4];};
constexpr unsigned getter=0x230460,writeSite=0x242fdb,returnSite=0x2a0f63;
constexpr Entry points[]={
 {writeSite,Store,{0x83,0xf8,0x33,0x7f}},
 {0x271f3d,Change,{0x41,0x0f,0xb6,0x5c}}, {0x271f50,Change,{0x03,0xdf,0x79,0x04}},
 {0x2ab016,Combat,{0x44,0x0f,0xb6,0x7e}},
 {0x925d45,Panel,{0x0f,0xb6,0x5e,0x1a}}, {0x925d56,Panel,{0x44,0x8b,0xc0,0x8b}},
 {0x9059fa,Panel,{0x0f,0xb6,0x77,0x1a}}, {0x905a0b,Panel,{0x8b,0xd8,0xba,0x3f}},
 {0x906bdf,Panel,{0x41,0x0f,0xb6,0x5c}}, {0x906bf2,Panel,{0x8b,0xf8,0xba,0x3f}}
};
constexpr int count=sizeof(points)/sizeof(*points);
constexpr BYTE writeContext[]={0x8b,0xda,0x48,0x8b,0xf9,0xe8,0xb0,0xb6,0xfe,0xff,0x83,0xf8,0x33,0x7f,0x0c,
 0x48,0x98,0x48,0x8b,0x8c,0xc6,0x30,0xdf,0,0,0xeb,7,0x48,0x8b,0x8e,0x30,0xdf,0,0,
 0xe8,3,0x76,2,0,0x85,0xdb,0x79,0x14};
constexpr BYTE nativeGetter[]={0x40,0x53,0x48,0x83,0xec,0x20,0x48,0x8b,0x1d,0xf3,0x0a,0x55,2,
 0xe8,0x1e,0xe2,0xff,0xff,0x83,0xf8,0x33,0x7f,0x14,0x48,0x98,0x48,0x8b,0x8c,0xc3,0x30,0xdf,0,0,
 0x48,0x83,0xc4,0x20,0x5b,0xe9,0x75,0xa1,3,0,0x48,0x8b,0x8b,0x30,0xdf,0,0,0x48,0x83,0xc4,0x20,0x5b,0xe9,0x64,0xa1,3,0};
static bool calls(unsigned site,unsigned fn){
 auto p=shu::image+site;int32_t d{};
 if(!shu::api->Readable(p,5)||*p!=0xe8)return false;
 memcpy(&d,p+1,4);return intptr_t(site)+5+d==intptr_t(fn);
}
static bool profile(){
 using courtCommand::match;
 if(!match(writeSite-5,writeContext)||!match(getter,nativeGetter)||!calls(returnSite,getter)||
    !calls(0x271f67,0x242fc0)||!match(0x24301a,bureau::moraleClamp))return false;
 for(auto& p:points)if(!match(p.site+5,p.after)||(p.path!=Store&&!calls(p.site,getter)))return false;
 return true;
}
static bool attach(){
 auto core=shu::api;
 if(!core||!core->InstallHooks||!core->Readable||!core->MakeRelay||!core->FreeRelay||!shu::image||
    !readInt(&headquarters::online)||readInt(&headquarters::limitOnline)||!profile())return false;
 stock=shu::fn<Getter>(getter);
 Getter handlers[]={effective<Store>,effective<Change>,effective<Combat>,effective<Panel>};
 S14_Hook set[count]{};P relays[count]{};bool ok=true;
 for(int i=0;i<count;i++){
    const auto& p=points[i];auto& h=set[i];
    h.target=shu::image+p.site;h.length=p.path==Store?10:5;
    // The setter normally resolves force -> force limit itself. At this point
    // it still has RCX=unit and EBX=desired morale. Resolve the same native limit
    // via the unit getter and rejoin at the unmodified clamp and byte assignment.
    if(p.path==Store)memcpy(h.expected,writeContext+5,10);
    else{
       h.expected[0]=0xe8;
       int32_t delta=int32_t(getter)-int32_t(p.site+5);memcpy(h.expected+1,&delta,4);
    }
    relays[i]=core->MakeRelay(h.target,(const void*)handlers[p.path]);
    if(!relays[i]){ok=false;break;}
    auto d=intptr_t(relays[i])-intptr_t(h.target+5);
    if(d<INT32_MIN||d>INT32_MAX){ok=false;break;}
    int32_t rel=int32_t(d);h.replacement[0]=0xe8;memcpy(h.replacement+1,&rel,4);
    if(p.path==Store){
       constexpr BYTE tail[]={0xeb,0x1b,0x90,0x90,0x90};
       static_assert(writeSite+7+0x1b==0x242ffd);
       memcpy(h.replacement+5,tail,5);
    }
 }
 if(!ok||!core->InstallHooks("SAN14CE.CourtView.MoraleCap",set,count)){
   for(auto p:relays)if(p)core->FreeRelay(p);
   return false;
 }
 for(const auto& h:set)if(memcmp(h.target,h.replacement,h.length))return false;
 InterlockedExchange(&headquarters::limitOnline,1);return true;
}
}
