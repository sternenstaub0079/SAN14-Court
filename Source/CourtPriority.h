#pragma once
// The two CE candidate comparators still own status priority and tie breaks.
// Only replace the office term in their comparisons. No changes to command caps.
extern "C" int CourtCandidateLeft(shu::P);
extern "C" int CourtCandidateRight(shu::P);
namespace courtPriority {
using shu::P;
using Post=courtCommand::GetPost;
using Value=courtCommand::PostValue;
using Compare=int(__fastcall*)(P,P,P);
using Flag=int(__fastcall*)(P,int);
using Eval=int(__fastcall*)(P);
static Value capacity{};
static Post nativeOffice{};
static Compare ordinary{},special{},nativeUnit{};
static Post districtFor{};
using Stat=int(__fastcall*)(P,int,int);
static Stat ability{};
static Eval merit{},priority{};
static Flag filter{},score{};
static volatile LONG seen{};
static int grade(P person){
 if(!person||!readInt(&ready))return -1;
 shu::courts::Office o{};bool dual=false;P world{};
 AcquireSRWLockShared(&shu::lock);
 const bool found=shu::courts::lookup(person,o,dual,world,true);
 ReleaseSRWLockShared(&shu::lock);
 if(!found)return -1;
 if(!readInt(&seen)&&!InterlockedExchange(&seen,1))note("office-priority-applied");
 return o.grade?int(o.grade):11;
}
// The native comparison is descending. Use one strictly ordered score per
// grade in its existing numeric range, independent of civilian/military caps.
static int key(P original,P person){
 const int g=grade(person);
 if(g<0)return capacity(original);
 return g>10?0:21000-g*1000;
}
// This one comparator reads only the grade byte immediately after both
// getters. No game object is retained, copied, passed to an engine method or written.
template<int Side>static P __fastcall row(P p){
 const int g=grade(p);
 if(g<0)return nativeOffice(p);
 alignas(16) static thread_local BYTE term[0x58]{};
 term[0x37]=BYTE(g);return term;
}
// Keep ruler and district commander priority, then office, leadership and ID.
// Do not substitute a row in a path that also calls virtual methods on it.
static int __fastcall units(P ctx,P left,P right){
 const int a=shu::field<WORD>(left,0x12),b=shu::field<WORD>(right,0x12);
 shu::courts::View l{},r{};
 bool found=false;int x=0,y=0;P p=nullptr,q=nullptr;
 if(readInt(&ready)){
   AcquireSRWLockShared(&shu::lock);
   __try{
     if(shu::courts::member(l,a)&&shu::courts::member(r,b)){
       p=l.c.people[a];q=r.c.people[b];
       x=l.ai?l.entry(a)->grade:shu::sortGradeById[a];
       y=r.ai?r.entry(b)->grade:shu::sortGradeById[b];
       found=true;
     }
   }__except(EXCEPTION_EXECUTE_HANDLER){courtDiag::caught("caught-CourtPriority",GetExceptionCode());found=false;}
   ReleaseSRWLockShared(&shu::lock);
 }
 if(!found)return nativeUnit(ctx,left,right);
 P u=districtFor(left),v=districtFor(right);
 const bool first=shu::valid(u)&&shu::field<WORD>(u,0x12)==a;
 const bool second=shu::valid(v)&&shu::field<WORD>(v,0x12)==b;
 if(first!=second)return first;
 if(x!=y)return (x?x:11)<(y?y:11);
 const int m=ability(p,0,0xfff),n=ability(q,0,0xfff);
 return m!=n?m>n:a<b;
}
static int __fastcall ranked(P ctx,P a,P b){
 const int x=grade(a),y=grade(b);
 if(x<0||y<0)return ordinary(ctx,a,b);
 if(x!=y)return x<y;
 const int l=merit(a),r=merit(b);
 return l!=r?l>r:shu::field<WORD>(a,16)<shu::field<WORD>(b,16);
}
static int __fastcall filtered(P ctx,P a,P b){
 const int x=grade(a),y=grade(b);
 if(x<0||y<0)return special(ctx,a,b);
 if(bool(filter(a,1))!=bool(filter(b,1))||bool(priority(a))!=bool(priority(b))||
    bool(filter(a,2))!=bool(filter(b,2)))return special(ctx,a,b);
 if(x!=y)return x<y;
 const int l=score(a,0),r=score(b,0);
 return l!=r?l>r:shu::field<WORD>(a,16)<shu::field<WORD>(b,16);
}
static bool attach(){
 using namespace wuEffects;
 constexpr Marker profile[]={
   {0x7d8f31,3,{0x48,0x8b,0xea}},{0x7d8f40,3,{0x48,0x8b,0xf1}},
   {0x48e5b1,3,{0x49,0x8b,0xe8}},{0x48e5c4,3,{0x48,0x8b,0xf2}},
   {0x7d8fa1,7,{15,182,134,231,0,0,0}},{0x7d8fd1,7,{15,182,133,231,0,0,0}},
   {0x48e61d,7,{15,182,134,231,0,0,0}},{0x48e64d,7,{15,182,133,231,0,0,0}},
   {0x7d8ff5,5,{0x49,0x8b,0xce,0x8b,0xd8}},{0x48e671,5,{0x49,0x8b,0xce,0x8b,0xd8}},
   {0x93590,8,{0x40,0x56,0x48,0x83,0xec,0x20,0x48,0x8b}},
   {0x257d62,8,{0x0f,0xb6,0x4b,0x37,0x0f,0xb6,0x50,0x37}},
   {0x254fa0,8,{0x40,0x55,0x56,0x41,0x54,0x41,0x55,0x48}},
   {0x22d3c0,8,{0x40,0x53,0x48,0x83,0xec,0x20,0x0f,0xb7}},
   {0x231770,8,{0x89,0x54,0x24,0x10,0x55,0x56,0x57,0x41}},
   {0x258020,8,{0x48,0x89,0x5c,0x24,0x10,0x57,0x48,0x83}},
   {0x428b40,8,{0x48,0x89,0x74,0x24,0x18,0x57,0x48,0x83}},
   {0x22b870,5,{0xe9,0x1b,0xc8,7,0}},
   {0x233420,8,{0x48,0x89,0x5c,0x24,8,0x48,0x89,0x6c}}};
 if(!markersOK(profile))return false;
 capacity=shu::fn<Value>(0x93590);nativeOffice=shu::fn<Post>(0x93520);
 constexpr Entry caps[]={{0x7d8ff0,1},{0x7d8ffa,0},{0x48e66c,1},{0x48e676,0}};
 const Value cap[]={CourtCandidateLeft,CourtCandidateRight};
 constexpr Entry ranks[]={{0x257d52,0},{0x257d5d,1}};
 constexpr Entry unitList[]={{0x24d293,0},{0x24d2fb,0}};
 nativeUnit=shu::fn<Compare>(0x254fa0);
 districtFor=shu::fn<Post>(0x22d3c0);ability=shu::fn<Stat>(0x231770);Compare group=units;
 const Post pair[]={row<0>,row<1>};
 constexpr Entry candidates[]={{0x2516e3,0},{0x25174b,0}},filteredList[]={{0x428383,0},{0x4283eb,0}};
 ordinary=shu::fn<Compare>(0x258020);special=shu::fn<Compare>(0x428b40);
 merit=shu::fn<Eval>(0x22b870);priority=shu::fn<Eval>(0x235010);
 filter=shu::fn<Flag>(0x234ff0);score=shu::fn<Flag>(0x233420);
 Compare byRank=ranked,withFlags=filtered;
 const bool a=install(caps,0x93590,cap,"SAN14CE.CourtView.Candidate");
 const bool b=install(ranks,0x93520,pair,"SAN14CE.CourtView.Grade");
 const bool c=install(candidates,0x258020,&byRank,"SAN14CE.CourtView.Order");
 const bool d=install(filteredList,0x428b40,&withFlags,"SAN14CE.CourtView.FilteredOrder");
 const bool e=install(unitList,0x254fa0,&group,"SAN14CE.CourtView.UnitOrder");
 if(!(a&&b&&c&&d&&e)){
    char msg[96];std::snprintf(msg,sizeof(msg),"priority-groups candidates=%d grade=%d order=%d filtered=%d unit=%d",a,b,c,d,e);note(msg);
 }
 return a&&b&&c&&d&&e;
}
}
extern "C" int CourtPriorityValue(shu::P row,shu::P person){return courtPriority::key(row,person);}
