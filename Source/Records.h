#pragma once
inline unsigned digest(const Record& rec){
 const unsigned char* src=reinterpret_cast<const unsigned char*>(&rec);
 unsigned a=2166136261u;
 for(size_t i=0;i<offsetof(Record,checksum);i++)a=(a^src[i])*16777619u;
 return a;
}
#include "LegacySeats.h"
inline bool intact(const Record& r){
 if(r.magic!=0x53485534||r.version!=6||!supported(r.ruler)||r.checksum!=digest(r)||r.floor<0||r.floor>4||r.declared<0||r.declared>1)return false;
 const int w=nation(r.ruler),head=r.posts[0];
 if(head&&(!commander(w,head)||!r.posts[head]))return false;
 for(int j=1;j<=N;j++)if(r.posts[j]){
   if(!listed(w,j)||r.posts[j]<1||r.posts[j]>6000)return false;
   if(head&&aide(w,j)&&r.posts[j]==r.posts[head])return false;
   for(int i=1;i<j;++i)if(r.posts[i]==r.posts[j]&&!compatible(w,i,j))return false;
 }
 return true;
}
inline bool normalizeBoard(Record& src){
 if(nation(src.ruler)!=0||!(src.posts[1]||src.posts[2]||src.posts[3]))return intact(src);
 if(src.magic!=0x53485534||src.version!=6||!supported(src.ruler)||src.checksum!=digest(src))return false;
 Record out=src;
 // Former Shu Three Excellencies can share a holder with one army seat only.
 for(int k=1;k<=3;k++)if(int id=src.posts[k]){
    if(id<1||id>6000)return false;
    for(int j=k+1;j<=N;j++)if(src.posts[j]==id&&!martial(0,j))return false;
    out.posts[k]=0;
 }
 out.checksum=digest(out);
 if(!intact(out))return false;
 src=out;return true;
}
inline bool importBoard(Record& src){
 if(src.magic!=0x53485534||src.version!=5||src.checksum!=digest(src)||!supported(src.ruler))return false;
 const int w=nation(src.ruler);
 if(src.posts[0]&&(w!=3||!han::command(src.posts[0])||!src.posts[src.posts[0]]))return false;
 Record r=src;r.version=6;std::fill_n(r.posts,N+1,0);
 for(int j=1;j<=N;j++)if(src.posts[j]){
   if(!priorListed[w][j]||src.posts[j]<1||src.posts[j]>6000)return false;
   const int k=priorSeat[w][j];if(k)r.posts[k]=src.posts[j];
 }
 // Preserve the incumbent head. No guess for a vacant office, and never promote a retired seat.
 r.posts[0]=w==3?src.posts[0]:w==2?(r.posts[47]?47:r.posts[41]?41:0):r.posts[52]?52:0;
 if(r.posts[0])for(int j=1;j<=N;++j)
    if(aide(w,j)&&r.posts[j]==r.posts[r.posts[0]])r.posts[j]=0;
 r.checksum=digest(r);if(!normalizeBoard(r))return false;
 src=r;return true;
}
// Only for records that predate the military/civil split.
inline bool oldGeneral(bool w,int k){
 if(w)return k==52||(priorListed[1][k]&&weiGeneral[k]);
 if(k>=117&&k<=140)return true;
 return k==24||(k>=52&&k<=59)||(k>=62&&k<=66);
}
inline bool compatibleV4(bool w,int a,int b){
 if(!a||!b||oldGeneral(w,a)==oldGeneral(w,b))return false;
 const int officer=oldGeneral(w,a)?b:a,rank=officer==b?a:b;
 if(w&&rank==24&&(officer==26||officer==27))return false;
 if(rank==52&&(officer==161||officer==160||(!w&&officer==159)||(w&&(officer==141||officer==143||officer==151))))return false;
 return true;
}
inline bool compatibleC(bool w,int a,int b){
 if(w&&(a==52||b==52)){
   const int other=a==52?b:a;
   if(listed(true,other)&&weiList.tab[other]==5)return false;
 }
 if(!w&&((a==52&&fieldStaff(b))||(b==52&&fieldStaff(a))))return false;
 return priorListed[w][a]&&priorListed[w][b]&&compatibleV4(w,a,b);
}
// C and older records are read-only. D slots keep the same stable seat IDs.
// Validate the old pairs before retiring a now-incompatible secondary duty.
inline bool importC(Record& r){
 if(r.magic!=0x53485534||r.version!=5||!supported(r.ruler)||r.checksum!=digest(r))return false;
 const bool w=wei::applies(r.ruler);
 Record out=r;
 for(int j=1;j<=N;++j)if(r.posts[j]){
   if(!priorListed[w][j]||r.posts[j]<1||r.posts[j]>6000)return false;
   for(int i=1;i<j;++i)if(r.posts[i]==r.posts[j]){
     if(!compatibleC(w,i,j))return false;
     if(priorSeat[w][i]&&priorSeat[w][j]&&listed(w,i)&&listed(w,j)&&!compatible(w,i,j)){
       const auto grade=[&](int k){return w?precedence::weiBand(k):precedence::shuRanks.grade[k];};
       const int x=grade(i),y=grade(j);
       out.posts[(x<y||(x==y&&oldGeneral(w,i)))?j:i]=0;
     }
   }
 }
 out.checksum=digest(out);
 if(!importBoard(out))return false;
 r=out;return true;
}
// Stable IDs. Reading an older slot never writes to its original file.
inline bool compactRecord(Record& r){
 const bool w=wei::applies(r.ruler);
 for(int k=1;k<=N;k++)if(!priorListed[w][k]||(w?!previousWei(k):addedShu(k)))r.posts[k]=0;
 r.version=5;r.checksum=digest(r);return importBoard(r)||importC(r);
}
// Original 100-seat Shu roster, same binary format, separate filename.
// The three retired slots have no successor. Do not reassign their holders.
inline bool oldShu(int k){
 if(k==11||k==48||k==49||(k>=73&&k<=77)||k==85||k==92||k==94||k==95)return true;
 return priorListed[0][k]&&!addedShu(k);
}
inline bool importFirstHundred(Record& r,bool second=false){
 if(!isShu(r.ruler)||r.version!=5||r.checksum!=digest(r))return false;
 for(int j=1;j<=N;++j)if(r.posts[j]){
   if(r.posts[j]<0||r.posts[j]>6000)return false;
   if(second){if(!oldShu(j))return false;}
   else if(j==24||j==25||j==157||(!oldShu(j)&&j!=37&&j!=69&&j!=70))return false;
   for(int i=1;i<j;++i)if(r.posts[i]==r.posts[j]&&!compatibleV4(false,i,j))return false;
 }
 return compactRecord(r);
}
// 0.9.22-23. Retire the guest bureau only. Keep any concurrent military command.
inline bool importWeiB(Record& r){
 if(!wei::applies(r.ruler)||r.version!=5||r.checksum!=digest(r)||r.posts[85]||r.posts[36]<0||r.posts[36]>6000)return false;
 if(r.posts[36])for(int i=1;i<=N;++i)
   if(i!=36&&r.posts[i]==r.posts[36]&&!compatibleC(true,i,85))return false;
 r.posts[36]=0;r.checksum=digest(r);return importC(r);
}
inline bool oldWeiPair(int a,int b){
 auto military=[](int k){return (k>=117&&k<=140)||k==24||k==25||k==28||(k>=52&&k<=63)||k==69||k==70;};
 if(military(a)==military(b))return false;
 if(!military(a))std::swap(a,b);
 return !(a==24&&(b==26||b==27))&&!(a==52&&(b==161||b==160||b==141||b==143||b==151));
}
inline bool importWeiHundred(Record& r){
 if(r.magic!=0x53485534||!wei::applies(r.ruler)||r.version!=5||r.checksum!=digest(r))return false;
 for(int j=1;j<=N;j++)if(r.posts[j]){
   if(!previousWei(j)||r.posts[j]<0||r.posts[j]>6000)return false;
   for(int i=1;i<j;i++)if(r.posts[i]==r.posts[j]&&!oldWeiPair(i,j))return false;
 }
 return compactRecord(r);
}
inline bool upgradeV4(Record& r){
 if(r.version!=4||r.checksum!=digest(r))return false;
 const bool w=wei::applies(r.ruler);
 for(int j=1;j<=N;++j)if(r.posts[j]){
   if(r.posts[j]<0||r.posts[j]>6000||(!w&&j>=24&&j<=27))return false;
   for(int i=1;i<j;++i)if(r.posts[i]==r.posts[j]&&!(w?oldWeiPair(i,j):compatibleV4(false,i,j)))return false;
 }
 return compactRecord(r);
}
inline bool uniqueLegacy(const Record& r){
 for(int i=1;i<=N;i++)if(r.posts[i])for(int j=1;j<i;j++)if(r.posts[i]==r.posts[j])return false;
 return true;
}
// Six retired legacy offices have no successor. Never silently promote their occupants.
inline bool finishLegacy(Record& r){
 if(!uniqueLegacy(r))return false;
 for(int k=1;k<=N;++k){
   if(r.posts[k]<0||r.posts[k]>6000)return false;
   if(isShu(r.ruler)&&retiredV3(k))r.posts[k]=0;
 }
 return compactRecord(r);
}
inline bool upgradeV3(Record& r){
 if(r.version!=3||r.checksum!=digest(r))return false;
 return finishLegacy(r);
}
// Version 1 stores a 28-byte header, 78 entries and an FNV-1a checksum.
constexpr DWORD oldPayload=340,oldBytes=344;
static_assert(offsetof(Record,posts)==28&&sizeof(Record)==680);
inline bool decodeLegacy(const unsigned char* bytes,Record& r){
 unsigned a=2166136261u,stored=0;
 memcpy(&stored,bytes+oldPayload,sizeof(stored));
 for(unsigned i=0;i<oldPayload;i++)a=(a^bytes[i])*16777619u;
 if(stored!=a)return false;
 Record tmp{};memcpy(&tmp,bytes,oldPayload);
 if(tmp.version!=1)return false;
 if(!finishLegacy(tmp))return false;
 r=tmp;return true;
}
// v2 stores entries 0..160. v3 keeps all of them and adds the commander's adviser.
constexpr DWORD v2Bytes=676;
inline bool decodeV2(const unsigned char* bytes,Record& r){
 unsigned a=2166136261u,stored=0;
 memcpy(&stored,bytes+v2Bytes-4,4);
 for(unsigned i=0;i<v2Bytes-4;++i)a=(a^bytes[i])*16777619u;
 if(stored!=a)return false;
 Record tmp{};memcpy(&tmp,bytes,v2Bytes-4);
 if(tmp.version!=2)return false;
 if(!finishLegacy(tmp))return false;
 r=tmp;return true;
}
inline Record snapshot(const Book& b){
 Record v{};v.ruler=b.ruler;v.date=b.date;v.cities=b.cities;v.floor=b.floor;v.declared=b.crown;v.posts[0]=b.head;
 for(int i=1;i<=N;++i)v.posts[i]=b.office[i].who;
 v.checksum=digest(v);return v;
}
// Older records may contain a now-ineligible dual appointment. Keep the military post.
// Validate the original record before conversion and leave the source slot untouched.
inline bool conflictingHanStaff(const Record& r,int s){
 const int w=nation(r.ruler);
 if(!aide(w,s)||!r.posts[s]||!commander(w,r.posts[0]))return false;
 for(int k:troops(w).seats)if(k&&r.posts[k]==r.posts[s])return conflicts(w,r.posts[0],k);
 return false;
}
inline bool restore(Book& b,const Record& rec,int* released=nullptr){
 if(released)*released=0;
 if(!b.ok||!intact(rec)||!supported(b.ruler)||nation(rec.ruler)!=b.realm())return false;
 for(auto&m:b.men)m.extra=m.old=0;
 for(int i=1;i<=N;i++){
   b.office[i].who=0;
   if(rec.posts[i])for(auto&m:b.men)if(m.id==rec.posts[i]&&m.id!=b.ruler){
      if(conflictingHanStaff(rec,i)){if(released)++*released;break;}
      if(!b.attach(m,i))return false;break;
   }
 }
 b.head=rec.posts[0]&&b.office[rec.posts[0]].who?rec.posts[0]:0;
 b.floor=std::max(rec.floor,b.initial);b.crown=rec.declared||b.floor==4;b.unlock();b.sortList();return true;
}
inline S summary(const Record& r){
 int n=0,held=0,removed=0;for(int i=1;i<=N;++i)if(r.posts[i]){
   if(conflictingHanStaff(r,i)){++removed;continue;}
   const int tier=std::max(r.floor,titles::level(r.cities,r.declared!=0));const int w=nation(r.ruler);
   auto need=[&](int k){return w==3?han::posts[k].tier:w==2?wu::posts[k].tier:w==1?wei::posts[k].tier:gates[k];};
   if(need(i)>tier||(aide(w,i)&&(!r.posts[0]||need(r.posts[0])>tier)))++held;else ++n;
 }
 return (nation(r.ruler)==3?L"한 #"+std::to_wstring(r.ruler):S(courtRulerName(r.ruler)))+L"  "+std::to_wstring(r.date/10000)+L"년 "+std::to_wstring((r.date/100)%100)+L"월  ·  "+titles::title[std::max(r.floor,titles::level(r.cities,r.declared!=0))]+L"  ·  임명 "+std::to_wstring(n)+L"석"+(held?L"  ·  보류 "+std::to_wstring(held):S())+(removed?L"  ·  속관 "+std::to_wstring(removed)+L"석 해임 예정":S());
}
