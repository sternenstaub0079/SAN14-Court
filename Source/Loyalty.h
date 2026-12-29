#pragma once
// Included inside shu. Use the original relationship and rank evaluator on two actual
// native post objects, without assigning the legacy office to the officer.
using NativeDelta=int(__fastcall*)(P,P,P);
static NativeDelta nativeDelta{};
static bool linkLoyalty(){
 constexpr BYTE start[]={0x48,0x89,0x6c,0x24,0x10,0x48,0x89,0x74,0x24,0x18,0x57,0x48,0x83,0xec,0x20};
 constexpr BYTE grades[]={0x0f,0xb6,0x4d,0x37,0x0f,0xb6,0x46,0x37,0x2b,0xc1,0x0f,0xaf,5,0x61,0xc7,0x85,1};
 constexpr BYTE pass[]={0x4c,0x8b,0xc5,0x48,0x8b,0xd6,0x48,0x8b,0xcf,0xe8,0xb2,0xc1,0xff,0xff};
 constexpr BYTE write[]={0x88,0x8f,0xe8,0,0,0,0x0f,0xb7,0x87,0x5e,1,0,0};
 auto same=[](size_t a,const BYTE* p,size_t n){return image&&api&&api->Readable&&api->Readable(image+a,n)&&!memcmp(image+a,p,n);};
 if(!same(0x1eee10,start,sizeof start)||!same(0x1eeeba,grades,sizeof grades)||
    !same(0x1f2c50,pass,sizeof pass)||!same(0x1f2cd3,write,sizeof write))return false;
 nativeDelta=fn<NativeDelta>(0x1eee10);return true;
}
struct LoyaltyBatch{
 struct Edit{P person;int id,from,to;BYTE prior,after;};
 Edit edits[200]{};
 int count=0,done=0,up=0,down=0,day=0;
 const Context* ctx{};
 bool stale=false,failed=false;
 static P person(const Context& c,int id){
   if(id<1||id>=c.count||id==c.ruler)return nullptr;
   P p=c.people[id];
   if(!p||!api->Readable(p,0x160)||!valid(p)||field<WORD>(p,16)!=id)return nullptr;
   int status=p[0xe6],army=p[0xe0];
   if(status<2||status>4||!army||army>=52)return nullptr;
   P corps=field<P>(c.world,0xe0d0+8*army);
   return valid(corps)&&corps[16]==c.fid?p:nullptr;
 }
 static P post(P w,int id){
   if(id<1||id>73)return nullptr;
   P p=field<P>(w,0x784f8+8*id);
   return p&&api->Readable(p,0x38)&&valid(p)&&p[0x37]>0&&p[0x37]<=9?p:nullptr;
 }
 bool prepare(const Context& c,const Book& before,const Book& after,const Request* pair=nullptr){
   ctx=&c;day=before.date;
   if(!nativeDelta)return false;
   __try{
     for(const auto& a:before.men){
       if(pair&&a.id!=pair->person&&a.id!=pair->incumbent)continue;
       const auto* b=after.get(a.id);if(!b)return false;
       if(a.old==b->old&&a.extra==b->extra)continue;
       const int from=loyalty::effective(before,a),to=loyalty::effective(after,*b);
       if(from==to)continue;
       const int steps=from>to?from-to:to-from;
       const auto old=from>to?loyalty::stepLow:loyalty::stepHigh;
       const auto now=from>to?loyalty::stepHigh:loyalty::stepLow;
       P p=person(c,a.id),src=post(c.world,old.id),dst=post(c.world,now.id);
       if(!p||!src||!dst||p[0xe8]!=a.loyal||count>=200)return false;
       if(src[0x37]!=old.rank||dst[0x37]!=now.rank)return false;
       int delta=nativeDelta(p,dst,src);
       if(delta<-255||delta>255)return false;
       delta=headquarters::forecastDelta(before,delta*steps);
       if(delta<-255||delta>255)return false;
       BYTE val=BYTE(loyalty::adjusted(a.loyal,delta,(field<WORD>(p,0x15e)&0x2000)!=0));
       if(val==a.loyal)continue;
       edits[count++]={p,a.id,from,to,BYTE(a.loyal),val};
       if(val>a.loyal)++up;else ++down;
     }
     return true;
   }__except(EXCEPTION_EXECUTE_HANDLER){courtDiag::caught("caught-Loyalty",GetExceptionCode());return false;}
 }
 bool same()const{
   Context now{};
   return session(now)&&now.world==ctx->world&&now.clock==ctx->clock&&now.force==ctx->force&&
          now.fid==ctx->fid&&now.ruler==ctx->ruler&&dateAt(now)==day;
 }
 bool swap(const Edit& e,BYTE prev,BYTE next)const{
   __try{
     if(person(*ctx,e.id)!=e.person)return false;
     auto addr=reinterpret_cast<volatile char*>(e.person+0xe8);
     return BYTE(_InterlockedCompareExchange8(addr,char(next),char(prev)))==prev;
   }__except(EXCEPTION_EXECUTE_HANDLER){courtDiag::caught("caught-Loyalty",GetExceptionCode());return false;}
 }
 bool apply(){
   __try{
     if(!same())return false;
     for(;done<count;++done)if(!swap(edits[done],edits[done].prior,edits[done].after))return false;
     return true;
   }__except(EXCEPTION_EXECUTE_HANDLER){courtDiag::caught("caught-Loyalty",GetExceptionCode());return false;}
 }
 void rollback(){
   while(done){
     auto& e=edits[--done];
     if(!swap(e,e.after,e.prior)){failed=true;note("loyalty-revert-failed");}
   }
 }
 void complete(Book& b){
   for(int i=0;i<count;++i){
     const auto& e=edits[i];
     for(auto& m:b.men)if(m.id==e.id){m.loyal=e.after;break;}
     char line[146]{};
     std::snprintf(line,sizeof line,"court-loyalty person=%d rank=%d->%d raw=%d->%d",e.id,e.from,e.to,e.prior,e.after);
     note(line);
   }
   if(!count)return;
   b.info+=L"  ·  충성 ";
   if(count==1){
     const auto& e=edits[0];
     const int diff=e.after-e.prior;
     b.info+=S(diff>0?L"+":L"")+std::to_wstring(diff);
   }else{
     if(up)b.info+=std::to_wstring(up)+L"명 상승";
     if(up&&down)b.info+=L"  ";
     if(down)b.info+=std::to_wstring(down)+L"명 하락";
   }
 }
};
