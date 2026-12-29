#pragma once
// Inside shu. The public MeritTraits diagnostic table exposes the exact native
// save digest. Never infer identity from date, force, save number or file time.
namespace saveLink {
struct Sym{const char* name;const void* address;};
struct Key{ULONGLONG epoch;BYTE bytes[32];bool valid;};
static const volatile ULONGLONG* epoch{};
static const volatile int* ok{};
static const volatile BYTE* hash{};
static bool resolve(){
 if(epoch&&ok&&hash)return true;
 HMODULE mod=GetModuleHandleW(L"SAN14_MeritTraits.dll");if(!mod)return false;
 auto get=(const Sym*(__cdecl*)())GetProcAddress(mod,"SAN14_MeritDiagnosticsV1");
 if(!get)return false;
 __try{
   auto q=get();if(!q)return false;
   for(int i=0;i<512&&q[i].name;++i){
     auto s=q[i];
     if(!strcmp(s.name,"world_epoch"))epoch=(const volatile ULONGLONG*)s.address;
     if(!strcmp(s.name,"active_save_hash_ok"))ok=(const volatile int*)s.address;
     if(!strcmp(s.name,"active_save_hash"))hash=(const volatile BYTE*)s.address;
   }
 }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
 return epoch&&ok&&hash;
}
static bool readKey(Key& k){
 if(!resolve())return false;
 __try{
   k.epoch=*epoch;k.valid=*ok==1;
   for(int i=0;i<32;i++)k.bytes[i]=hash[i];
   MemoryBarrier();
   for(int i=0;i<32;i++)if(k.bytes[i]!=hash[i])return false;
   return k.epoch==*epoch&&k.valid==(*ok==1);
 }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
static bool same(const Key& a,const Key& b){return a.epoch==b.epoch&&a.valid==b.valid&&!memcmp(a.bytes,b.bytes,32);}
static S folder(){return root+L"\\SaveLinks";}
static S path(const Key& k){
 S s=folder()+L"\\";constexpr auto hex=L"0123456789abcdef";
 for(BYTE x:k.bytes){s+=hex[x>>4];s+=hex[x&15];}
 return s+L".court";
}
static bool read(const Key& k,Record& r){
 if(!k.valid)return false;
 HANDLE h=CreateFileW(path(k).c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);
 if(h==INVALID_HANDLE_VALUE)return false;
 DWORD got=0;bool done=GetFileSize(h,nullptr)==sizeof(r)&&ReadFile(h,&r,sizeof(r),&got,nullptr)&&got==sizeof(r);
 CloseHandle(h);return done&&intact(r);
}
static bool store(const Key& k,const Record& r){
 if(!k.valid||!intact(r))return false;
 CreateDirectoryW(root.c_str(),nullptr);CreateDirectoryW(folder().c_str(),nullptr);
 S name=path(k),tmp=name+L"."+std::to_wstring(GetCurrentProcessId())+L".tmp";
 Record prior{};
 if(read(k,prior))return !memcmp(&prior,&r,sizeof(r));
 HANDLE h=CreateFileW(tmp.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
 if(h==INVALID_HANDLE_VALUE)return false;
 DWORD put=0;bool done=WriteFile(h,&r,sizeof(r),&put,nullptr)&&put==sizeof(r)&&FlushFileBuffers(h);
 CloseHandle(h);if(done&&MoveFileW(tmp.c_str(),name.c_str()))return true;
 DeleteFileW(tmp.c_str());return false;
}
static SRWLOCK gate=SRWLOCK_INIT;
static Key seen{};static Record staged{};static bool armed=false,known=false;
static void sample(const Record* update,bool baseline){
 AcquireSRWLockExclusive(&gate);
 try{
   Key now{};
   if(readKey(now)){
     if(baseline||!known||now.epoch!=seen.epoch){
        known=true;armed=false;seen=now;
     }else if(!same(now,seen)){
        if(armed&&now.valid)note(store(now,staged)?"court-save-linked":"court-save-conflict-or-io");
        seen=now;
     }
     if(update){staged=*update;armed=true;}
   }
 }catch(...){armed=false;note("court-save-link-unavailable");}
 ReleaseSRWLockExclusive(&gate);
}
static bool recover(const Context& context,const StatusSample& sampleInfo){
 Key key{};Record r{};
 if(!readKey(key)||!read(key,r)||r.ruler!=context.ruler)return false;
 Context c{};Book b;
 if(!guarded(b,c)||!b.ok||!sampleInfo.continues(c,b.date)||b.date!=sampleInfo.date)return false;
 if(b.isHan()){b.hanOpening=cityRanks::firstDay(c,b.date);b.unlock();}
 if(!restore(b,r))return false;
 Key again{};if(!readKey(again)||!same(key,again))return false;
 keep(b,c);
 AcquireSRWLockExclusive(&lock);publishBook(b,c,true);
 InterlockedExchange(&warmSignal,2);ReleaseSRWLockExclusive(&lock);
 if(wake)SetEvent(wake);
 report(b);note("court-save-restored");return true;
}
}
