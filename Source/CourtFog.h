#pragma once
// Loaded once on the court worker. The 4.9 minimap and the R43 copy have the
// same basename as the full fog engine but do not own the strategy update.
namespace courtFog {
enum class Package { Missing, Other, MapOnly, Fog21 };
constexpr uintptr_t strategyOffset=0x3D220;
// Bounded buffer shared by the fog and video checks. Nothing runs per frame.
static std::string fingerprint(const S& file){
 HANDLE f=CreateFileW(file.c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);
 if(f==INVALID_HANDLE_VALUE)return {};
 LARGE_INTEGER size{};BCRYPT_ALG_HANDLE alg{};BCRYPT_HASH_HANDLE ctx{};
 bool ok=GetFileSizeEx(f,&size)&&size.QuadPart>0&&size.QuadPart<=8000000&&
         BCryptOpenAlgorithmProvider(&alg,BCRYPT_SHA256_ALGORITHM,nullptr,0)>=0&&
         BCryptCreateHash(alg,&ctx,nullptr,0,nullptr,0,0)>=0;
 BYTE buf[32768],sum[32]{};
 while(ok&&size.QuadPart>0){
    DWORD got=0,len=size.QuadPart>sizeof(buf)?DWORD(sizeof(buf)):DWORD(size.QuadPart);
    ok=ReadFile(f,buf,len,&got,nullptr)&&got==len&&BCryptHashData(ctx,buf,len,0)>=0;
    size.QuadPart-=got;
 }
 ok=ok&&BCryptFinishHash(ctx,sum,32,0)>=0;
 if(ctx)BCryptDestroyHash(ctx);
 if(alg)BCryptCloseAlgorithmProvider(alg,0);
 CloseHandle(f);
 if(!ok)return {};
 static constexpr char digits[]="0123456789abcdef";
 std::string hex;hex.reserve(64);for(BYTE n:sum){hex+=digits[n>>4];hex+=digits[n&15];}
 return hex;
}
static Package identify(const S& file){
 if(GetFileAttributesW(file.c_str())==INVALID_FILE_ATTRIBUTES&&GetLastError()==ERROR_FILE_NOT_FOUND)return Package::Missing;
 const auto hex=fingerprint(file);
 if(hex=="878f7783794b0caf38234a28289e1f947bd4258bcb35f0367936fadc4190efe6")return Package::Fog21;
 if(hex=="d44061554165f15aec24fdf905ab9b57069f431de0b28bb95358203ff78d09b1")return Package::MapOnly;
 return Package::Other;
}
static bool matches(Package type,const S& rootDll,const S& module,uintptr_t offset){
 return type==Package::Fog21&&offset==strategyOffset&&!_wcsicmp(rootDll.c_str(),module.c_str());
}
static bool owns(Package type,const S& rootDll,MenuUpdate fn){
 if(!fn||type!=Package::Fog21)return false;
 MEMORY_BASIC_INFORMATION m{};
 if(!VirtualQuery((LPCVOID)fn,&m,sizeof(m))||m.State!=MEM_COMMIT||m.Type!=MEM_IMAGE||
    (m.Protect&PAGE_GUARD)||!(m.Protect&(PAGE_EXECUTE|PAGE_EXECUTE_READ|PAGE_EXECUTE_READWRITE|PAGE_EXECUTE_WRITECOPY)))return false;
 auto offset=uintptr_t(fn)-uintptr_t(m.AllocationBase);
 if(offset!=strategyOffset)return false;
 HMODULE module{};wchar_t path[1024]{};
 if(!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS,(LPCWSTR)fn,&module))return false;
 DWORD len=GetModuleFileNameW(module,path,1024);
 bool valid=module==m.AllocationBase&&len&&len<1024&&matches(type,rootDll,path,offset);
 FreeLibrary(module);return valid;
}
enum class Result { Pending, Applied, Skipped };
static bool appliedLine(const std::string& text,size_t pos,const char* token,size_t count){
 if(text.compare(pos,count,token))return false;
 const size_t at=pos+count;
 return at==text.size()||text[at]==' '||text[at]=='\t'||text[at]=='\r'||text[at]=='\n';
}
static Result outcome(const std::string& text){
 // Last complete verdict wins. ApplyFog returning 1 alone is inconclusive.
 Result result=Result::Pending;
 for(size_t i=0;i<text.size();){
   if(!text.compare(i,3,"\xef\xbb\xbf"))i+=3;
   if(appliedLine(text,i,"APPLIED: trial 31",17)||appliedLine(text,i,"ALREADY APPLIED: trial 31",25))result=Result::Applied;
   if(!text.compare(i,8,"SKIPPED:")||!text.compare(i,16,"CORE31: DISABLED"))result=Result::Skipped;
   size_t end=text.find('\n',i);if(end==std::string::npos)break;i=end+1;
 }
 return result;
}
struct Log {
 FILETIME stamp{};DWORD low{},high{};std::string text;
 bool refresh(const S& path,const FILETIME& start){
   WIN32_FILE_ATTRIBUTE_DATA info{};
   if(!(start.dwHighDateTime||start.dwLowDateTime)||!GetFileAttributesExW(path.c_str(),GetFileExInfoStandard,&info)||
      CompareFileTime(&info.ftLastWriteTime,&start)<0){
       bool changed=!text.empty();stamp={};text.clear();return changed;
   }
   if(!CompareFileTime(&stamp,&info.ftLastWriteTime)&&low==info.nFileSizeLow&&high==info.nFileSizeHigh)return false;
   auto fresh=courtDiag::tailOf(path);
   if(fresh.empty()&&(info.nFileSizeLow||info.nFileSizeHigh)){stamp={};text.clear();return true;}
   stamp=info.ftLastWriteTime;low=info.nFileSizeLow;high=info.nFileSizeHigh;
   text.swap(fresh);return true;
 }
};
// Loader 7 starts the shared body through D3DCOMPILER_43. A file left
// on just one side cannot start Fog. Respect an active body, a legacy
// xinput loader, or the actual module even if its files were moved.
static bool expect(Package kind,bool active,bool body,bool stub){
 return kind==Package::Fog21&&(active||(body&&stub));
}
static bool notMissing(const S& path){
 const DWORD attrs=GetFileAttributesW(path.c_str());
 if(attrs!=INVALID_FILE_ATTRIBUTES)return !(attrs&FILE_ATTRIBUTE_DIRECTORY);
 const auto err=GetLastError();
 return err!=ERROR_FILE_NOT_FOUND&&err!=ERROR_PATH_NOT_FOUND;
}
static bool startupExpected(Package kind,const S& dir,const S& fog){
 if(kind!=Package::Fog21)return false;
 const S body=dir+L"SAN14_Loader.dll",stub=dir+L"D3DCOMPILER_43.dll";
 if(expect(kind,GetModuleHandleW(fog.c_str())||GetModuleHandleW(body.c_str()),
           notMissing(body),notMissing(stub)))return true;
 const auto legacy=fingerprint(dir+L"xinput1_3.dll");
 return legacy=="fac8c1402543f792ed9c6d128732f19b4195fba1513b6d7e2f90b5113008a957"||
        legacy=="8edafd1968330b9cd4378bf455f9c6c9b725e39d09d4814866980b1cfd01f244";
}
struct Watch {
 S root,lib;Package type;
 FILETIME started{};Log core,loader,compat;
 Result result=Result::Pending;bool done=false,deferred=false;
 explicit Watch(const S& dir):root(dir),lib(dir+L"SAN14_FogTrial.dll"),type(identify(lib)){
   FILETIME end{},k{},u{};GetProcessTimes(GetCurrentProcess(),&started,&end,&k,&u);
 }
 void sample(){
   if(core.refresh(root+L"SAN14_FogStartup43.log",started))result=outcome(core.text);
   if(loader.refresh(root+L"SAN14_FogLoader6.log",started))done=loader.text.find("SAN14_ApplyFog")!=std::string::npos;
   if(compat.refresh(root+L"SAN14_FogCompat48.log",started))deferred=compat.text.find("deferred main-map update")!=std::string::npos&&
            compat.text.find("installed main-map update")==std::string::npos&&
            compat.text.find("main-map update installed on native")==std::string::npos;
 }
};
}
