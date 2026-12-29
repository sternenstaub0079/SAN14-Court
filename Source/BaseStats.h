#pragma once
// Read only. Never change the Condition module, the game record or its XP fields.
namespace originalStats {
inline bool recover(Man& m,const BYTE* person,const BYTE* a){
 if(!a||a[0]!=1||a[1]!=1||!person||field<WORD>((P)person,16)!=m.id)return false;
 for(int start:{0,14})for(int i=start;i<start+14;i+=2){
    WORD x=0,y=0;memcpy(&x,person+18+i,2);memcpy(&y,a+24+i,2);
    if(x!=y)return false;if(!x)break;
 }
 int updated[5];bool changed=false;
 for(int j=0;j<5;j++){
   int delta=(signed char)a[4+j],now=m.stats[j],before=a[132+j];
   updated[j]=now;
   if(!delta)continue;
   // Existing growth belongs to the officer. Never use a stale starting value.
   if(before<1||before>200||now<1||now>200||now<before+delta||now-delta<1||now-delta>200)return false;
   updated[j]=now-delta;changed=true;
 }
 if(changed)memcpy(m.stats,updated,sizeof(updated));
 return changed;
}
static bool known(HMODULE h){
 wchar_t path[1024]{};auto n=GetModuleFileNameW(h,path,1024);if(!n||n>=1024)return false;
 HANDLE f=CreateFileW(path,GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);
 if(f==INVALID_HANDLE_VALUE)return false;
 DWORD size=GetFileSize(f,nullptr),got=0;BYTE hash[32]{};
 if(!size||size>8000000){CloseHandle(f);return false;}
 std::vector<BYTE> file(size);bool ok=ReadFile(f,file.data(),size,&got,nullptr)&&got==size;CloseHandle(f);
 if(!ok)return false;
 BCRYPT_ALG_HANDLE alg{};
 if(BCryptOpenAlgorithmProvider(&alg,BCRYPT_SHA256_ALGORITHM,nullptr,0)<0)return false;
 ok=BCryptHash(alg,nullptr,0,file.data(),size,hash,32)>=0;
 BCryptCloseAlgorithmProvider(alg,0);
 constexpr BYTE expected[]={50,78,192,181,32,166,153,32,82,178,94,129,37,161,246,249,44,144,52,75,199,72,147,228,12,169,212,39,246,118,39,32};
 return ok&&!memcmp(hash,expected,32);
}
// One strategy-thread scan only. Cache verified spans, never officer fields.
// A fragmented allocation or a short region falls back to the exact ABI probe.
struct ReadSpan {
 uintptr_t low=0,high=0;
 bool readable(const BYTE* p,size_t n){
    const auto a=reinterpret_cast<uintptr_t>(p);
    if(low&&a>=low&&a<high&&high-a>=n)return true;
    MEMORY_BASIC_INFORMATION q{};
    if(VirtualQuery(p,&q,sizeof q)&&q.State==MEM_COMMIT&&!(q.Protect&(PAGE_GUARD|PAGE_NOACCESS))){
       const auto end=reinterpret_cast<uintptr_t>(q.BaseAddress)+q.RegionSize;
       if(end>a&&end-a>n){
          const auto len=std::min<size_t>(65536,end-a);
          if(api->Readable(p,len)){low=a;high=a+len;return true;}
       }
    }
    return api->Readable(p,n)!=0;
 }
};
struct Reader {
 mutable ReadSpan cells;
 HMODULE module{};const BYTE* table{};
 Reader(){
   if(!GetModuleHandleExW(0,L"SAN14_Condition.dll",&module))return;
   static const HMODULE initial=module;
   static const bool supported=known(initial);
   if(module!=initial||!supported){static LONG warned=0;if(!InterlockedExchange(&warned,1))note("staff-condition unknown version; using current stats");return;}
   table=(const BYTE*)module+0x4aa20;
 }
 ~Reader(){if(module)FreeLibrary(module);}
 void extract(Man& m,P p)const{
   if(!table||m.id<1||m.id>6000)return;
   auto a=table+140*m.id;if(!cells.readable(a,140))return;
   BYTE copy[140];memcpy(copy,a,sizeof(copy));
   if(memcmp(copy,a,sizeof(copy))||memcmp(p+0xec,copy+132,5)==0)return;
   if(recover(m,p,copy)){static LONG logged=0;if(!InterlockedExchange(&logged,1))note("staff-condition v1.2.10 base stats restored; XP retained");}
 }
};
}
