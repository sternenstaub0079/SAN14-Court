#pragma once
#include "CourtDiagnostics.h"
namespace courtDiag {
static void owner(const char* event,const void* address){
 if(!address||!InterlockedCompareExchange(&enabled,0,0))return;
 HMODULE module{};
 if(!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,reinterpret_cast<LPCWSTR>(address),&module))return;
 wchar_t path[MAX_PATH]{};
 auto len=GetModuleFileNameW(module,path,MAX_PATH);
 bool foreign=module!=GetModuleHandleW(nullptr)&&module!=instance;

 if(!foreign||!len||len>=MAX_PATH)return;
 auto base=wcsrchr(path,L'\\');if(!base||!base[1])return;
 wchar_t detail[186]{};swprintf_s(detail,L"기존 연결 위치  %.110s  (원인 미확정)",base+1);
 observe(event,detail);
}
static std::string tailOf(const Text& path){
 HANDLE f=CreateFileW(path.c_str(),GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,nullptr,OPEN_EXISTING,0,nullptr);
 if(f==INVALID_HANDLE_VALUE)return {};
 LARGE_INTEGER n{},offset{};DWORD got=0;
 if(!GetFileSizeEx(f,&n)||n.QuadPart<=0){CloseHandle(f);return {};}
 constexpr DWORD maxBytes=256*1024;
 DWORD len=n.QuadPart>maxBytes?maxBytes:DWORD(n.QuadPart);
 offset.QuadPart=n.QuadPart-len;
 std::string buf(len,'\0');
 if(!SetFilePointerEx(f,offset,nullptr,FILE_BEGIN)||!ReadFile(f,&buf[0],len,&got,nullptr))got=0;
 CloseHandle(f);buf.resize(got);return buf;
}
static ULONGLONG number(FILETIME value){
 ULARGE_INTEGER t{};t.HighPart=value.dwHighDateTime;t.LowPart=value.dwLowDateTime;
 return t.QuadPart/10000000;
}
static ULONGLONG startTime(const char* line){
 SYSTEMTIME st{};FILETIME ft{};
 if(sscanf_s(line,"=== %hu-%hu-%hu %hu:%hu:%hu",&st.wYear,&st.wMonth,&st.wDay,&st.wHour,&st.wMinute,&st.wSecond)!=6)return 0;
 return SystemTimeToFileTime(&st,&ft)?number(ft):0;
}
static ULONGLONG processTime(){
 FILETIME created{},exit{},k{},u{},local{};
 if(!GetProcessTimes(GetCurrentProcess(),&created,&exit,&k,&u)||!FileTimeToLocalFileTime(&created,&local))return 0;
 return number(local);
}
// Only consider a previous launch when R43 has already recorded *this*
// launch. Ignore older/rotated files, successful exits and handled exceptions.
static void previous(const std::string& log,ULONGLONG start,ULONGLONG now){
 status=L"직전 실행 판정 보류 (R43 기록 부족 또는 실행 시각 불일치)";
 const auto nil=std::string::npos;
 if(!start||!now)return;
 auto curr=log.rfind(" 실행 시작 (CrashLog");
 if(curr==nil||!curr)return;
 auto ch=log.rfind("=== ",curr);if(ch==nil||!ch)return;
 auto stamp=startTime(log.c_str()+ch);
 if(!stamp||stamp<start||stamp>now+1||curr-ch>30)return;
 auto prior=log.rfind(" 실행 시작 (CrashLog",ch-1);if(prior==nil)return;
 auto ph=log.rfind("=== ",prior);if(ph==nil||prior-ph>30||!startTime(log.c_str()+ph))return;
 auto body=log.substr(ph,ch-ph);
 if(body.find(" 정상 종료 경로(ExitProcess)")!=nil){status=L"직전 실행 정상 종료 경로 기록 있음";return;}
 status=L"직전 실행 정상 종료 기록 없음";
 auto err=body.rfind(" code 0x");
 if(err==nil||body.rfind(" thread ",err)==nil){observe("previous-incomplete");return;}
 unsigned code=0;
 if(sscanf_s(body.c_str()+err," code 0x%8x",&code)!=1){observe("previous-incomplete");return;}
 wchar_t text[181]{};
 auto label=code==0xC0000005u?L"접근 위반":code==0xC00000FDu?L"스택 초과":code==0xC0000094u?L"정수 나눗셈 오류":L"예외";
 swprintf_s(text,L"%s 0x%08X",label,code);
 auto where=body.find("위치:",err);
 if(where!=nil&&where-err<180){
    auto at=body.find_first_not_of(" \t",where+strlen("위치:"));
    auto end=body.find_first_of("+\r\n",at);
    if(at!=nil&&end!=nil&&end>at&&end-at<=128){
       const auto base=body.substr(at,end-at);
       if(base.find_first_of("\\/:<>")==nil&&base.find('\0')==nil){
          wchar_t mod[130]{};int n=MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,base.data(),int(base.size()),mod,129);
          auto dot=wcsrchr(mod,L'.');
          if(n>0&&dot&&(!_wcsicmp(dot,L".dll")||!_wcsicmp(dot,L".exe"))){
             wcscat_s(text,L"  ·  발생 위치  ");wcscat_s(text,mod);
          }
       }
    }
 }
 observe("previous-error",text);
}
static void checkPrevious(){
 FILETIME now{},local{};GetSystemTimeAsFileTime(&now);FileTimeToLocalFileTime(&now,&local);
 previous(tailOf(crash),processTime(),number(local));
}
static bool prepare(const wchar_t* path){
 Text log(path);auto slash=log.find_last_of(L"\\/");
 if(slash==Text::npos||!slash)return false;
 auto root=log.find_last_of(L"\\/",slash-1);if(root==Text::npos)return false;
 output=log.substr(0,slash+1)+L"CourtDiagnostics.txt";
 crash=log.substr(0,root+1)+L"SAN14_CrashLog.log";
 wakeup=CreateEventW(nullptr,FALSE,FALSE,nullptr);
 InterlockedExchange(&enabled,1);return true;
}
static bool write(const Text& report){
 if(output.empty())return false;
 const auto tmp=output+L"."+std::to_wstring(GetCurrentProcessId())+L".tmp";
 int n=WideCharToMultiByte(CP_UTF8,0,report.c_str(),-1,nullptr,0,nullptr,nullptr);if(n<=1)return false;
 std::string utf8(n+3,'\0');memcpy(&utf8[0],"\xef\xbb\xbf",3);
 if(!WideCharToMultiByte(CP_UTF8,0,report.c_str(),-1,&utf8[3],n,nullptr,nullptr))return false;
 HANDLE f=CreateFileW(tmp.c_str(),GENERIC_WRITE,0,nullptr,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);
 if(f==INVALID_HANDLE_VALUE)return false;
 DWORD done=0;
 bool ok=WriteFile(f,utf8.data(),DWORD(n+2),&done,nullptr)&&done==DWORD(n+2);
 CloseHandle(f);
 if(ok&&MoveFileExW(tmp.c_str(),output.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH))return true;
 DeleteFileW(tmp.c_str());return false;
}
struct Report{Text title,body;size_t total=0;Level highest=Info;};
static Report build(){
 static const wchar_t* labels[]={L"안내",L"주의",L"오류",L"긴급"};
 SYSTEMTIME now{};GetLocalTime(&now);
 wchar_t buf[190]{};swprintf_s(buf,L"삼국지14 관제 0.9.88  |  %04u-%02u-%02u %02u:%02u:%02u  |  PID %lu\r\n",now.wYear,now.wMonth,now.wDay,now.wHour,now.wMinute,now.wSecond,GetCurrentProcessId());
 Report result;result.body=Text(buf)+status+L"\r\n";
 // Records are append-only. Snapshot only the count under the producer lock.
 AcquireSRWLockShared(&guard);result.total=used;ReleaseSRWLockShared(&guard);
 result.title=L"이번 실행에서 감지된 문제가 없습니다.";
 for(int level=Urgent;level>=Info;--level){
   for(size_t i=0;i<result.total;i++){
     const auto& e=events[i];auto& r=*e.rule;
     if(r.level!=level)continue;
     swprintf_s(buf,L"[%s %s] %s",labels[level],r.code,r.area);
     if(result.highest<r.level){result.highest=r.level;result.title=Text(buf)+L"  ·  "+std::to_wstring(result.total)+L"건\r\n"+r.reason;}
     result.body+=L"\r\n"+Text(buf);
     swprintf_s(buf,L"  %02u:%02u:%02u  (%hs)\r\n",e.stamp.wHour,e.stamp.wMinute,e.stamp.wSecond,r.tag);
     result.body+=buf;result.body+=r.reason;result.body+=L"\r\n";
     if(e.detail[0])result.body+=Text(e.detail)+L"\r\n";
     result.body+=L"조치  ";result.body+=r.advice;result.body+=L"\r\n";
   }
 }
 if(!result.total)result.body+=L"\r\n"+result.title+L"\r\n";
 result.body+=L"\r\n관제가 감지한 항목만 기록합니다. 같은 코드는 실행당 첫 발생만 표시합니다.\r\n";
 return result;
}
static void reportOnly(){
 try{write(build().body);}catch(...){}
}
}
