#pragma once
// CE KO CInfoDetailPersonDefault::refresh and CPersonData office-name column.
// Preserve the existing redraw (including R43 Traits9 UI) and its return value.
// Never touch person.office, the office dictionary, other tabs or a game save.
namespace personTitle {
using shu::P;
using Refresh=uintptr_t(__fastcall*)(P,P,uintptr_t,uintptr_t);
using PutText=void(__fastcall*)(P,int,const wchar_t*,int);
constexpr uint32_t table=0x14AE778,slot=table+49*8,native=0x909100,textFn=0x9332B0;
constexpr int layout=0x130,personField=0x178,cell=0x47;
static Refresh previous{},expected{};
static PutText setText{};
static volatile LONG enabled{},logged{},failed{};
static int ticket{};
static bool chained=false;
static bool isDetail(P view,P p){
 using namespace shu;
 __try{
   if(!view||!p||!api||!api->Readable||!api->Readable(view,personField+sizeof(P))||
      field<P>(view,0)!=image+table||field<P>(view,personField)!=p)return false;
   const int count=field<int>(view,layout+0x10);
   return count>cell&&count<=4096&&field<P>(view,layout)!=nullptr;
 }__except(EXCEPTION_EXECUTE_HANDLER){courtDiag::caught("caught-PersonTitle",GetExceptionCode());return false;}
}
static const wchar_t* caption(P person,uint32_t* order=nullptr){
 using namespace shu;
 courts::Office s{};bool dual=false;P worldRef=nullptr;
 AcquireSRWLockShared(&lock);
 const bool found=courts::lookup(person,s,dual,worldRef,true,order);
 ReleaseSRWLockShared(&lock);
 return found?s.label:nullptr;
}
static bool paint(P view,const wchar_t* label){
 __try{
   setText(view+layout,cell,label,1);
   return true;
 }__except(EXCEPTION_EXECUTE_HANDLER){
   InterlockedExchange(&enabled,0);
   return false;
 }
}
static uintptr_t __fastcall refresh(P view,P p,uintptr_t a,uintptr_t b){
 const auto result=previous?previous(view,p,a,b):0;
 if(!readInt(&enabled)||!readInt(&ready)||!setText)return result;
 if(isDetail(view,p)){
   const wchar_t* label=caption(p);
   if(label&&*label){
     if(!paint(view,label)){
       if(!InterlockedExchange(&failed,1))note("person-title-draw-error");
     }else{
       const LONG bit=wcsstr(label,L" 겸 ")?2:1;
       if(!(InterlockedOr(&logged,bit)&bit))note(bit==2?"person-title-dual-set":"person-title-set");
     }
   }
 }
 return result;
}
static bool matches(int status){
 return previous&&previous==expected&&status==(chained?2:1);
}
static void attach(rankScenes::Register bind){
 using namespace shu;
 // Check the verified CE office-name call site before using the native text API.
 static constexpr BYTE writeOffice[]={
    0x49,0x8b,0xce,0xe8,0xda,0x9c,0xa5,0xff,0x4c,0x8b,0xc0,0xba,0x47,0,0,0,
    0x44,0x8d,0x4a,0xba,0x48,0x8b,0xcb,0xe8,0xd6,0x9f,0x02,0
 };
 if(!api->Readable(image+0x9092BE,sizeof(writeOffice))||
    memcmp(image+0x9092BE,writeOffice,sizeof(writeOffice))||
    !api->Readable(image+slot,sizeof(Refresh))||!api->Readable(image+textFn,16)){
   note("person-title-profile-mismatch");return;
 }
 const auto owner=field<Refresh>(image,slot);
 const auto mod=GetModuleHandleW(L"SAN14_Traits9_UI.dll");
 const auto traits=reinterpret_cast<P>(mod);
 chained=mod&&reinterpret_cast<P>(GetProcAddress(mod,"SAN14_ApplyTraits9UI"))==traits+0x6A90&&
         owner==reinterpret_cast<Refresh>(traits+0x2AD0);
 if(!chained&&owner!=fn<Refresh>(native)){courtDiag::owner("person-title-unknown-owner",(const void*)owner);note("person-title-unknown-owner");return;}
 expected=owner;
 setText=fn<PutText>(textFn);
 ticket=bind("HanCourtPersonTitle",slot,native,(void*)&refresh,(void**)&previous,
             chained?r43::chainOK:r43::refuseForeign);
}
static void activate(rankScenes::StatusFn status){
 if(ticket>0&&matches(status(ticket))){
   InterlockedExchange(&enabled,1);
   note(chained?"person-title-r43-ready":"person-title-native-ready");
 }else note("person-title-original-retained");
}
}
