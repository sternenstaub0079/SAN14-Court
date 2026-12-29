#pragma once
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <objidl.h>
#include <gdiplus.h>
#include <cmath>
#include <cstddef>
#include <algorithm>
#include <string>
#include <vector>
#include <memory>
#include <cstdint>
#include <list>
#include <map>
#include <tuple>
#pragma comment(lib,"gdiplus.lib")
#pragma comment(lib,"user32.lib")
#pragma comment(lib,"gdi32.lib")
namespace court {
using namespace Gdiplus;
using S=std::wstring;
using C=unsigned;
constexpr int W=1440,H=810;
struct RectI{ int x,y,w,h;
 bool has(int px,int py)const{return x<=px && y<=py && px<x+w && py<y+h;} };
#include "Seats.h"
#include "Layout.h"
#include "Ranks.h"
#include "Wei.h"
#include "Shu.h"
#include "Records.h"
constexpr C loyaltyUp=0xFF8AE8AA,loyaltyDown=0xFFFF9B89;
constexpr C ink=0xFF090806,white=ink,gold=0xFF725124,edge=0xFF89703E,
            sub=0xFF302B26,sea=ink,disabledInk=0xFF514F47;
// Native Korean CE at 1920x1080. Source shots and sampling points in 색상-기준.txt.
// The body is the recurring middle pixel of an unselected appointment row.
constexpr C officePaper=0xFFDBDECD, officeTop=0xFFD2DCD4,officeBottom=0xFFE3E2CE,
            officeRule=0xFF4E3C3C, shuFlagTop=0xFF193A03,shuFlag=0xFF225802,
            sealLetter=0xFFFFF9E6;
#include "TextCache.h"
#include "CourtFont.h"
struct Paint {
 Graphics &g;
 // Only the opaque inside of the chooser can be skipped. Keep a safety
 // margin around labels and shadows that can reach the visible rim.
 static constexpr RectI chooser{116,31,1208,748},chooserInner{129,44,1182,720};
 bool masked=false,dialogInk=false;
 bool hiddenByChooser(int x,int y,int w,int h)const{
    return masked&&x>=chooser.x+8&&y>=chooser.y+8&&
           x+w<=chooser.x+chooser.w-8&&y+h<=chooser.y+chooser.h-8;
 }
 FontFamily serif{L"Noto Serif KR"},batang{L"Batang"};
 FontFamily* sealFont=serif.IsAvailable()?&serif:&batang;
 FontFamily* bodyFont=typography::loaded?typography::loaded->family.get():sealFont;
 // All cached GDI+ objects die with this paint pass, before GDI+ shuts down.
 std::unique_ptr<Font> fonts[2][2][48]{};
 StringFormat formats[3];
 Paint(Graphics& x):g(x){
    for(int i=0;i<3;++i){
      auto& fmt=formats[i];
      fmt.SetAlignment(i==1?StringAlignmentCenter:i==2?StringAlignmentFar:StringAlignmentNear);
      fmt.SetLineAlignment(StringAlignmentCenter);fmt.SetFormatFlags(StringFormatFlagsNoWrap);
      fmt.SetTrimming(StringTrimmingEllipsisCharacter);
    }
    g.SetSmoothingMode(SmoothingModeAntiAlias); g.SetTextRenderingHint(TextRenderingHintAntiAlias);}
 void box(RectI r,C c){SolidBrush b{Color(c)};g.FillRectangle(&b,r.x,r.y,r.w,r.h);}
 void grad(RectI r,C c,C d,bool vertical=true){LinearGradientBrush b(Point(r.x,r.y),Point(r.x+(vertical?0:r.w),r.y+(vertical?r.h:0)),Color(c),Color(d));g.FillRectangle(&b,r.x,r.y,r.w,r.h);}
 void rect(RectI r,C c,int w=1){Pen p(Color(c),(REAL)w);g.DrawRectangle(&p,r.x,r.y,r.w,r.h);}
 void line(int x,int y,int X,int Y,C c,int w=1){Pen p(Color(c),(REAL)w);g.DrawLine(&p,x,y,X,Y);}
 void ring(int x,int y,int radius,C c,int w=1){Pen p(Color(c),(REAL)w);g.DrawEllipse(&p,x-radius,y-radius,radius*2,radius*2);}
 void gem(int x,int y,int a,C c){Point p[]={{x,y-a},{x+a,y},{x,y+a},{x-a,y}};SolidBrush b{Color(c)};g.FillPolygon(&b,p,4);}
 void txt(const S& t,int x,int y,int w,int h,int sz,C c=white,int center=0,bool bold=false,bool old=false){
    if(hiddenByChooser(x,y,w,h))return;
    // Gowun has no Hanja. Only the six ideographic seals use the existing serif family.
    const bool han=old&&t.size()==1&&t[0]>=0x4e00&&t[0]<=0x9fff;
    // Titles and values share ink. Hue is reserved for seals, rules and fills.
    const C print=dialogInk?(c==loyaltyUp||c==loyaltyDown?c:c==disabledInk?0xFF999C92:c==sub?0xFFD8D6C9:c==gold?0xFFFFDB96:0xFFF8F6E9):
        (c==disabledInk||c==sub||c==sealLetter?c:ink);
    if(!han){
       if(lettering::cache.print(g,bodyFont,t,{x,y,w,h},sz,print,center,false))return;
       bold=true;sz+=5;
    }
    FontFamily* fam=han?sealFont:bodyFont;
    std::unique_ptr<Font> transient;
    auto& font=sz>=0&&sz<48?fonts[han][bold][sz]:transient;
    if(!font)font=std::make_unique<Font>(fam,(REAL)sz,bold&&fam->IsStyleAvailable(FontStyleBold)?FontStyleBold:FontStyleRegular,UnitPixel);
    SolidBrush b{Color(print)}; auto& fmt=formats[center==1?1:center==2?2:0];
    g.DrawString(t.c_str(),-1,font.get(),RectF((REAL)x,(REAL)y,(REAL)w,(REAL)h),&fmt,&b);
 }
#include "CourtArt.h"
 void btn(RectI r,S label,bool over,bool primary=false,bool enabled=true,int sz=19) {
   lacquer(r,primary,over,enabled);
   txt(label,r.x,r.y-1,r.w,r.h,sz,!enabled?disabledInk:ink,1,true);
 }
 void insignia(int x,int y,C c,bool vacant) {
   ring(x,y,29,0xFF516362);ring(x,y,26,c);
   if(vacant){line(x-9,y,x+9,y,c,2);line(x,y-9,x,y+9,c,2);return;}
   line(x-15,y-9,x+15,y-9,c,2);rect({x-8,y-15,16,6},c);line(x-6,y-18,x+6,y-18,c);
   line(x-9,y-7,x-8,y+2,c,2);line(x+9,y-7,x+8,y+2,c,2);line(x-8,y+2,x,y+9,c,2);line(x,y+9,x+8,y+2,c,2);
   line(x-6,y+6,x-17,y+12,c,2);line(x+6,y+6,x+17,y+12,c,2);line(x-7,y+7,x+3,y+17,c);line(x+7,y+7,x-3,y+17,c);
 }
 void scenery(){
   box({0,0,W,H},officePaper);
   sheet({0,0,W,94});
   for(int s:{-1,1}){
     int x=s>0?0:W;
     for(int j=0;j<5;++j)scrollwork(x+s*(135*j-5),67-j%2*18,s,0x1B705942);
     for(int j=0;j<14;++j)scrollwork(x+s*(j%2?6:-70),190+43*j,s,0x20705942);
   }
   line(0,94,W,94,0xFF755A44);line(0,96,W,96,0xFFF4F1DC);rule(36,98,1404,0xFF856D48);
   line(44,165,1396,165,0xFF614B35);line(44,168,1396,168,0xCFFFEDD0);
   sheet({0,711,W,99});line(28,710,1412,710,0xFF806B54);
   rect({8,8,W-16,H-16},0xFF544035,2);rect({11,11,W-22,H-22},0xFF958259);
   corners({8,8,W-16,H-16},25,0xFF463327);
 }
#include "CourtStyle.h"
#include "Glass.h"
#include "AccessionPaint.h"
#include "ArmyPaint.h"
#include "ShuPaint.h"
};
inline void render(Bitmap& bitmap,const Model&m) {
 Graphics g(&bitmap); g.Clear(Color(0u)); Paint paint(g); paint.draw(m);
}
}

