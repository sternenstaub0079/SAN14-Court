#pragma once
// Only the game thread observes the native kingdom table. The UI holds IDs and
// availability bits, never native pointers. The native rank is independent.
namespace kingdomBridge {
constexpr int nameSlot=0x48,table=0x78168;
static bool matches(P world,int id){
 if(!world||!kingdoms::known(id))return false;
 auto p=field<P>(world,table+8*id);
 if(!p||!valid(p))return false;
 wchar_t label[5]{};memcpy(label,p+0x10,8);
 return !wcscmp(label,kingdoms::list[id].name);
}
static unsigned long long occupied(const Context& c){
 unsigned long long bits=0;
 for(int i=1;i<52;++i){
    if(i==c.fid)continue;
    auto f=field<P>(c.world,0xdf30+8*i);
    if(!f||f==c.force||!valid(f))continue;
    bits|=kingdoms::bit(f[nameSlot]);
 }
 return bits;
}
static void read(const Context& c,Book& b){
 b.country={};
 __try{
   b.country.id=c.force[nameSlot];
   if(b.country.id)return;
   auto used=occupied(c);
   unsigned long long validNames=0;
   for(int id=1;id<=kingdoms::count;id++)if(matches(c.world,id))validNames|=kingdoms::bit(id);
   b.country.busy=used;b.country.available=validNames;
 }__except(EXCEPTION_EXECUTE_HANDLER){b.country.available=0;}
}
static bool same(const Context& c,const Request& x){
 Context current{};
 return session(current)&&current.world==c.world&&current.clock==c.clock&&current.force==c.force&&
    c.fid==x.force&&c.ruler==x.ruler&&current.ruler==x.ruler&&current.fid==x.force&&dateAt(current)==x.quoteDay;
}
struct Change{
 const Context* ctx;
 const Book* shown;
 const Request* request;
 bool changed=false,stale=false,failed=false;
 bool apply(){
    __try{
       if(changed||!ctx||!shown||!request||!legalName(*shown,*request)||!same(*ctx,*request))return false;
       if(request->nameAfter){
          if(ctx->force[nameSlot]!=0)return false;
          const auto used=occupied(*ctx);
          const int pref=dynasty(*shown);
          if(pref&&!(used&kingdoms::bit(pref)))return false;
          for(int i=1;i<=kingdoms::count;i++)
             if(!shown->reservedName(i)&&!(used&kingdoms::bit(i))&&matches(ctx->world,i))return true;
          return false;
       }
       const int chosen=request->country;
       if(shown->reservedName(chosen)||!matches(ctx->world,chosen)||(occupied(*ctx)&kingdoms::bit(chosen)))return false;
       auto slot=reinterpret_cast<volatile char*>(ctx->force+nameSlot);
       if(_InterlockedCompareExchange8(slot,char(chosen),0)!=0)return false;
       changed=true;
       return *slot==chosen;
    }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
 }
 bool revert(){
    if(!changed)return true;
    __try{
       if(same(*ctx,*request)&&_InterlockedCompareExchange8(reinterpret_cast<volatile char*>(ctx->force+nameSlot),
            0,char(request->country))==request->country){
          changed=false;return true;
       }
    }__except(EXCEPTION_EXECUTE_HANDLER){}
    failed=true;note("kingdom-revert-failed");return false;
 }
};
}
