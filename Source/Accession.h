#pragma once
// Plain value snapshot for a ceremony. Never hand game addresses to the renderer.
namespace accession {
constexpr int mode=7,advance=573;
constexpr RectI next{599,644,242,57};
constexpr int reference[]={54,52,58,217};
constexpr const wchar_t* title[]={L"한황제 즉위",L"위제 즉위",L"오제 즉위",L"황제 자칭"};
struct Scene {
 int realm=0,force=0,ruler=0,date=0,country=0,step=0;
 bool ai=false,detached=false;
 int envoyId=0,home=0;
 wchar_t king[20]{},city[8]{},envoy[21]{};
 int id()const{return reference[realm];}
 bool valid()const{return realm>=0&&realm<4&&force>0&&ruler>0&&date>0&&king[0]&&(kingdoms::known(country)||(!ai&&!country));}
};
inline Scene make(const Book& b,bool ai){
 Scene e{};e.realm=b.realm();e.force=b.force;e.ruler=b.ruler;e.date=b.date;e.country=b.country.id;e.ai=ai;
 wcsncpy_s(e.king,b.king.c_str(),_TRUNCATE);wcsncpy_s(e.city,b.homeName.c_str(),_TRUNCATE);
 e.home=b.homeId;
 // Active members of this force only, independently of whether they hold office.
 const Man* best=nullptr;
 auto priority=[&](const Man& m){
   if(!e.realm&&m.id==440)return 2;
   return m.id==b.advisor?1:0;
 };
 for(const auto& m:b.men){
   if(!m.eligible||m.id<=0||m.id>6000||m.id==b.ruler||m.name.empty())continue;
   if(!best||priority(m)>priority(*best)||(priority(m)==priority(*best)&&
       (m.stats[2]>best->stats[2]||(m.stats[2]==best->stats[2]&&m.id<best->id))))best=&m;
 }
 if(best){e.envoyId=best->id;wcsncpy_s(e.envoy,best->name.c_str(),_TRUNCATE);}
 return e;
}
}
