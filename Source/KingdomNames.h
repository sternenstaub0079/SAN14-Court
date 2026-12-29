#pragma once
// The CE kingdom table is indexed by ID. Distinct entries may share a Korean name.
// Descriptors distinguish those records without adding text to the native name.
namespace kingdoms {
constexpr int count=48,grant=9,rowAction=500,nextAction=550;
struct Label { const wchar_t* name; const wchar_t* hint; };
constexpr Label list[]={
 {L"",L""},
 {L"위",L"조씨 · 연주와 기주"},{L"오",L"강동"},{L"촉",L"익주"},{L"진",L"사마씨 · 화북"},
 {L"중",L"원술"},{L"황건",L"장각"},{L"한",L"고조 유방의 한"},{L"하",L"하 왕조"},
 {L"상",L"탕왕"},{L"주",L"무왕"},{L"진",L"시황제의 진"},{L"신",L"왕망의 신"},
 {L"연",L"유주와 기주"},{L"조",L"병주와 기주"},{L"제",L"청주와 서주"},{L"기",L"청주"},
 {L"노",L"연주와 서주"},{L"조",L"연주 북부"},{L"설",L"서주 중부"},{L"서",L"서주 남부"},
 {L"송",L"예주"},{L"진",L"예주 서부"},{L"소",L"사례"},{L"한",L"전국시대의 한"},
 {L"위",L"사례 북부"},{L"정",L"사례 남부"},{L"허",L"예주 서부"},{L"우",L"사례 서부"},
 {L"양",L"사례 서북부"},{L"량",L"량주"},{L"채",L"회남"},{L"당",L"형주 북동부"},
 {L"등",L"형주 북부"},{L"신",L"형주 북부"},{L"수",L"형주 북동부"},{L"초",L"형주와 양주"},
 {L"월",L"양주 남부"},{L"오환",L"유주 북부"},{L"선비",L"병주와 유주"},{L"강",L"옹주와 량주"},
 {L"산월",L"양주"},{L"남만",L"익주 남부"},{L"도적",L"도적 세력"},{L"제국",L"은하제국"},
 {L"동맹",L"자유행성동맹"},{L"양산",L"송강"},{L"원",L"쿠빌라이"},{L"명",L"주원장"}
};
static_assert(sizeof(list)/sizeof(*list)==count+1);
constexpr bool known(int id){return id>=1&&id<=count;}
constexpr unsigned long long bit(int id){return known(id)?1ull<<id:0;}
// Reserve the three CE IDs, never the Korean spelling. ID 25 is a distinct 위.
constexpr auto dynasties=bit(1)|bit(2)|bit(3);
constexpr const wchar_t* exclusive(int id){
 return id==1?L"조위 전용":id==2?L"동오 전용":id==3?L"촉한 전용":L"";
}
static_assert((dynasties&bit(25))==0);
constexpr bool action(int event){return event==1||event==grant;}
struct Choices{
 int id=0;
 unsigned long long busy=0,available=0;
 bool allows(int n)const{return known(n)&&!id&&(available&bit(n))&&!(busy&bit(n));}
};
constexpr unsigned long long full=(1ull<<(count+1))-2;
inline S label(int id){return known(id)?S(list[id].name)+L"  ·  "+list[id].hint:L"미지정";}
constexpr RectI row(int id){return {169+139*((id-1)%8),173+66*((id-1)/8),130,59};}
constexpr RectI close{485,649,213,53},next{722,649,233,53};
}
