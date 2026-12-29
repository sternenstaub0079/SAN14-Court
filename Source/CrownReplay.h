#pragma once
// Korean CE EventPKCE001. The collection viewer has its own interpreter
// context (+0x810), independent of the campaign event state (+0x4b8).
// Never launch a campaign event, edit the shared script, or substitute roles
// in an event started outside this mod.
namespace crownReplay {
using shu::P;
using Row=int[11];
using Exec=int(__fastcall*)(void*,P);
using Register=int(__cdecl*)(const char*,uint32_t,uint32_t,void*,void**,uint32_t);
using Status=int(__cdecl*)(int);
struct Replay {
 P view{},world{},force{},clock{};
 accession::Scene story{};
 int spoken=0,params=0,excluded=0;
};
static Replay current{};
static bool installed=false;
constexpr int table=0x13bd810;
constexpr int rows[]={84,115,70,51};
constexpr unsigned stamp[]={0xe0a5a5e5u,0x66be1293u,0xa818286eu,0xf52ce3aau};
constexpr int viewer=0x14191e0;
static bool layout(P p){
 return p&&
 !memcmp(p+0x589d20,"\x48\x8b\xc4\x4c\x89\x48\x20\x55\x56\x57\x41\x56\x41\x57",14)&&
 !memcmp(p+0x598720,"\x48\x89\x4c\x24\x08\x57\x48\x83\xec",9)&&
 !memcmp(p+0x598772,"\xc7\x87\xe8\x09\x00\x00\x01\x00\x00\x00",10)&&
 !memcmp(p+0x60abb0,"\x48\x8b\xc4\x57\x41\x56\x41\x57\x48\x81\xec\xc0",12)&&
 !memcmp(p+0x60ad00,"\x48\x8d\x93\x10\x08\x00\x00",7)&&
 !memcmp(p+0x3d8260,"\x48\x8b\xc4\x55\x41\x56\x41\x57\x48\x8d",10)&&
 !memcmp(p+0x3d80a6,"\x83\xb8\xd8\x01\x00\x00\x00\x74\x0c\x48\x63\x43\x08\x48\x03\xc0\x41\x8b\x4c\xc0\x04",21)&&
 !memcmp(p+0x3da480,"\x4c\x8b\xd2\x45\x33\xc9\x48\x8b\x11",9)&&
 !memcmp(p+0x11040,"\x40\x53\x48\x83\xec\x30\x48\xc7\x44",9)&&
 !memcmp(p+0x572670,"\x40\x53\x48\x83\xec\x20\x48\x8b\xd9\xe8\xc2\xe9",12)&&
 !memcmp(p+0x335110,"\x48\x83\xec\x28\xe8\x27\xbf\xcd\xff",9);
}
static bool script(int realm,const int* first,int count,P flags){
 if(realm<0||realm>3||!first||count!=rows[realm]||!flags)return false;
 unsigned h=2166136261u;
 for(int j=0;j<count;j++){
    auto r=first+j*11;
    if(r[0]!=accession::reference[realm]||r[2]<0||r[2]>=454)return false;
    const int code=r[2];
    bool effect=code==114||code==120||code==122||code==185||code==194||code==232||code==430;
    if(shu::field<unsigned>(flags,code*16+4)!=(effect?0u:1u))return false;
    auto bytes=reinterpret_cast<const BYTE*>(r);
    for(int k=0;k<44;++k)h=(h^bytes[k])*16777619u;
 }
 return h==stamp[realm];
}
// Only the roles used by the script are translated. No player force switch,
// persistent officer changes, altered message IDs or replacement game files.
static bool cast(const accession::Scene& e,Row& r){
 if(!e.valid()||r[0]!=e.id())return false;
 const int code=r[2];bool changed=false;
 if(e.realm==0&&e.envoyId>0&&e.envoyId!=440){
    int last=code==96?3:code==101?7:code==223?10:2;
    for(int i=3;i<=last;i++)if(r[i]==440){r[i]=e.envoyId;changed=true;}
 }
 if(e.realm==3&&e.ai){
    if(code==82&&r[3]==-1){r[3]=e.home;changed=true;}
    if(code==56&&r[5]==-1){r[5]=e.ruler;changed=true;}
    if(code==98&&r[3]==-1){r[3]=e.ruler;changed=true;}
    int last=code==96?3:code==101?7:code==106?4:2;
    for(int i=3;i<=last;++i)if(r[i]==-4){r[i]=e.ruler;changed=true;}
 }
 return changed;
}
static bool owned(P d,int code){
 using namespace shu;
 const auto& a=current;auto v=a.view;
 if(!v||!d||!image||field<P>(image,0x27d6c88)!=v||field<P>(v,0)!=image+viewer||
    field<P>(image,0x2780f60)!=a.world||field<P>(d,8)!=v+0x810||
    field<int>(v,0x9e8)!=1||field<int>(v,0x808)!=a.story.id()||
    field<P>(v,0x850)!=v||field<P>(a.world,0xdf30+8*a.story.force)!=a.force||
    field<WORD>(a.force,16)!=a.story.ruler)return false;
 const auto row=field<int*>(d,0);
 return row&&row[0]==a.story.id()&&row[2]==code;
}
static int invoke(Exec original,void* obj,P d,Row& temp){
 // The engine owns the descriptor's iteration fields. Only replace the row
 // pointer for the duration of one synchronous handler call.
 auto address=reinterpret_cast<int**>(d);auto saved=*address;
 int result=0;
 __try{*address=temp;result=original(obj,d);}
 __finally{*address=saved;}
 return result;
}
static int route(int code,Exec original,void* obj,P d){
 using namespace shu;
 if(!current.view||!original)return original?original(obj,d):0;
 Row temp{};bool replace=false;
 __try{
   if(owned(d,code)){
      auto& e=current.story;auto args=field<P>(d,8);
      memcpy(temp,field<P>(d,0),sizeof(temp));
      // Historical scripts look up a single descendant of the founding
      // ruler. Bind only the temporary playback target, even with two heirs.
      if(code==34&&e.realm!=3&&temp[4]==1){
         *reinterpret_cast<P*>(args+0x130)=current.force;return 1;
      }
      if(code==82&&e.realm==3&&e.ai)*reinterpret_cast<P*>(args)=current.force;
      replace=cast(e,temp);
      if(code==96&&temp[3]==e.envoyId)++current.spoken;
      if(code==101&&replace)++current.params;
      if(code==223&&replace)++current.excluded;
   }
 }__except(EXCEPTION_EXECUTE_HANDLER){courtDiag::caught("replay-role",GetExceptionCode());replace=false;}
 if(replace)return invoke(original,obj,d,temp);
 return original(obj,d);
}
struct Hook{int code,slot,target;};
constexpr Hook hooks[]={
 {34,0x13c0408,0x3aceb0},{101,0x13bd6d0,0x3a0310},{223,0x13c1c08,0x3c2650},
 {56,0x13bf850,0x3a3470},{98,0x13c1b60,0x3c16c0}
};
static Exec prior[5]{};static int reg[5]{};
template<int i>static int __fastcall role(void* o,P d){return route(hooks[i].code,prior[i],o,d);}
static constexpr Exec wrappers[]={role<0>,role<1>,role<2>,role<3>,role<4>};
static void attach(Register add){
 if(!layout(shu::image))return;
 for(int i=0;i<5;i++)reg[i]=add("CourtAccession",hooks[i].slot,hooks[i].target,
   reinterpret_cast<void*>(wrappers[i]),reinterpret_cast<void**>(&prior[i]),8u|32u);
}
static bool activate(Status status,bool presentation){
 installed=presentation;
 for(int i=0;i<5;i++)if(reg[i]<=0||!prior[i]||status(reg[i])!=1)installed=false;
 note(installed?"accession-replay-ready":"accession-replay-custom");return installed;
}
static bool fits(const accession::Scene& e){
 if(!e.valid()||e.home<1||e.home>46||e.force>=46||e.ruler>6000||e.envoyId<1||e.envoyId>6000||e.envoyId==e.ruler)return false;
 return e.realm==3||(e.realm==0&&(e.country==7||e.country==3))||
        (e.realm==1&&e.country==1)||(e.realm==2&&e.country==2);
}
static bool running(){
 if(!current.view)return false;
 if(shu::field<P>(shu::image,0x27d6c88)==current.view)return true;
 char line[148]{};
 std::snprintf(line,sizeof line,"accession-return event=%d ruler=%d speaker=%d spoken=%d parameters=%d excluded=%d",
    current.story.id(),current.story.ruler,current.story.envoyId,current.spoken,current.params,current.excluded);
 note(line);current={};return false;
}

}
