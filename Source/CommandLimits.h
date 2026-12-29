#pragma once
// Base command, before native modifiers. See the reference sheet for equivalents.
namespace commandLimit {
#ifdef PREVIEW
inline volatile LONG online=1;
#else
inline volatile LONG online=0;
#endif
// Index 1 is the highest grade. These values never depend on accession.
constexpr int militaryCaps[]={0,20000,18000,17000,15000,14000,12000,11000,10000,9000,8000};
constexpr int civilCaps[]   ={0,20000,10000, 9000, 9000, 8000, 8000, 7000, 7000,6000,6000};
constexpr int gradeFor(int w,int k){
 return listed(w,k)?(w==3?han::posts[k].grade:w==2?wu::posts[k].grade:w?precedence::weiBand(k):precedence::shuRanks.grade[k]):0;
}
constexpr int defaultCap(int w,int k){
 const int g=gradeFor(w,k);
 return g>=1&&g<=10?(martial(w,k)?militaryCaps:civilCaps)[g]:0;
}
constexpr bool coverage(int w){
 int total=0,army=0;
 for(int k=1;k<=N;k++)if(listed(w,k)){total++;army+=martial(w,k);if(defaultCap(w,k)<6000||defaultCap(w,k)>20000)return false;}
 return total==100&&army==(w==2?52:48);
}
static_assert(coverage(0)&&coverage(1)&&coverage(2)&&coverage(3));
// Loaded once, before any worker or hook is registered. Never read INI on a game tick.
struct Caps {
 int value[2][11]{};
 Caps(){for(int g=1;g<=10;++g){value[0][g]=civilCaps[g];value[1][g]=militaryCaps[g];}}
};
inline Caps caps;
inline int loadCaps(const wchar_t* path){
 Caps next;int bad=0;
 for(int type=0;type<2;++type)for(int g=1;g<=10;++g){
    wchar_t key[16]{},buf[32]{};
    swprintf_s(key,L"Rank%d",g);
    DWORD n=GetPrivateProfileStringW(type?L"Military":L"Civil",key,L"",buf,32,path);
    if(!n)continue;
    int x=0;
    if(n<=5)for(DWORD i=0;i<n;++i){
       if(buf[i]<L'0'||buf[i]>L'9'){x=0;break;}
       x=x*10+int(buf[i]-L'0');
    }
    if(x>=1000&&x<=30000)next.value[type][g]=x;else ++bad;
 }
 caps=next;return bad;
}
inline int bySeat(int w,int k){
 int g=gradeFor(w,k);
 return g>=1&&g<=10?caps.value[martial(w,k)?1:0][g]:0;
}
inline int seatLimit(const Book& b,int k){
 return !listed(b.realm(),k)||b.suspended(k)?0:bySeat(b.realm(),k);
}
// Higher precedence wins even if the other seat has a higher cap.
// For equal precedence keep the larger cap, independent of appointment order.
inline int governs(const Book& b,int a,int c){
 if(!seatLimit(b,a))a=0;
 if(!seatLimit(b,c))c=0;
 int left=precedence::level(b,a),right=precedence::level(b,c);
 if(left==right)return seatLimit(b,c)>seatLimit(b,a)?c:a;
 return right>left?c:a;
}
inline int combined(const Book& b,int a,int c){
 return seatLimit(b,governs(b,a,c));
}
constexpr int monthlyPay(int grade){return grade>=1&&grade<=10?220-20*grade:10;}
inline int salary(const Book& b,int a,int c){
 // Vacant service has a single stipend. The HQ chief is the same army seat.
 const int first=seatLimit(b,a)?gradeFor(b.realm(),a):0;
 const int second=c!=a&&seatLimit(b,c)?gradeFor(b.realm(),c):0;
 if(!first||!second)return monthlyPay(first?first:second);
 return monthlyPay(first)+monthlyPay(second);
}
static_assert(monthlyPay(1)==200&&monthlyPay(10)==20&&monthlyPay(0)==10);
inline int currentCap(const Book& b,const Man& p){return combined(b,p.old,p.extra);}
inline S description(int n){
 if(!InterlockedCompareExchange(&online,0,0))return L"원작 지휘 유지";
 return n?L"기본 지휘 "+digits(n)+L"명":S(L"무관직 기준");
}
}
