#pragma once
// CE information command 0x14. Keep its temporary game list owned by the
// original menu. Send only owned, read-only books to the rendering thread.
namespace directory {
using shu::P;
using Open=void(__fastcall*)(P,P,int,int,int,int);
static Open original{};
static volatile LONG visible{};
using Books=std::vector<Book>;
static Books copy;
struct SnapshotLock {
 SnapshotLock(){AcquireSRWLockShared(&shu::lock);}
 ~SnapshotLock(){ReleaseSRWLockShared(&shu::lock);}
};
static const Book* aiBook(const shu::Context& c,int fid){
 __try{
   shu::courts::View v{};
   if(!shu::courts::select(v,c,fid)||!v.ai||!v.b||v.b->king.empty())return nullptr;
   return v.b;
 }__except(EXCEPTION_EXECUTE_HANDLER){return nullptr;}
}
static Books catalog(const shu::Context& c,Book player){
 Books books;
 if(!player.ok||player.ruler!=c.ruler||player.force!=c.fid)return books;
 player.readOnly=true;
 books.push_back(std::move(player));
 {
    SnapshotLock hold;
    const auto* frame=shu::courts::live;
    if(!frame||frame->map.date!=books.front().date)return books;
    books.reserve(1+frame->total);
    for(int fid=1;fid<46;fid++){
       if(fid==c.fid||!frame->houses[fid].book.ok)continue;
       if(const auto* book=aiBook(c,fid)){
          books.push_back(*book);books.back().readOnly=true;
       }
    }
 }
 // Show the player first. Within a rank put larger forces first.
 std::sort(books.begin()+1,books.end(),[](const Book& a,const Book& b){
    if(a.tier!=b.tier)return a.tier>b.tier;
    if(a.cities!=b.cities)return a.cities>b.cities;
    return a.force<b.force;
 });
 return books;
}
static LONG stamp{};
static bool receive(LONG gen,Model& model){
 Books incoming;
 AcquireSRWLockExclusive(&shu::lock);
 const bool ok=gen==stamp&&!copy.empty();
 if(ok){incoming.swap(copy);stamp=0;}
 ReleaseSRWLockExclusive(&shu::lock);
 return ok&&model.openDirectory(std::move(incoming));
}
static bool show(){
 if(!readInt(&ready)||readInt(&active)||!wake||GetTickCount64()-readTime(&uiPulse)>4000)return false;
 shu::Context c{};
 // Do not create, load, publish or commit a player court from an information screen.
 Book b=shu::fetch(c);
 if(!b.ok||!shu::cityRanks::playing(c))return false;
 b.readOnly=true;
 b.info=shu::sameSession(c,b.date)&&shu::detailLinked?L"":L"임면 → 관직에서 관제 기록을 불러오세요";
 auto books=catalog(c,std::move(b));
 if(books.empty())return false;
 InterlockedExchange(&enteringCourt,1);
 courtTiming::beginStrategy(perfTick());
 InterlockedExchange64(&openStart,perfTick());
 AcquireSRWLockExclusive(&shu::lock);
 copy.swap(books);stamp=InterlockedIncrement(&generation);
 ReleaseSRWLockExclusive(&shu::lock);
 InterlockedExchange64(&requestTime,GetTickCount64());
 InterlockedExchange64(&rosterReady,perfTick());
 InterlockedExchange(&visible,1);InterlockedExchange(&active,1);
 InterlockedExchange(&enteringCourt,0);
 SetEvent(wake);note("directory-open-readonly");return true;
}
static void __fastcall open(P menu,P raw,int a,int b,int c,int d){
 if(menu&&raw&&a==0&&b==-1&&c==0&&d==0){
    try{if(show())return;}catch(...){InterlockedExchange(&enteringCourt,0);note("directory-unavailable");}
 }
 if(original)original(menu,raw,a,b,c,d);
}
static bool attach(){
 constexpr wuEffects::Marker match[]={
   {0x8eb04f,8,{0x48,0x8d,0x55,0x8f,0x48,0x8b,0x4d,0x67}},
   {0x8eb05c,5,{0x90,0x48,0x89,0x75,0x8f}},
   {0x8b8680,12,{0x40,0x55,0x53,0x56,0x57,0x41,0x54,0x41,0x57,0x48,0x8d,0xac}}};
 if(!wuEffects::markersOK(match))return false;
 constexpr wuEffects::Entry entry[]={{0x8eb057,0}};
 original=shu::fn<Open>(0x8b8680);
 const Open callback=&open;
 return wuEffects::install(entry,0x8b8680,&callback,"SAN14CE.CourtView.Directory");
}
}
