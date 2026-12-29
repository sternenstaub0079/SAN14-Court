#pragma once
// R43.51 domestic_player.cpp, area_at and player loop. Pure observation on the strategy thread.
namespace development {
struct Row{P identity;WORD values[3];};
struct Sample {P world,clock,force;int ruler,fid,day;Row region[501];};
static Sample previous{};
static bool warned=false;
static bool capture(const Context& c,int date,Sample* fresh){
 __try{
    if(!api||!api->Readable||!c.world||!c.clock||!c.force||c.fid<1||c.fid>51||date<=0)return false;
    auto tab=c.world+0x6caf0;
    if(!api->Readable(tab+8,500*sizeof(P)))return false;
    fresh->world=c.world;fresh->clock=c.clock;fresh->force=c.force;
    fresh->ruler=c.ruler;fresh->fid=c.fid;fresh->day=date;
    for(int i=1;i<=500;i++){
       const auto p=field<P>(tab,i*sizeof(P));
       if(!p||!api->Readable(p,0x98)||field<BYTE>(p,0x78)!=c.fid)continue;
       Row r{p,{field<WORD>(p,0x3c),field<WORD>(p,0x3e),field<WORD>(p,0x40)}};
       if(r.values[0]<=1000&&r.values[1]<=1000&&r.values[2]<=1000)fresh->region[i]=r;
    }
    return true;
 }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
static bool append(const std::string& text){
 if(root.empty())return false;
 const auto f=CreateFileW((root+L"\\HanDevelopment.tsv").c_str(),FILE_APPEND_DATA|FILE_READ_ATTRIBUTES,FILE_SHARE_READ|FILE_SHARE_WRITE,nullptr,OPEN_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);
 if(f==INVALID_HANDLE_VALUE)return false;
 LARGE_INTEGER length{};DWORD done=0;
 auto send=[&](const char* data,size_t count){return WriteFile(f,data,(DWORD)count,&done,nullptr)&&done==count;};
 static constexpr char headings[]=u8"\xEF\xBB\xBF이전일\t현재일\t지역번호\t항목\t이전값\t현재값\t증감\r\n";
 bool ok=GetFileSizeEx(f,&length)&&(length.QuadPart||send(headings,sizeof(headings)-1))&&send(text.data(),text.size());
 CloseHandle(f);return ok;
}
static void sample(const Context& c,int day,scenario::Signal signal) noexcept {
 if(!logDevelopment||nation(c.ruler)!=3){if(previous.day)previous={};return;}
 const bool continuous=signal==scenario::Signal::none&&previous.day&&day>=previous.day&&
   previous.world==c.world&&previous.clock==c.clock&&previous.force==c.force&&previous.fid==c.fid&&previous.ruler==c.ruler;
 if(continuous&&day==previous.day)return;
 try{
    Sample current{};if(!capture(c,day,&current)){previous={};return;}
    if(continuous){
       std::string log;
       static const char* fieldName[]={u8"상업",u8"농업",u8"병영"};
       for(int i=1;i<=500;++i){
          const auto& a=previous.region[i];const auto& b=current.region[i];
          if(!b.identity||b.identity!=a.identity)continue;
          for(int k=0;k<3;k++)if(a.values[k]!=b.values[k]){
             char line[120]{};
             int n=std::snprintf(line,sizeof(line),"%08d\t%08d\t%d\t%s\t%d\t%d\t%d\r\n",
                previous.day,day,i,fieldName[k],a.values[k],b.values[k],int(b.values[k])-a.values[k]);
             if(n>0&&n<int(sizeof(line)))log.append(line,size_t(n));
          }
       }
       if(!log.empty()&&!append(log)&&!warned){warned=true;note("han-development-log-unavailable");}
    }
    previous=current;
 }catch(...){previous={};}
}
}
