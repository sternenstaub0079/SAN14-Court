#pragma once
#include <string>
#include <cstring>
#include <cstdlib>
// Runs only after ModInit, never in DllMain. No exception filters, process
// patches, extra game callbacks, save-file writes or network requests.
namespace courtDiag {
using Text=std::wstring;
enum Level{Info,Warning,Error,Urgent};
struct Rule{const char* tag;const wchar_t* code;Level level;const wchar_t *area,*reason,*advice;};
static constexpr auto linkHint=L"게임 및 통합패치 버전을 확인하세요. 다른 모드와의 충돌 여부는 미확인입니다.";
static constexpr auto dataHint=L"게임 진행이 멈춘 상태에서 다시 열어 보세요. 반복되면 진단 내용을 복사해 주세요.";
static constexpr auto writeHint=L"저장 공간과 SAN14Mods 폴더의 쓰기 권한을 확인하세요. 원본 기록은 보존하세요.";
static constexpr Rule rules[]={
{"core-abi-error",L"C01",Error,L"관제 시작",L"통합패치가 제공한 게임 정보 또는 API 규격이 맞지 않아 초기화를 중단했습니다.",linkHint},
{"worker-error",L"C02",Error,L"관제 시작",L"Windows에서 관제 실행 스레드를 만들지 못했습니다.",L"진행을 저장하고 게임을 재시작하세요."},
{"layout-not-loaded",L"C03",Error,L"임명창",L"Layout 모듈이 로드되지 않아 관제창을 연결할 수 없습니다.",linkHint},
{"layout-init-error",L"C04",Error,L"임명창",L"Layout 초기화 또는 필수 함수 확인에 실패했습니다.",linkHint},
{"layout-abi-error",L"C05",Error,L"임명창",L"Layout 버전이나 함수 목록이 관제 모드와 맞지 않습니다.",linkHint},
{"menu-owner-unrecognized",L"C06",Error,L"임명 메뉴",L"예상한 메뉴 함수와 달라 기존 연결을 유지했습니다.",linkHint},
{"r43-talent-timeout-original-menu-retained",L"C07",Error,L"임명 메뉴",L"통합패치 인재 메뉴 연결 대기 시간이 지났습니다. 기존 메뉴를 유지합니다.",L"R43 인재 메뉴 모듈 설정과 시작 로그를 확인하세요."},
{"menu-route-unavailable",L"C08",Error,L"임명 메뉴",L"Layout이 관제 메뉴 등록을 수락하지 않았습니다.",linkHint},
{"r43-menu-route-not-confirmed",L"C09",Error,L"임명 메뉴",L"등록 이후 관제 메뉴 연결 상태가 예상과 다릅니다.",linkHint},
{"person-title-unknown-owner",L"C10",Warning,L"무장 상세",L"관직명 표시 함수에 지원하지 않는 연결이 있어 교체를 보류했습니다.",linkHint},
{"person-title-profile-mismatch",L"C11",Warning,L"무장 상세",L"관직명 표시 구조가 예상과 다릅니다.",linkHint},
{"person-title-original-retained",L"C12",Warning,L"무장 상세",L"모드 관직명을 연결하지 못해 기존 표시가 남습니다.",linkHint},
{"list-title-profile-mismatch",L"C13",Warning,L"무장일람",L"관직 열의 구조 또는 표시 함수가 예상과 달라 연결을 보류했습니다.",linkHint},
{"list-title-original-retained",L"C14",Warning,L"무장일람",L"관직 열에 기존 표시가 남을 수 있습니다.",linkHint},
{"list-sort-unavailable",L"C15",Warning,L"무장일람",L"관직 열 정렬 연결을 사용할 수 없어 위계순이 다를 수 있습니다.",linkHint},
{"list-sort-original-retained",L"C15",Warning,L"무장일람",L"위계 정렬이 연결되지 않아 기존 정렬을 유지합니다.",linkHint},
{"directory-stock",L"C16",Warning,L"관직일람",L"관직 조회 화면이 연결되지 않았습니다.",linkHint},
{"directory-unavailable",L"C17",Warning,L"관직일람",L"관제 조회에 필요한 정보를 받지 못했습니다.",dataHint},
{"rank-access-original",L"R01",Warning,L"작위 명령",L"작위에 따른 명령 개방 연동에 실패했습니다.",linkHint},
{"rank-hud-stock",L"R02",Warning,L"작위 표시",L"게임 상단 작위 표시에 원작 명칭이 남을 수 있습니다.",linkHint},
{"marquis-label-original",L"R03",Warning,L"후 명칭",L"후 명칭 연동에 실패했습니다.",linkHint},
{"rank-filter-original",L"R04",Warning,L"작위일람",L"다섯 작위 표시를 연결하지 못했습니다.",linkHint},
{"invalid-thresholds-defaults-used",L"R05",Warning,L"승작 조건",L"잘못된 도시 수 설정 때문에 기본값 3·6·10을 사용합니다.",L"Rules.ini의 후·공·왕 도시 수를 오름차순으로 설정하세요."},
{"loyalty-unsupported",L"B01",Warning,L"충성",L"임면에 따른 충성도 조정 연결을 확인할 수 없습니다.",linkHint},
{"command-base-original-retained",L"B02",Warning,L"지휘 상한",L"모드 병력 상한을 연결하지 못했습니다.",linkHint},
{"bureau-effects-unavailable",L"B03",Warning,L"관부 효과",L"관부 능력치 연동이 정상적으로 등록되지 않았습니다.",linkHint},
{"bureau-limit-stock",L"B04",Warning,L"관부 효과",L"관부 효과의 상한 조정 연동에 실패했습니다.",linkHint},
{"office-priority-incomplete",L"B05",Warning,L"무장 우선순위",L"일부 후보가 관직 위계순으로 정렬되지 않을 수 있습니다.",linkHint},
{"payroll-stock",L"B06",Warning,L"봉록",L"봉록 연동이 실패해 겸직 합산 등 모드 지급액이 반영되지 않을 수 있습니다.",linkHint},
{"council-orders-stock",L"B07",Warning,L"명령서",L"삼공구경의 추가 명령서를 연결하지 못했습니다.",linkHint},
{"wei-intel-stock",L"B08",Warning,L"조위 중서성",L"군정 획득량 증가를 연결하지 못했습니다.",linkHint},

{"wu-defense-profile-mismatch",L"B10",Warning,L"부대 방어",L"방어 계산 구조가 예상과 다릅니다.",linkHint},
{"wu-defense-group-b-rejected",L"B10",Warning,L"부대 방어",L"통합패치가 두 번째 방어 계산 등록을 거부했습니다.",linkHint},
{"wu-defense-unavailable",L"B10",Warning,L"부대 방어",L"관부 방어 보너스 연동에 실패했습니다.",linkHint},
{"wu-recovery-unavailable",L"B11",Warning,L"동오 승상부",L"부상 회복 확률을 연결하지 못했습니다.",linkHint},
{"secretariat-policy-stock",L"B12",Warning,L"상서대",L"시정 코스트 증가를 연결하지 못했습니다.",linkHint},
{"han-absence-stock",L"B13",Warning,L"담당관 부재",L"개발 및 치안 감점 완화를 연결하지 못했습니다.",linkHint},
{"command-attack-stock",L"B16",Warning,L"야전 지휘",L"공격 연동 실패로 개부 공방 보정을 중지합니다.",linkHint},
{"shu-march-stock",L"B15",Warning,L"촉한 승상부",L"기동력 계산을 연결하지 못해 기존 이동 규칙을 유지합니다.",linkHint},
{"secretariat-food-stock",L"B14",Warning,L"상서대",L"출진 부대 병량 절감을 연결하지 못했습니다.",linkHint},
{"court-record-invalid",L"D01",Warning,L"관제 기록",L"기록 형식·크기·내용 또는 소속 관제가 일치하지 않아 읽기를 거부했습니다.",L"해당 기록을 덮어쓰지 말고 이전 관제 기록을 확인하세요."},
{"court-record-access",L"D02",Warning,L"관제 기록",L"기록 파일을 열 수 없습니다. 권한 또는 다른 프로그램의 파일 사용 여부를 확인하세요.",writeHint},
{"court-store-failed",L"D03",Error,L"관제 저장",L"기록 저장 또는 변경 적용이 완료되지 않아 요청을 취소했습니다.",writeHint},
{"loyalty-prepare-rejected",L"D04",Warning,L"임면",L"충성도 계산을 확인하지 못해 인사를 취소했습니다.",dataHint},
{"loyalty-revert-failed",L"D05",Urgent,L"충성 복구",L"인사 취소 후 일부 충성도를 되돌리지 못했습니다.",L"현재 저장을 덮어쓰기 전에 무장 충성을 확인하고 필요하면 이전 저장을 불러오세요."},
{"kingdom-revert-failed",L"D08",Urgent,L"국호 복구",L"변경 취소 중 이전 국호를 되돌리지 못했습니다.",L"저장하기 전에 세력 국호와 도시별 금을 확인하세요."},
{"kingdom-choice-stale",L"R09",Warning,L"국호 선택",L"선택한 국호나 세력 상태가 변경되어 진행을 취소했습니다.",L"관제창을 다시 열어 사용 가능한 국호를 선택하세요."},
{"crown-refund-failed",L"D06",Urgent,L"칭제 비용",L"칭제 취소 후 도시 금액 복구가 끝나지 않았습니다.",L"현재 저장을 덮어쓰기 전에 도시별 잔액을 확인하세요. 재결제하지 마세요."},
{"ai-courts",L"A01",Warning,L"AI 관제",L"이번 인사 처리에서 제외된 AI 세력이 있습니다.",L"다음 인사 시점에도 반복되는지 확인하세요."},
{"ai-courts-sample-failed",L"A02",Warning,L"AI 관제",L"AI 인사 자료를 수집하지 못했습니다.",dataHint},
{"scenario-staff-invalid",L"A03",Warning,L"시나리오 인사",L"자동임명 결과와 인원 검증이 일치하지 않습니다.",dataHint},
{"scenario-roster-unavailable",L"A04",Warning,L"시나리오 인사",L"초기 임명용 명부를 확보하지 못했습니다.",dataHint},
{"roster-read-error",L"A05",Error,L"무장 명부",L"무장 정보를 읽는 중 예외가 발생했습니다.",dataHint},
{"shu-session-error",L"A06",Error,L"게임 정보",L"현재 세력과 게임 상태를 읽는 중 예외가 발생했습니다.",dataHint},
{"officer-id-mismatch",L"A07",Warning,L"무장 명부",L"명부와 무장 번호가 일치하지 않습니다.",dataHint},
{"ruler-mismatch",L"A08",Warning,L"군주 정보",L"세력과 군주 번호가 일치하지 않습니다.",dataHint},
{"city-or-name-unavailable",L"A09",Warning,L"세력 정보",L"보유 도시 또는 군주 이름을 확인하지 못했습니다.",dataHint},
{"renderer-error",L"U01",Error,L"화면 초기화",L"관제 화면 그리기 초기화에 실패했습니다.",dataHint},
{"event-create-failed",L"U02",Error,L"화면 초기화",L"화면 동기화에 필요한 Windows 이벤트를 만들지 못했습니다.",dataHint},
{"child-create-failed",L"U03",Error,L"관제창",L"관제창을 만들 수 없습니다.",dataHint},
{"resize-failed",L"U04",Warning,L"관제창",L"화면 크기를 맞추지 못했습니다.",dataHint},
{"frame-failed",L"U05",Warning,L"관제창",L"관제 화면을 그리거나 표시하지 못했습니다.",dataHint},
{"ui-timeout",L"U06",Warning,L"관제창",L"화면 응답이 지연돼 관제창 요청을 중단했습니다.",dataHint},
{"missing-roster",L"U07",Warning,L"관제창",L"관제창이 현재 명부를 받지 못했습니다.",dataHint},
{"person-title-draw-error",L"U08",Warning,L"무장 상세",L"변경된 관직명을 그리는 중 오류가 발생했습니다.",dataHint},
{"promotion-paint-failed",L"U09",Warning,L"승작 알림",L"승작 안내 화면 표시가 실패했습니다.",dataHint},
{"court-open",L"P01",Warning,L"관제창 열기",L"창이 표시되기까지 450ms를 넘겼습니다.",L"최초 1회인지 확인하세요. 이 측정만으로 지연 원인을 특정할 수 없습니다."},
{"court-first6",L"P02",Warning,L"초기 화면",L"첫 화면 처리 중 긴 작업이 측정됐습니다.",L"입력 대기 간격을 제외한 측정입니다. 반복되면 진단 내용을 복사해 주세요."},
{"rank-list-original",L"R06",Warning,L"작위일람",L"다섯 작위의 일람 표시 연결이 확인되지 않았습니다.",linkHint},
{"marquis-column-original",L"R07",Warning,L"작위 열",L"목록에서 기존 작위 명칭이 남을 수 있습니다.",linkHint},
{"native-rank-pass-through",L"R08",Warning,L"승작 이벤트",L"원작 이벤트 제어 연결을 확인하지 못했습니다.",linkHint},
{"no-active-game-window",L"U10",Warning,L"관제창 열기",L"대기 시간 내에 활성 게임 창을 찾지 못했습니다.",L"게임 창으로 돌아와 임면 메뉴를 다시 여세요."},
{"han-development-log-unavailable",L"D07",Warning,L"내정 변화 기록",L"한 관제의 내정 변화 기록 파일을 사용할 수 없습니다.",writeHint},
{"caught-Bridge",L"E01",Error,L"관제 메뉴 읽기",L"처리 중 Windows 예외를 감지했습니다. 해당 계산이나 표시가 누락될 수 있습니다.",dataHint},
{"caught-CourtTreasury",L"E02",Error,L"칭제 비용 정산",L"처리 중 Windows 예외를 감지했습니다. 해당 계산이나 표시가 누락될 수 있습니다.",dataHint},
{"caught-BureauBridge",L"E03",Error,L"관부 능력치 적용",L"처리 중 Windows 예외를 감지했습니다. 해당 계산이나 표시가 누락될 수 있습니다.",dataHint},
{"caught-CityRanks",L"E04",Error,L"도시 수와 작위 갱신",L"처리 중 Windows 예외를 감지했습니다. 해당 계산이나 표시가 누락될 수 있습니다.",dataHint},
{"caught-CommandBridge",L"E05",Error,L"병력 상한 조회",L"처리 중 Windows 예외를 감지했습니다. 해당 계산이나 표시가 누락될 수 있습니다.",dataHint},
{"caught-CourtIncome",L"E06",Error,L"명령서·군정 획득량 계산",L"처리 중 Windows 예외를 감지했습니다. 해당 계산이나 표시가 누락될 수 있습니다.",dataHint},
{"caught-CourtPriority",L"E07",Error,L"후보 위계 비교",L"처리 중 Windows 예외를 감지했습니다. 해당 계산이나 표시가 누락될 수 있습니다.",dataHint},
{"caught-HanAbsence",L"E08",Error,L"담당관 부재 감점 계산",L"처리 중 Windows 예외를 감지했습니다. 해당 계산이나 표시가 누락될 수 있습니다.",dataHint},
{"caught-Secretariat",L"E09",Error,L"상서대 효과 계산",L"처리 중 Windows 예외를 감지했습니다. 해당 계산이나 표시가 누락될 수 있습니다.",dataHint},
{"caught-WuEffects",L"E10",Error,L"공격·부상 회복 계산",L"처리 중 Windows 예외를 감지했습니다. 해당 계산이나 표시가 누락될 수 있습니다.",dataHint},
{"caught-WuDefense",L"E11",Error,L"부대 방어 계산",L"처리 중 Windows 예외를 감지했습니다. 해당 계산이나 표시가 누락될 수 있습니다.",dataHint},
{"caught-Loyalty",L"E12",Error,L"임면 충성도 확인",L"처리 중 Windows 예외를 감지했습니다. 해당 계산이나 표시가 누락될 수 있습니다.",dataHint},
{"caught-LoyaltyPreview",L"E13",Error,L"충성도 미리보기",L"처리 중 Windows 예외를 감지했습니다. 해당 계산이나 표시가 누락될 수 있습니다.",dataHint},
{"caught-RankAccess",L"E14",Error,L"작위별 명령 확인",L"처리 중 Windows 예외를 감지했습니다. 해당 계산이나 표시가 누락될 수 있습니다.",dataHint},
{"caught-RankHud",L"E15",Error,L"현재 작위 표시",L"처리 중 Windows 예외를 감지했습니다. 해당 계산이나 표시가 누락될 수 있습니다.",dataHint},
{"caught-RankList",L"E16",Error,L"작위일람 표시",L"처리 중 Windows 예외를 감지했습니다. 해당 계산이나 표시가 누락될 수 있습니다.",dataHint},
{"caught-RankLabel",L"E17",Error,L"후 명칭 표시",L"처리 중 Windows 예외를 감지했습니다. 해당 계산이나 표시가 누락될 수 있습니다.",dataHint},
{"caught-RankScenes",L"E18",Error,L"승작 이벤트 확인",L"처리 중 Windows 예외를 감지했습니다. 해당 계산이나 표시가 누락될 수 있습니다.",dataHint},
{"caught-ForceCourts",L"E19",Error,L"무장별 관직 조회",L"처리 중 Windows 예외를 감지했습니다. 해당 계산이나 표시가 누락될 수 있습니다.",dataHint},
{"caught-Runtime",L"E20",Error,L"도시 정보 읽기",L"처리 중 Windows 예외를 감지했습니다. 해당 계산이나 표시가 누락될 수 있습니다.",dataHint},
{"caught-PersonTitle",L"E21",Error,L"무장 상세 조회",L"처리 중 Windows 예외를 감지했습니다. 해당 계산이나 표시가 누락될 수 있습니다.",dataHint},
{"previous-error",L"X01",Error,L"직전 실행",L"R43 예외 기록 뒤에 정상 종료 기록이 없습니다.",L"표시된 모듈은 예외 발생 위치입니다. 원인은 확정할 수 없습니다. SAN14_CrashLog.log를 확인하세요."},
{"previous-incomplete",L"X02",Warning,L"직전 실행",L"R43에 정상 종료 기록이 없습니다. 강제 종료·충돌 여부는 미확인입니다.",L"직접 강제 종료했다면 이 알림을 무시해도 됩니다."},
{"ai-courts-capture-error",L"A10",Error,L"AI 관제",L"AI 세력 명부를 읽는 중 예외가 발생했습니다.",dataHint},
{"court-surface-hidden",L"C20",Warning,L"관제창 표시",L"창이 보이지 않거나 게임 화면과 위치가 달라 닫았습니다.",L"테두리 없는 창으로 전환한 뒤 다시 열어 주세요."},
{"court-shot-error",L"C21",Warning,L"화면 저장",L"관제창 PNG를 저장하지 못했습니다.",L"SAN14Mods/Screenshots 폴더의 쓰기 권한과 여유 공간을 확인하세요."},
{"court-dx-fallback",L"C22",Warning,L"전체화면 표시",L"게임 화면에 관제창을 추가로 그리지 못해 기존 창 방식을 유지했습니다.",L"보이지 않으면 Esc로 닫고 테두리 없는 창을 사용하세요. Diagnostics.cmd 결과를 알려 주세요."},
{"court-dx-timeout",L"C23",Warning,L"전체화면 출력",L"관제창을 연 뒤 게임 출력 대상이 확인되지 않았습니다.",L"창이 보이지 않으면 Esc로 닫고 테두리 없는 창을 사용하세요."},
{"r43-fog-timeout",L"C24",Error,L"안개 연동",L"전장의 안개 시작 또는 전략 화면 연결이 확인되지 않아 기존 메뉴를 유지했습니다.",L"Diagnostics.cmd 결과와 SAN14_FogStartup43.log, SAN14_FogLoader6.log를 함께 확인하세요."},
{"r43-fog-core-skipped",L"C25",Warning,L"안개 연동",L"이번 실행에서 전장의 안개가 적용을 건너뛰었습니다.",L"SAN14_FogStartup43.log의 CORE31 또는 SKIPPED 줄을 확인하세요."},
{"r43-video-unconfirmed",L"C26",Warning,L"전법 영상",L"안개와 2D 조형이 함께 작동 중이나 컷인 영상의 그래픽 장치를 분리하지 못했습니다.",L"Diagnostics.cmd 결과를 확인하세요. 턴 진행 중 종료되면 컷인 설정의 HardwareDecode=0으로 비교할 수 있습니다."},
{"r43-video-protection",L"C27",Error,L"전법 영상",L"영상 연결을 확인하는 동안 메모리 속성 복구에 실패했습니다.",L"게임을 종료하고 Diagnostics.cmd 결과를 알려 주세요."},
{"diagnosis-worker-error",L"C19",Warning,L"진단",L"별도 진단 창을 준비할 수 없습니다.",L"게임 종료 후 배포본의 Diagnostics.cmd로 보고서를 확인하세요."}
};
constexpr size_t countRules=sizeof(rules)/sizeof(*rules);
struct Issue{const Rule* rule;SYSTEMTIME stamp;wchar_t detail[196];};
static Issue events[countRules]{};
static SRWLOCK guard=SRWLOCK_INIT;
static size_t used=0;
static volatile LONG enabled=0,manual=0;
static HANDLE wakeup=nullptr;
static Text output,crash;
static const wchar_t* status=L"직전 실행 기록 확인 전";
static void record(const Rule& rule,const wchar_t* detail=L""){
 if(!InterlockedCompareExchange(&enabled,0,0))return;
 bool added=false;
 AcquireSRWLockExclusive(&guard);
 size_t i=0;while(i<used&&wcscmp(events[i].rule->code,rule.code))++i;
 if(i==used&&used<countRules){
   Issue& e=events[used++];e.rule=&rule;GetLocalTime(&e.stamp);
   wcsncpy_s(e.detail,detail,_TRUNCATE);added=true;
 }
 ReleaseSRWLockExclusive(&guard);
 if(added&&wakeup)SetEvent(wakeup);
}
static double value(const char* msg,const char* key){
 auto at=strstr(msg,key);return at?std::strtod(at+strlen(key),nullptr):0;
}
static void observe(const char* msg,const wchar_t* detail=L""){
 if(!InterlockedCompareExchange(&enabled,0,0)||!msg||!*msg)return;
 const auto n=strcspn(msg," \r\n\t");
 for(auto& r:rules){
   if(*r.tag!=*msg||strncmp(msg,r.tag,n)||r.tag[n])continue;
   wchar_t metric[164]{};
   if(!strcmp(r.tag,"court-open")){
      double t=value(msg," total_ms=");if(!(t>450))return;
      swprintf_s(metric,L"화면 표시까지 %.1f ms",t);
   }else if(!strcmp(r.tag,"court-first6")){
      double a=value(msg," first_draw_ms="),b=value(msg," later_max_ms="),c=value(msg," tick_ms=");
      if(!(a>300||b>120||c>100))return;
      swprintf_s(metric,L"첫 그리기 %.1f ms · 이후 최대 %.1f ms · 갱신 %.1f ms",a,b,c);
   }else if(!strcmp(r.tag,"ai-courts")){
      double skip=value(msg," skipped=");if(!(skip>0))return;
      swprintf_s(metric,L"제외 %.0f세력",skip);
   }
   record(r,*metric?metric:detail);return;
 }
}

static void caught(const char* tag,DWORD error){
 if(!InterlockedCompareExchange(&enabled,0,0))return;
 wchar_t line[96]{};
 swprintf_s(line,L"Windows 예외 0x%08lX  ·  %s",error,
   error==EXCEPTION_ACCESS_VIOLATION?L"메모리 접근 위반":error==EXCEPTION_INT_DIVIDE_BY_ZERO?L"정수를 0으로 나눔":L"원인 미확정");
 observe(tag,line);
}
static void badSlot(int slot,int nation){
 if(!InterlockedCompareExchange(&enabled,0,0))return;
 const wchar_t* realm=nation==0?L"촉한":nation==1?L"조위":nation==2?L"동오":L"한";
 wchar_t line[80]{};swprintf_s(line,L"%s  ·  기록 번호 %d",realm,slot);
 observe("court-record-invalid",line);
}
}
