#pragma once
// AI 19.3 us_update and next_us_update are a pair in its Layout registration table.
// Only inspect the table of the matching image. Never invoke the inner pointer here.
namespace courtEditor {
constexpr uintptr_t updateRva=0x4bc0,nextRva=0x626860;
constexpr char digest[]="ce4cde995ddf8139e043e9e716d9c86cfc90ffc238fbbe53cde439340c965969";
using Slot=MenuUpdate volatile*;
static bool matches(const S& path,const S& actual,uintptr_t offset,const std::string& hash){
 return offset==updateRva&&!_wcsicmp(path.c_str(),actual.c_str())&&hash==digest;
}
static Slot inspect(const S& root,MenuUpdate fn){
 MEMORY_BASIC_INFORMATION code{},data{};
 if(!fn||!VirtualQuery((LPCVOID)fn,&code,sizeof(code))||code.State!=MEM_COMMIT||code.Type!=MEM_IMAGE||
    (code.Protect&PAGE_GUARD)||!(code.Protect&(PAGE_EXECUTE|PAGE_EXECUTE_READ|PAGE_EXECUTE_READWRITE|PAGE_EXECUTE_WRITECOPY)))return nullptr;
 const uintptr_t base=uintptr_t(code.AllocationBase),offset=uintptr_t(fn)-base;
 if(offset!=updateRva)return nullptr;
 wchar_t path[1024]{};
 const DWORD len=GetModuleFileNameW((HMODULE)code.AllocationBase,path,1024);
 const S dll=root+L"SAN14_ScenarioEditor.dll";
 if(!len||len>=1024||!matches(dll,path,offset,courtFog::fingerprint(dll)))return nullptr;
 auto p=reinterpret_cast<Slot>(base+nextRva);
 if(!VirtualQuery((LPCVOID)p,&data,sizeof(data))||data.AllocationBase!=code.AllocationBase||
    data.State!=MEM_COMMIT||data.Type!=MEM_IMAGE||(data.Protect&(PAGE_GUARD|PAGE_NOACCESS))||
    !shu::api->Readable((const void*)p,sizeof(MenuUpdate)))return nullptr;
 return p;
}
static bool unchanged(Slot p,MenuUpdate outer,MenuUpdate inner){
 return p&&inner&&inner!=outer&&shu::api->Readable((const void*)p,sizeof(MenuUpdate))&&*p==inner;
}
// Prefix of the optional Host v1 service API. Its registered service tables are pinned.
using Active=bool(__cdecl*)();
struct Session {uint32_t size;Active active;};
struct Broker {uint32_t size,version;void* provide;const void*(__cdecl* get)(const char*,uint32_t,uint32_t*);};
static Active active=nullptr;
static Active lookup(){
 auto h=GetModuleHandleW(L"SAN14_Host.dll");
 if(!h)return nullptr;
 auto get=(const Broker*(__cdecl*)(uint32_t))GetProcAddress(h,"SAN14HostGetApi");
 auto b=get?get(1):nullptr;
 if(!b||b->size<sizeof(Broker)||b->version!=1||!b->get)return nullptr;
 uint32_t size=0;
 auto s=(const Session*)b->get("editor.session",1,&size);
 return s&&size>=sizeof(Session)&&s->size>=sizeof(Session)?s->active:nullptr;
}
}
