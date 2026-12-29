#pragma once
// Layout v1 for the verified Korean CE game and EventPKCE001. Only presentation
// commands can be handled here. Do not register control, choice or SExec commands.
namespace rankScenes {
using P=shu::P;
using Exec=int(__fastcall*)(void*,P);
using Register=int(__cdecl*)(const char*,uint32_t,uint32_t,void*,void**,uint32_t);
using StatusFn=int(__cdecl*)(int);
struct Action{unsigned code,slot,original;};
// Source for the action types: Grand Library, docs/orig/event_opcodes.json.
// Compare each expected function with the actual installed image via Layout.
static constexpr Action actions[]={
 {82,0x13C0210,0x3ABA30}, // camera
 {85,0x13C04E0,0x3ADC00}, // background
 {87,0x13C0798,0x3B03F0}, // illustration
 {91,0x13C0AB0,0x3B2C60}, // BGM
 {92,0x13C0BE8,0x3B3820}, // effects
 {96,0x13C1080,0x3B77C0}, // scripted line, no selection
 {106,0x13C1320,0x3B94C0},// speaker position
 {110,0x13C16F8,0x3BD230},// fade out
 {111,0x13C17E8,0x3BDCD0},// fade in
 {241,0x13BF718,0x3A2580} // presentation delay
};
static constexpr int count=sizeof(actions)/sizeof(Action);
static Exec original[count]{};
static int registration[count]{};
static volatile LONG enabled=0;
// All decisions are made on the game's event thread. Only the opening
// instruction may start a skip. The same state must still be playing.
struct Scene{P playback{};int id=0;P world{};P clock{};int fid=0,ruler=0;};
static Scene scene;
static constexpr bool ordinary(int id){
 return (id>=201&&id<=207)||(id>=210&&id<=217); // 208 and 209 depose the Han emperor
}
static bool matches(unsigned code,P desc){
 if(!shu::image||!desc)return false;
 auto play=shu::field<P>(shu::image,0x27D6C88);
 if(!play||shu::field<P>(play,0)!=shu::image+0x1467118||
    shu::field<int>(play,0x484)!=0||shu::field<int>(play,0x488)!=0)return false;
 int id=shu::field<int>(play,0x4B0);
 if(!ordinary(id))return false;
 auto ins=shu::field<P>(desc,0);
 if(!ins||shu::field<unsigned>(ins,8)!=code)return false;
 if(code==82&&(shu::field<int>(ins,12)!=-1||shu::field<int>(ins,16)!=-1))return false;
 shu::Context context{};
 if(!shu::session(context))return false;
 if(code==82){
    scene={play,id,context.world,context.clock,context.fid,context.ruler};
    char s[126];std::snprintf(s,sizeof(s),"native-rank-scene-skipped event=%d force=%d ruler=%d",id,context.fid,context.ruler);note(s);
 }
 return scene.playback==play&&scene.id==id&&scene.world==context.world&&scene.clock==context.clock&&
        scene.fid==context.fid&&scene.ruler==context.ruler;
}
static bool skip(unsigned code,P desc){
 if(!readInt(&enabled))return false;
 if(code==82)scene={};
 __try{return matches(code,desc);}
 __except(EXCEPTION_EXECUTE_HANDLER){courtDiag::caught("caught-RankScenes",GetExceptionCode());scene={};return false;}
}
template<int I> static int __fastcall run(void* self,P desc){
 if(crownReplay::current.view&&(I==0||I==5||I==6))
    return crownReplay::route(actions[I].code,original[I],self,desc);
 if(skip(actions[I].code,desc))return 1;
 return original[I](self,desc);
}
static constexpr Exec callbacks[]={run<0>,run<1>,run<2>,run<3>,run<4>,run<5>,run<6>,run<7>,run<8>,run<9>};
static_assert(sizeof(callbacks)/sizeof(Exec)==count);
static void attach(Register add){
 // Separate owner. A conflict here does not disable the independent court.
 for(int i=0;i<count;++i){
    auto& op=actions[i];
    registration[i]=add("CourtRankScenes",op.slot,op.original,reinterpret_cast<void*>(callbacks[i]),
                        reinterpret_cast<void**>(&original[i]),8u|32u);
 }
}
static bool activate(StatusFn status){
 for(int i=0;i<count;++i){
   const int state=registration[i]>0?status(registration[i]):-1;
   if(state!=1||!original[i]){
      char s[100];std::snprintf(s,sizeof(s),"native-rank-pass-through action=%u status=%d",actions[i].code,state);note(s);
      return false;
   }
 }
 InterlockedExchange(&enabled,1);note("native-rank-filter-ready");return true;
}
}
