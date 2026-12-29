#pragma once
// The strategy thread only publishes maxima, never writes a frame-by-frame log.
namespace courtTiming {
static LONG64 frequency(){
 static const LONG64 value=[](){LARGE_INTEGER f{};QueryPerformanceFrequency(&f);return f.QuadPart?f.QuadPart:10000000LL;}();
 return value;
}
static double ms(LONG64 d){return 1000.*double(d)/frequency();}
static volatile LONG64 maxGap{},maxTick{};
static volatile LONG gaps{};
static LONG64 lastStrategy{},limit{};
static void beginStrategy(LONG64 t){
 lastStrategy=t;limit=t+6*frequency();
 InterlockedExchange64(&maxGap,0);InterlockedExchange64(&maxTick,0);InterlockedExchange(&gaps,0);
}
static LONG64 enterStrategy(){
 if(!limit)return 0;
 const auto t=perfTick();
 const LONG64 delta=t-lastStrategy;
 if(delta>LONG64(readTime(&maxGap)))InterlockedExchange64(&maxGap,delta);
 if(delta>frequency()/20)InterlockedIncrement(&gaps);
 lastStrategy=t;
 if(t>=limit)limit=0;
 return t;
}
static void afterStrategy(LONG64 start){
 if(!start)return;
 const auto work=perfTick()-start;
 if(work>LONG64(readTime(&maxTick)))InterlockedExchange64(&maxTick,work);
}
struct Opening {
 LONG64 start{},lastUI{},maxUI{},firstDraw{},firstScale{},firstSend{},worst{},maxDraw{},maxSend{},dispatch{};
 int frames{},over16{},over8{},worstTab=-1,worstMode=-1,worstSeq{};
 LONG64 peakDraw{},peakScale{},peakSend{};
 bool worstFull=false,prepared=false;
 bool live()const{return start!=0;}
 void begin(){
    *this={};start=lastUI=perfTick();
    const auto roster=LONG64(readTime(&rosterReady));
    if(roster&&start>=roster)dispatch=start-roster;
 }
 void frame(LONG64 t0,LONG64 t1,LONG64 t2,LONG64 t3,bool full=false,bool parked=false){
    if(!live())return;
    if(!frames){prepared=parked;firstDraw=t1-t0;firstScale=t2-t1;firstSend=t3-t2;}
    else{
       if(t3-t0>worst){
          worst=t3-t0;peakDraw=t1-t0;peakScale=t2-t1;peakSend=t3-t2;
          worstTab=state.b.ok&&state.group>=0&&state.group<state.viewCount()?state.tab():-1;worstMode=state.mode;worstFull=full;worstSeq=frames+1;
       }
       if(t3-t0>frequency()/120)++over8;
       maxDraw=std::max(maxDraw,t1-t0);maxSend=std::max(maxSend,t3-t2);
       if(t3-t0>frequency()/60)++over16;
    }
    ++frames;
 }
 void poll(bool close){
    if(!live())return;
    const auto t=perfTick();
    maxUI=std::max(maxUI,t-lastUI);lastUI=t;
    if(!close&&t-start<6*frequency())return;
    char line[448]{};
    std::snprintf(line,sizeof line,"court-first6 elapsed_ms=%.0f frames=%d dispatch_ms=%.1f first_draw_ms=%.1f first_scale_ms=%.1f first_send_ms=%.1f later_max_ms=%.1f later_draw_ms=%.1f later_send_ms=%.1f over16=%d ui_gap_ms=%.1f menu_gap_ms=%.1f menu_over50=%ld tick_ms=%.1f",
      ms(t-start),frames,ms(dispatch),ms(firstDraw),ms(firstScale),ms(firstSend),ms(worst),ms(maxDraw),ms(maxSend),over16,ms(maxUI),ms(readTime(&maxGap)),readInt(&gaps),ms(readTime(&maxTick)));
    start=0;note(line);
    char detail[236]{};
    std::snprintf(detail,sizeof detail,"court-peak over8=%d frame=%d tab=%d mode=%d full=%d draw_ms=%.2f scale_ms=%.2f send_ms=%.2f first_cached=%d",
       over8,worstSeq,worstTab,worstMode,int(worstFull),ms(peakDraw),ms(peakScale),ms(peakSend),int(prepared));
    note(detail);
 }
};
static Opening screen;
}
