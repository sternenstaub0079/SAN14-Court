#pragma once
#include "CourtFog.h"
#include "CourtVideo.h"
#include "CourtEditor.h"
namespace r43 {
constexpr uint32_t menuRva=0x13D9458,gameTick=0x44ED30;
constexpr uint32_t chainOK=2,refuseForeign=8;
enum class Mode { Wait, Alone, AfterTalent, AfterFog, AfterEditor, Conflict };
static Mode plan(bool configured,MenuUpdate current,MenuUpdate native,MenuUpdate talent){
 if(talent&&current==talent)return Mode::AfterTalent;
 if(current!=native)return Mode::Conflict;
 return configured?Mode::Wait:Mode::Alone;
}
static bool configured(){
 S parent=fileName;
 size_t i=parent.find_last_of(L'\\');
 if(i==S::npos)return false;
 const S ini=parent.substr(0,i)+L"\\modules\\DomesticTalent.ini";
 return GetFileAttributesW(ini.c_str())!=INVALID_FILE_ATTRIBUTES&&
        GetPrivateProfileIntW(L"Mod",L"Enabled",1,ini.c_str())!=0;
}
struct Choice {
 Mode mode=Mode::Wait; MenuUpdate expected=nullptr;uint32_t flags=0; S videoRoot{};
 courtEditor::Slot editorNext=nullptr;MenuUpdate inner=nullptr;
 bool intact()const{return mode!=Mode::AfterEditor||courtEditor::unchanged(editorNext,expected,inner);}
};
static bool accepted(Mode mode){
 return mode==Mode::Alone||mode==Mode::AfterTalent||mode==Mode::AfterFog;
}
// Only the worker waits. Do not register ahead of a late first input.
// Logs can veto a hand-off, but cannot authorize an unknown foreign address.
static Mode decide(Mode base,bool fogExpected,bool owned,courtFog::Result result,bool finished,bool deferred,ULONGLONG stable){
 using Result=courtFog::Result;
 if(!fogExpected)return base;
 if(owned){
   if(result==Result::Skipped)return Mode::Conflict;
   if(stable>=500&&finished&&result==Result::Applied)return Mode::AfterFog;
   return stable>=15000?Mode::AfterFog:Mode::Wait; // logging unavailable, verified callback only
 }
 if(finished&&stable>=500&&(result==Result::Skipped||(result==Result::Applied&&!deferred)))return base;
 return Mode::Wait;
}
static bool sameOwner(MenuUpdate expected){
 auto slot=reinterpret_cast<MenuUpdate volatile*>(shu::image+menuRva);
 return expected&&shu::api->Readable((const void*)slot,sizeof(MenuUpdate))&&*slot==expected;
}
static bool select(Choice& out){
 const bool enabled=configured();
 auto slot=reinterpret_cast<MenuUpdate volatile*>(shu::image+menuRva);
 const MenuUpdate native=reinterpret_cast<MenuUpdate>(shu::image+gameTick);
 if(!shu::api->Readable((const void*)slot,sizeof(MenuUpdate)))return false;
 S root=fileName;root.resize(root.find_last_of(L'\\'));root.resize(root.find_last_of(L'\\')+1);
 courtFog::Watch fog(root);
 const bool waiting=courtFog::startupExpected(fog.type,root,fog.lib);
 if(waiting)note("r43-wait-for-fog21");
 else if(fog.type==courtFog::Package::Fog21)note("r43-fog-files-inactive");
 else if(fog.type==courtFog::Package::MapOnly)note("r43-minimap-only");
 else if(fog.type==courtFog::Package::Other)note("r43-fog-version-unverified");
 ULONGLONG start=GetTickCount64(),changed=start;
 MenuUpdate last=nullptr,previous=nullptr;bool reported=false;
 courtEditor::Slot editor=nullptr;
 for(;;){
    auto mod=GetModuleHandleW(L"SAN14_DomesticTalent.dll");
    auto talent=mod?reinterpret_cast<MenuUpdate>(GetProcAddress(mod,"DomesticTalentTick")):nullptr;
    if(waiting)fog.sample();
    MenuUpdate current=*slot;
    const auto now=GetTickCount64();
    if(current!=last){last=current;changed=now;editor=courtEditor::inspect(root,current);}
    MenuUpdate inner=editor?*editor:current;
    if(inner!=previous){previous=inner;changed=now;}
    const auto base=plan(enabled,inner,native,talent);
    const bool owned=waiting&&base==Mode::Conflict&&courtFog::owns(fog.type,fog.lib,inner);
    Mode mode=decide(base,waiting,owned,fog.result,fog.done,fog.deferred,now-changed);
    if(waiting&&fog.done&&!reported&&fog.result!=courtFog::Result::Pending){
       note(fog.result==courtFog::Result::Applied?"r43-fog-core-applied":"r43-fog-core-skipped");reported=true;
    }
    if(accepted(mode)){
       if(mode==Mode::AfterFog){
         if(courtFog::identify(fog.lib)!=courtFog::Package::Fog21||!courtFog::owns(fog.type,fog.lib,inner)){
           note("r43-menu-route-not-confirmed");return false;
         }
         if(!reported)note("r43-fog-owner-only");
       }
       out={editor?Mode::AfterEditor:mode,current,!editor&&mode==Mode::Alone?refuseForeign:chainOK};
       if(editor){out.editorNext=editor;out.inner=inner;}
       if(waiting&&(mode==Mode::AfterFog||fog.result==courtFog::Result::Applied))out.videoRoot=root;
       return true;
    }
    if(mode==Mode::Conflict&&(!enabled||waiting)){
       courtDiag::owner("menu-owner-unrecognized",(const void*)inner);note("menu-owner-unrecognized");return false;
    }
    if(!waiting&&now==start)note("r43-wait-for-domestic-talent");
    if(now-start>=(waiting?180000u:15000u))break;
    Sleep(waiting?200:50);
 }
 const char* reason=waiting?"r43-fog-timeout":"r43-talent-timeout-original-menu-retained";
 courtDiag::owner(reason,(const void*)*slot);
 note(reason);return false;
}
static bool confirmed(const Choice& c,int status,MenuUpdate next){
 return next&&next==c.expected&&c.intact()&&(((c.mode==Mode::AfterTalent||c.mode==Mode::AfterFog||c.mode==Mode::AfterEditor)&&status==2)||(c.mode==Mode::Alone&&status==1));
}
// Prepare the optional player only after the exact menu predecessor was published.
template<class Fn>static bool finish(const Choice& c,int status,MenuUpdate next,Fn activate){
 if(!confirmed(c,status,next))return false;
 if(!c.videoRoot.empty()){
    try{activate(c.videoRoot);}catch(...){note("r43-video-unconfirmed");}
 }
 return true;
}
}
