#pragma once
// Included inside namespace shu. Read-only diagnostics emitted by R43 MeritTraits
// after a successful scenario/restart or load. No write access or extra game hooks.
namespace scenario {
enum class Signal { none, fresh, load };
static Signal parse(const std::string& line){
 if(line.find("\"event\":\"runtime_diagnostic\"")==std::string::npos)return Signal::none;
 if(line.find("\"message\":\"MeritTraits: scenario/restart base-stat profiles captured.\"")!=std::string::npos)
    return Signal::fresh;
 for(auto prefix:{"\"message\":\"MeritTraits: exact-save metadata restored;",
                  "\"message\":\"MeritTraits: legacy/import save;",
                  "\"message\":\"MeritTraits R40: companion metadata for this save could not be matched;"})
   if(line.find(prefix)!=std::string::npos)return Signal::load;
 return Signal::none;
}
struct Journal {
 S path;
 ULONGLONG cursor=0;
 FILETIME created{};
 void begin(const S& name){
   path=name;cursor=0;created={};
   WIN32_FILE_ATTRIBUTE_DATA a{};
   if(GetFileAttributesExW(path.c_str(),GetFileExInfoStandard,&a)){
      created=a.ftCreationTime;
      cursor=(ULONGLONG(a.nFileSizeHigh)<<32)|a.nFileSizeLow;
   }else if(GetLastError()!=ERROR_FILE_NOT_FOUND&&GetLastError()!=ERROR_PATH_NOT_FOUND)path.clear();
 }
 // Observe is throttled to 2 Hz on the existing strategy callback. No file reads
 // in rendering, detail, list, or per-officer command calculations.
 Signal poll(){
   WIN32_FILE_ATTRIBUTE_DATA a{};
   if(path.empty()||!GetFileAttributesExW(path.c_str(),GetFileExInfoStandard,&a))return Signal::none;
   auto end=(ULONGLONG(a.nFileSizeHigh)<<32)|a.nFileSizeLow;
   if(cursor==end&&!CompareFileTime(&created,&a.ftCreationTime))return Signal::none;
   HANDLE f=CreateFileW(path.c_str(),GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,
                         nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);
   if(f==INVALID_HANDLE_VALUE)return Signal::none;
   BY_HANDLE_FILE_INFORMATION info{};
   if(!GetFileInformationByHandle(f,&info)){CloseHandle(f);return Signal::none;}
   end=(ULONGLONG(info.nFileSizeHigh)<<32)|info.nFileSizeLow;
   if(cursor>end||CompareFileTime(&created,&info.ftCreationTime))cursor=0;
   created=info.ftCreationTime;
   constexpr DWORD maxRead=65536;
   const bool clipped=end-cursor>maxRead;
   ULONGLONG pos=clipped?end-maxRead:cursor;
   LARGE_INTEGER off{};off.QuadPart=pos;
   char bytes[maxRead];DWORD n=0;
   bool ok=SetFilePointerEx(f,off,nullptr,FILE_BEGIN)&&ReadFile(f,bytes,DWORD(end-pos),&n,nullptr);
   CloseHandle(f);if(!ok||!n)return Signal::none;
   Signal last=Signal::none;
   DWORD from=0;
   for(DWORD i=0;i<n;++i)if(bytes[i]=='\n'){
     if((from||!clipped)&&i>from&&bytes[from]=='{'){
       auto signal=parse(std::string(bytes+from,i-from));
       if(signal!=Signal::none)last=signal;
     }
     from=i+1;
   }
   cursor=pos+from; // Retry any incomplete line, never replay a completed one.
   return last;
 }
};
static Journal journal;
static void connect(){
 if(!GetModuleHandleW(L"SAN14_MeritTraits.dll")&&GetFileAttributesW((S(fileName).substr(0,S(fileName).find_last_of(L'\\'))+L"\\modules\\MeritTraits.ini").c_str())==INVALID_FILE_ATTRIBUTES){
    journal.path.clear();note("scenario-manual-no-merit");return;
 }
 wchar_t base[MAX_PATH]{};
 DWORD n=GetEnvironmentVariableW(L"LOCALAPPDATA",base,MAX_PATH);
 if(n&&n<MAX_PATH)journal.begin(S(base)+L"\\SAN14CE_MeritTraits\\CEKO_6a6d9f72\\logs\\events.0.jsonl");
 note(!journal.path.empty()&&GetModuleHandleW(L"SAN14_MeritTraits.dll")?"scenario-monitor-ready":"scenario-monitor-waiting");
}
}
