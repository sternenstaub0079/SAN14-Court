#pragma once
namespace court {
struct Promotion {
 int ruler=0,before=0,after=0,cities=0;
 bool general=false;
 bool valid()const{return (general?(ruler>=1&&ruler<=6000&&nation(ruler)==3&&after<=3):supported(ruler))&&before>=0&&before<after&&after<=4;}
 S sentence()const{
   if(!valid())return {};
   S name=general?L"군주":courtRulerName(ruler);
   const wchar_t lastSyllable=ruler==943?name[1]:name.back();
   name+=(lastSyllable-0xAC00)%28==0?L"가 ":L"이 ";
   if(after==4)return name+L"황제로 즉위했습니다.";
   if(before)name+=S(titles::title[before])+L"에서 ";
   name+=titles::title[after];
   return name+((after==2||after==3)?L"으로 승작했습니다.":L"로 승작했습니다.");
 }
};
constexpr int bannerW=716,bannerH=132;
static void drawPromotion(Graphics& g,const Promotion& e){
 if(!e.valid())return;
 Paint p(g);
 const bool isWei=wei::applies(e.ruler);
 const wchar_t* seal[]={L"",L"侯",L"公",L"王",L"帝"};
 p.sheet({0,0,bannerW,bannerH});
 p.rect({1,1,bannerW-3,bannerH-3},gold,2);p.rect({7,7,bannerW-15,bannerH-15},0xFF8B7855);
 if(nation(e.ruler)==3)p.grad({28,23,86,86},0xFF895099,0xFF472355);else if(wu::applies(e.ruler))p.grad({28,23,86,86},0xFF9B372B,0xFF57251B);else if(isWei)p.grad({28,23,86,86},0xFFBDDBF1,0xFF8AACCE);else if(e.general)p.grad({28,23,86,86},0xFF715833,0xFF47321A);else p.shuBanner({28,23,86,86});
 p.rect({28,23,86,86},gold);p.rect({33,28,76,76},0xFFC2A46E);
 p.txt(seal[e.after],28,18,86,91,52,isWei?ink:sealLetter,1,false,true);
 p.txt(e.after==4?L"즉  위":L"승  작",139,18,92,36,21,gold,0,true);
 p.line(228,36,478,36,edge);p.gem(230,36,4,gold);p.gem(477,36,4,gold);
 p.txt(S(nation(e.ruler)==3?L"한":e.general?L"아군":wu::applies(e.ruler)?L"동오":isWei?L"위":L"촉한")+L"    ·    도시 "+std::to_wstring(e.cities)+L"곳",484,18,201,36,17,sub,2,true);
 p.txt(e.sentence(),137,56,555,54,26,white,0,true);
}
}
