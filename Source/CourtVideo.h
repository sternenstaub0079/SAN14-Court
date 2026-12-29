#pragma once
// Compatibility for the 2026-11-26 cut-in video player with Fog 2.1 + 2D.
// Its private MF decoder is not a game renderer. Keep all game windows,
// fog visibility tests, draw callbacks and scene devices on their old paths.
namespace courtVideo {
constexpr char videoHash[]="050fddc98db427c9a3da09bf903cb6a1fd3d93be3b9b5355d41cd054c1543d88";
constexpr char seasonHash[]="eab751944b1eb1684ea360e9aeaa1fc5de20ffd060db74c7f21e319056ea11a0";
static bool sprites(const std::string& hash){
 return hash=="fef6217090f60a2b99f1089788e5f59b6c68c39b203ce1d3519621e6f8638887"||
        hash=="fc9bd1feabdebc50ba313fdad9e9ae732c82779dc337cf6519e763bff9750bd5"||
        hash=="5e4c8b4e25bb5b04edb806d799faf34bb43e16bececbb4644ef544c58c5939ef";
}
struct Loaded {
 HMODULE h{};
 Loaded(const Loaded&)=delete;
 Loaded& operator=(const Loaded&)=delete;
 explicit Loaded(const S& path){
    if(!GetModuleHandleExW(0,path.c_str(),&h))return;
    wchar_t full[1024]{};DWORD n=GetModuleFileNameW(h,full,1024);
    if(!n||n>=1024||_wcsicmp(full,path.c_str())){FreeLibrary(h);h=nullptr;}
 }
 ~Loaded(){if(h)FreeLibrary(h);}
 void* creator()const{return h?(void*)GetProcAddress(h,"D3D11CreateDevice"):nullptr;}
};
enum class Result { Inactive, Connected, Direct, Unsupported, Protection };
static bool playerImage(HMODULE h){
 // One known build. The import has a single caller inside its hardware
 // decoder initialization. No general scanning or executable code changes.
 if(!h)return false;
 auto p=(const BYTE*)h;
 const auto dos=(const IMAGE_DOS_HEADER*)p;
 if(dos->e_magic!=IMAGE_DOS_SIGNATURE||dos->e_lfanew<64||dos->e_lfanew>2048)return false;
 const auto nt=(const IMAGE_NT_HEADERS64*)(p+dos->e_lfanew);
 if(nt->Signature!=IMAGE_NT_SIGNATURE||nt->FileHeader.Machine!=IMAGE_FILE_MACHINE_AMD64||
    nt->FileHeader.TimeDateStamp!=0x6b08b870||nt->OptionalHeader.SizeOfImage!=0x2e20000)return false;
 const auto& imports=nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IAT];
 if(imports.VirtualAddress>0x4a3a0||imports.Size<8||0x4a3a0-imports.VirtualAddress>imports.Size-8)return false;
 const BYTE createCall[]={0xe8,0x1b,0x69,0x01,0x00};
 const BYTE deviceImport[]={0xff,0x25,0xd5,0xa3,0x02,0x00};
 return !memcmp(p+0x96a5,createCall,sizeof createCall)&&!memcmp(p+0x1ffc5,deviceImport,sizeof deviceImport);
}
static Result connectPlayer(HMODULE player,void* viaMap,void* system){
 if(!playerImage(player)||!system||!viaMap||system==viaMap)return Result::Unsupported;
 auto item=(void* volatile*)((BYTE*)player+0x4a3a0);
 MEMORY_BASIC_INFORMATION q{};
 if(!VirtualQuery((const void*)item,&q,sizeof(q))||q.State!=MEM_COMMIT||q.Type!=MEM_IMAGE||
    q.AllocationBase!=player||(q.Protect!=PAGE_READONLY&&q.Protect!=PAGE_READWRITE&&q.Protect!=PAGE_WRITECOPY))return Result::Unsupported;
 if(*item==system)return Result::Direct;
 if(*item!=viaMap)return Result::Unsupported;
 DWORD prior{},unused{};const bool protect=q.Protect==PAGE_READONLY;
 if(protect&&!VirtualProtect((void*)item,sizeof(void*),PAGE_READWRITE,&prior))return Result::Unsupported;
 const auto previous=InterlockedCompareExchangePointer(item,system,viaMap);
 if(protect&&!VirtualProtect((void*)item,sizeof(void*),prior,&unused)){
    if(previous==viaMap)InterlockedCompareExchangePointer(item,viaMap,system);
    if(!VirtualProtect((void*)item,sizeof(void*),prior,&unused))return Result::Protection;
    return Result::Unsupported;
 }
 if(*item!=system)return Result::Unsupported;
 return previous==viaMap?Result::Connected:Result::Direct;
}
// Worker only. If the known decoder or sprite plugin is still being
// loaded, wait for that exact module without polling disk or blocking UI.
struct Retry {
 S root,path;
 ULONGLONG next{},end{};
};
static Retry retry;
static Result separate(const S& root,S* absent=nullptr){
 const auto ini=root+L"San14CutinVideo.ini";
 if(GetFileAttributesW(ini.c_str())==INVALID_FILE_ATTRIBUTES||
    GetFileAttributesW((root+L"San14CutinVideo.on").c_str())==INVALID_FILE_ATTRIBUTES||
    GetFileAttributesW((root+L"San14CutinVideo.play").c_str())==INVALID_FILE_ATTRIBUTES)return Result::Inactive;
 if(!GetPrivateProfileIntW(L"Video",L"HardwareDecode",1,ini.c_str())){
    if(absent){
       const UINT compose=GetPrivateProfileIntW(L"Video",L"GpuCompose",2,ini.c_str());
       note(compose==1?"r43-video-cpu-selected compose=gpu":compose==0?
            "r43-video-cpu-selected compose=cpu":"r43-video-cpu-selected compose=default");
    }
    return Result::Inactive;
 }
 const auto path=root+L"d3d11.dll",second=root+L"d3d11_chain.dll";
 Loaded front(path),chain(second);
 auto twoD=chain.h?chain.h:front.h;
 if(!front.h||!twoD||!GetProcAddress(twoD,"San14SpritesSettings")){
   if(absent&&(!chain.h||!front.h)&&sprites(courtFog::fingerprint(second))&&courtFog::fingerprint(path)==seasonHash)
      *absent=front.h?second:path;
   else if(absent&&!front.h&&sprites(courtFog::fingerprint(path)))*absent=path;
   return Result::Inactive;
 }
 if(!sprites(courtFog::fingerprint(chain.h?second:path)))return Result::Unsupported;
 if(chain.h&&courtFog::fingerprint(path)!=seasonHash)return Result::Unsupported;
 S waiting;
 for(const wchar_t* name:{L"SAN14_AI_PreviousInput.dll",L"dinput8.dll"}){
   const auto file=root+name;Loaded player(file);
   if(courtFog::fingerprint(file)!=videoHash)continue;
   if(!player.h){waiting=file;continue;}
   wchar_t dir[1024]{};auto n=GetSystemDirectoryW(dir,1024);
   if(!n||n>=1024)return Result::Unsupported;
   Loaded sys(S(dir)+L"\\d3d11.dll");
   if(!sys.h||sys.h==front.h)return Result::Unsupported;
   auto next=sys.creator();
   MEMORY_BASIC_INFORMATION q{};
   if(!next||!VirtualQuery(next,&q,sizeof(q))||q.AllocationBase!=sys.h)return Result::Unsupported;
   const auto result=connectPlayer(player.h,front.creator(),next);
   // The player can outlive the helper. Keep a single reference to the
   // already-loaded system runtime when we supplied the decoder's address.
   if(result==Result::Connected)sys.h=nullptr;
   return result;
 }
 if(absent&&!waiting.empty()){*absent=waiting;return Result::Inactive;}
 return Result::Unsupported;
}
static void attempt(const S& root,ULONGLONG deadline){
 const auto t=GetTickCount64();S absent;
 const auto result=separate(root,&absent);
 if(!absent.empty()){
   retry={root,absent,t+400,deadline};
   note("r43-video-await-module");return;
 }
 if(result==Result::Inactive)return;
 if(result==Result::Protection){note("r43-video-protection");return;}
 if(result==Result::Unsupported){note("r43-video-unconfirmed");return;}
 char line[104]{};
 std::snprintf(line,sizeof line,"r43-video-%s startup_ms=%llu",result==Result::Connected?"gpu-isolated":"gpu-direct",GetTickCount64()-t);
 note(line);
}
static void prepare(const S& root){
 retry={};attempt(root,GetTickCount64()+30000);
}
static void poll(ULONGLONG now){
 if(!retry.next||now<retry.next)return;
 if(now>=retry.end){retry={};note("r43-video-module-absent");return;}
 retry.next=now+400;
 if(!GetModuleHandleW(retry.path.c_str()))return;
 try{
    auto job=std::move(retry);retry={};
    if(courtFog::identify(job.root+L"SAN14_FogTrial.dll")!=courtFog::Package::Fog21){
       note("r43-video-unconfirmed");return;
    }
    attempt(job.root,job.end);
 }catch(...){retry={};note("r43-video-unconfirmed");}
}
}
