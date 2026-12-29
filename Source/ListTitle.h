#pragma once
// Korean CE CPersonData table, index 0x15. The text getter is separate from
// the numeric getter. Neither changes the native office ID on the officer.
namespace listTitle {
using shu::P;
using Getter=const wchar_t*(__fastcall*)(P);
constexpr uint32_t columns=0x1A2E830,stride=0x60,office=columns+21*stride;
constexpr uint32_t getterSlot=office+0x18,native=0x362FA0;
using SortGetter=uint32_t*(__fastcall*)(uint32_t*,P);
constexpr uint32_t sortSlot=office+0x28,sortNative=0x34FB90;
static_assert(getterSlot==0x1A2F028&&sortSlot==0x1A2F038);
static SortGetter previousSort{};
static int sortTicket{};
static volatile LONG sortEnabled{},sortLogged{};
static Getter previous{};
static int ticket{};
static volatile LONG enabled{},logged{};
static const wchar_t* __fastcall display(P person){
 if(person&&readInt(&enabled)&&readInt(&ready)){
   const wchar_t* title=personTitle::caption(person);
   if(title&&*title){
      const LONG bit=wcsstr(title,L" 겸 ")?2:1;
      if(!(InterlockedOr(&logged,bit)&bit))note(bit==2?"list-title-dual-set":"list-title-set");
      return title;
   }
 }
 // The original text getter requires a non-null officer object.
 return previous&&person?previous(person):L"";
}
static uint32_t* __fastcall sortValue(uint32_t* out,P person){
 if(!out)return nullptr;
 if(person&&readInt(&sortEnabled)&&readInt(&enabled)&&readInt(&ready)){
   using namespace shu;
   courts::Office o{};bool dual=false;P worldRef=nullptr;
   AcquireSRWLockShared(&lock);
   bool found=courts::lookup(person,o,dual,worldRef,true);
   int value=found?listOrder::ordinal[field<WORD>(person,0x10)]:0;
   if(!value&&listOrder::hasRows)value=listOrder::nameStride; // Native ranks overlap mod ordinals.
   ReleaseSRWLockShared(&lock);
   if(value){
     out[0]=0;out[2]=value;
     if(!readInt(&sortLogged)&&!InterlockedExchange(&sortLogged,1))note("list-sort-ordinal");
     return out;
   }
 }
 if(person&&previousSort)return previousSort(out,person);
 out[0]=2;out[2]=0x7fffffff;return out;
}
#ifdef COURT_FIXTURE
static uint32_t* __fastcall fullValue(uint32_t* out,P person){
 if(!out)return nullptr;
 if(person&&readInt(&sortEnabled)&&readInt(&enabled)&&readInt(&ready)){
    uint32_t order=0;
    if(personTitle::caption(person,&order)){
       // CE numeric cell: tag at +0, payload at +8. Leave padding untouched.
       out[0]=0;out[2]=order;
       if(!readInt(&sortLogged)&&!InterlockedExchange(&sortLogged,1))note("list-sort-set");
       return out;
    }
 }
 if(person&&previousSort)return previousSort(out,person);
 out[0]=2;out[2]=0x7fffffff;return out;
}
#endif
static bool profile(bool numeric=false){
 using namespace shu;
 __try{
    if(!image||!api||!api->Readable||!api->Readable(image+office,stride))return false;
    return field<unsigned>(image,office)==21&&field<unsigned>(image,office+0x10)==132&&
           field<unsigned>(image,office+0x14)==8&&field<unsigned>(image,office+0x48)==0x21c&&
           (numeric?field<SortGetter>(image,sortSlot)==fn<SortGetter>(sortNative):
                    field<Getter>(image,getterSlot)==fn<Getter>(native));
 }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
static void explain(uint32_t slot,const char* reason){
 using namespace shu;
 __try{
    if(image&&api&&api->Readable&&api->Readable(image+slot,sizeof(void*)))
        courtDiag::owner(reason,field<void*>(image,slot));
 }__except(EXCEPTION_EXECUTE_HANDLER){}
}
static void attach(rankScenes::Register bind){
 if(!profile()){explain(getterSlot,"list-title-profile-mismatch");note("list-title-profile-mismatch");return;}
 const bool numeric=profile(true);
 if(!numeric)explain(sortSlot,"list-sort-unavailable");
 ticket=bind("HanCourtListTitle",getterSlot,native,(void*)&display,(void**)&previous,r43::refuseForeign);
 if(ticket>0&&numeric)
    sortTicket=bind("HanCourtListSort",sortSlot,sortNative,(void*)&sortValue,(void**)&previousSort,r43::refuseForeign);
 else note("list-sort-unavailable");
}
static void activate(rankScenes::StatusFn status){
 const bool ok=ticket>0&&status(ticket)==1&&previous==shu::fn<Getter>(native);
 InterlockedExchange(&enabled,ok?1:0);
 note(ok?"list-title-ready":"list-title-original-retained");
 const bool active=ok&&sortTicket>0&&status(sortTicket)==1&&previousSort==shu::fn<SortGetter>(sortNative);
 InterlockedExchange(&sortEnabled,active?1:0);
 note(active?"list-sort-ready":"list-sort-original-retained");
}
}
