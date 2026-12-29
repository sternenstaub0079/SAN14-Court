// Main court: premultiplied alpha, no captured game pixels.
 static constexpr C silk=0xFFF2D398, snow=0xFFFBFCF8, grey=0xFFD5D6CE, peach=0xFFEEBDA6;
 bool crimson=false,plum=false;
 static constexpr C hanLight=0xFFE2B8F1, hanTab=0xFF724480, hanFace=0xBA38293F,
                    hanHotTop=0xFF804D91, hanHotBase=0xFF4B2B5C;
 void selectCourtColor(const Book& b){plum=b.isHan();crimson=b.isWu();green=!b.realm();}
 C accent()const{return plum?hanLight:crimson?0xFFFFB299:green?0xFF9BDCAD:0xFF99D3FC;}
 C enamel()const{return plum?hanTab:crimson?0xFF883526:green?0xFF245C45:0xFF224F73;}
 void textAt(const S& s,int x,int y,int w,int sz,C color=snow,int align=0,bool strong=true){
    inscription(s,{x,y-(sz+10),w,2*(sz+10)},sz,color,0,strong,align);
 }
 void atBox(const S& s,RectI r,int sz,C c){textAt(s,r.x+2,r.y+r.h/2,r.w-4,sz,c,1);}
 // Measure the actual bold glyphs, not the number of Korean syllables.
 void detailCopy(const S& s){
    if(s.empty())return;
    static std::map<S,size_t> breaks;
    auto it=breaks.find(s);
    if(it==breaks.end()){
       auto width=[&](const S& part){
          GraphicsPath path;
          StringFormat fmt(StringFormat::GenericTypographic());
          RectF bounds{};
          if(path.AddString(part.c_str(),int(part.size()),bodyFont,FontStyleBold,17.f,PointF(),&fmt)!=Ok||path.GetBounds(&bounds)!=Ok)return 17.f*part.size();
          return bounds.Width;
       };
       size_t split=S::npos;
       if(width(s)>311.f){
          REAL best=1e6f;
          for(size_t j=1;j+1<s.size();++j)if(s[j]==L' '){
             const REAL a=width(s.substr(0,j)),b=width(s.substr(j+1));
             REAL cost=6.f*std::max(0.f,std::max(a,b)-311.f)+std::abs(a-b);
             if(s[j-1]==L'.'||s[j-1]==L',')cost-=85.f;
             if(a<b)cost+=9.f;
             if(cost<best){best=cost;split=j;}
          }
       }
       it=breaks.emplace(s,split).first;
    }
    const auto split=it->second;
    if(split==S::npos)textAt(s,1085,345,315,17,grey);
    else{
       textAt(s.substr(0,split),1085,334,315,17,grey);
       textAt(s.substr(split+1),1085,360,315,17,grey);
    }
 }
 void inkFrame(RectI r,bool on,bool locked=false){
   grad(r,on?(plum?hanHotTop:crimson?0xFF983E2B:green?0xFF23664F:0xFF295B80):locked?0xFF211F1C:0xFF211F1B,on?(plum?hanHotBase:crimson?0xFF592018:green?0xFF134533:0xFF163C5C):0xFF100E0D);
   C rim=on?0xFFFFD568:locked?0xFF625844:0xFFB59A5E;
   rect({r.x+1,r.y+1,r.w-3,r.h-3},rim,2);
   rect({r.x+5,r.y+5,r.w-11,r.h-11},on?0xFFB6A360:0xFF665939);
   for(int x:{r.x+5,r.x+r.w-11})for(int y:{r.y+5,r.y+r.h-11})rect({x,y,5,5},rim);
 }
 void glassBase(bool wide=false){
    if(typography::shuSheet){
       g.Clear(Color(0xFF171814));Bitmap photo(W,H,W*4,PixelFormat32bppPARGB,typography::shuSheet);
       g.DrawImage(&photo,0,0,W,H);line(38,89,1403,89,0xFF957B48);line(38,697,1403,697,0xFF957B48);return;
    }
    g.Clear(Color(0xE6101211u)); // round(255 * .90)
    box({1,1,W-2,88},0x30080B0A);box({1,89,W-2,69},0x500D100F);
    if(!wide)box({1051,158,388,540},0x75090B09);
    box({1,698,W-2,111},0x510C100F);
    for(int y:{89,158,698})line(1,y,W-1,y,y==89?0x2EF2DFB2:0x54F2DFB2);
    if(!wide)line(1051,158,1051,698,0x48F2DFB2);
    rect({1,1,W-2,H-2},0xFFBBA578);corners({7,7,W-14,H-14},20,0xFFCFB780);
 }
 void glassTop(const Model& m){
    const auto& b=m.b;int h=m.mode?-1:m.hover;
    selectCourtColor(b);seal(40,14,!green,crimson,plum);
    textAt(b.isHan()?L"한 중앙관제":crimson?L"동오 중앙관제":green?L"촉한 중앙관제":L"조위 중앙관제",119,45,236,31,0xFFFAEDCC);
    line(365,31,365,60,0x7CE9CF98);
    if(b.ok){
       if(m.canBrowse()){
          const bool on=m.forceMenu||h==ForceMenu;
          box(forceButton,on?enamel():0x65221F18);
          rect(forceButton,on?accent():0xABBBA578);
          textAt(b.tier?titles::title[b.tier]:L"없음",384,45,50,19,silk,1);
          textAt(b.king,437,45,98,b.king.size()>4?16:21,snow,1);
          const int y=m.forceMenu?48:42;
          line(542,y,549,90-y,0xFFDEBF7D,2);line(549,90-y,556,y,0xFFDEBF7D,2);
       }else{
       const bool king=m.canName();const int shift=king&&b.tier==4?12:0;
       if(king&&m.rankVisible()){
          box({378,20,60+shift,50},0x2EC19B4F);rect({378,20,60+shift,50},0x89E2C080);
       }
       textAt(b.tier?titles::title[b.tier]:L"없음",king?386:388,45,king?31+shift:55,20,m.rankVisible()?silk:0xFFF2D595);
       if(king){
          int a=m.rankPinned?48:42,z=m.rankPinned?42:48;
          line(416+shift,a,422+shift,z,0xFFDEBF7D,2);line(422+shift,z,428+shift,a,0xFFDEBF7D,2);
       }
       const S shownName=kingdoms::known(b.country.id)?S(kingdoms::list[b.country.id].name)+L"  "+b.king:b.king;
       textAt(shownName,445+shift,45,130-shift,shownName.size()>4?17:22);
       }
    }else textAt(L"명부 확인 필요",389,45,184,20,peach);
    glassButtons(m);
 }
 void glassButtons(const Model& m){
    const auto& b=m.b;int h=m.mode?-1:m.hover;
    if(m.shuUI()&&!b.readOnly){
       const int ids[]={Automatic,ReleaseTab,ReleaseAll,Records,Back};
       const wchar_t* words[]={L"자동임명",L"관부해임",L"전체해임",L"기록",L"닫기"};
       const bool able[]={b.ok&&!m.mode&&!m.wait&&!m.pending(),!m.mode&&m.canReleaseTab(),!m.mode&&m.canReleaseAll(),b.ok&&!m.wait,!m.wait};
       for(int i=0;i<5;++i){
          auto r=m.inkButton(i);bool hot=able[i]&&h==ids[i];
          box(r,hot?(i==1||i==2?0xFF673326:enamel()):0xEA15130F);
          rect(r,hot?silk:0xFF87734D);
          atBox(words[i],r,17,!able[i]?0xFF958F80:i==0?silk:snow);
       }
       S tip=h==Automatic?(m.tab()==5?(b.hasHead()?L"개부 공석 · 무관직자만":L"개부 장군 선택"):L"통합 배치 · 개부 및 겸직 유지"):
        h==ReleaseTab?departmentName(b,m.tab())+S(L"만 해임"):h==ReleaseAll?S(L"모든 관부 해임"):S();
       if(!tip.empty())textAt(tip,582,45,305,16,silk,1);
       else textAt(L"도시 "+std::to_wstring(b.cities)+L"    관직 개방 "+std::to_wstring(b.capacity())+L" / "+std::to_wstring(b.total()),582,45,305,17,grey,1);
       return;
    }
    const RectI bar{automatic.x,automatic.y,back.x+back.w-automatic.x,automatic.h};
    box(bar,0x30271F14);
    auto action=[&](RectI r,int id,const wchar_t* name,bool enabled,C tint){
       const bool focus=enabled&&h==id;
       if(focus)box(r,id==ReleaseAll||id==ReleaseTab?0x75A44D32:0x58A18B54);
       atBox(name,r,18,!enabled?0xFF99968C:focus?snow:tint);
    };
    if(b.readOnly){
       if(m.canBrowse())textAt(m.selectedForce?L"AI 세력":L"내 세력",600,45,133,18,grey,1);
       textAt(L"관직일람",790,45,137,23,silk,2);
       textAt(L"조회 전용",946,45,113,18,grey);
       textAt(L"재임  "+std::to_wstring(b.filled())+L" / "+std::to_wstring(b.total()),1074,45,182,19,snow,2);
       line(back.x,31,back.x,59,0x51E1C88D);
       action(back,Back,L"닫기",true,grey);rect(bar,0x65CCB782);return;
    }
    action(automatic,Automatic,L"선택관부 자동임명",b.ok&&!m.mode&&!m.wait&&!m.pending(),silk);
    action(releaseTabBtn,ReleaseTab,L"선택관부 전체해임",!m.mode&&m.canReleaseTab(),snow);
    action(releaseBtn,ReleaseAll,L"모든관부 전체해임",!m.mode&&m.canReleaseAll(),peach);
    action(recordsBtn,Records,L"관제기록",b.ok&&!m.wait,grey);
    action(back,Back,L"닫기",!m.wait,grey);
    for(int x:{releaseTabBtn.x,releaseBtn.x,recordsBtn.x,back.x})
       line(x,31,x,59,x==recordsBtn.x?0x88E1C88D:0x51E1C88D);
    rect(bar,0x65CCB782);
 }
 void tabsRow(const Model& m){
    const auto& b=m.b;selectCourtColor(b);
    for(int pos=0;pos<m.tabCount();pos++){
       const auto r=m.navRect(pos);const int i=m.nav(pos);
       const bool on=i==m.tab(),locked=!i&&!b.firstTabVisible();
       if(m.shuUI()){
          RectI v{r.x+4,100,r.w-9,51};
          bool lit=on||(!m.mode&&m.hover==Tab+i);
          inkFrame(v,lit,locked);
          atBox(departmentName(b,i),v,21,lit?silk:locked?grey:snow);continue;
       }
       if(on){
         grad({r.x+8,90,r.w-16,67},enamel()&0xFFFFFF,(enamel()&0xFFFFFF)|0xD0000000);
         box({r.x+8,155,r.w-16,3},accent());
       }else if(!m.mode&&m.hover==Tab+i)box({r.x+8,91,r.w-16,66},0x20F2DFB2);
       S title=departmentName(b,i);
       atBox(title,r,on?24:22,locked?0xFFA29F91:on?snow:0xFFDEDBCD);
    }
 }
 void glassCard(const Model& m,int i){
    const auto r=m.cardRect(i);if(!r.w||hiddenByChooser(r.x,r.y,r.w,r.h))return;
    const auto& b=m.b;const int k=m.views()[m.group].seats[i];
    const auto& slot=b.office[k];const auto* p=b.get(slot.who);
    const bool locked=!slot.open&&!p,on=!m.headDetail()&&i==(m.mode?m.index:m.detailIndex());
    if(m.shuUI())inkFrame(r,on,locked);
    else if(on){
       grad(r,plum?hanHotTop:crimson?0xFF923B29:green?0xFF23664F:0xFF295B80,plum?hanHotBase:crimson?0xFF5D221A:green?0xFF134533:0xFF163C5C);
       rect(r,0xFFF1D396,2);
    }else{
       box(r,locked?0x2D0B0E0E:plum?hanFace:crimson?0xBA3D2925:(m.tab()==0||m.tab()==2)?(p?0xA00B0E0E:0x480B0E0E):green?0xB51D2C26:0xB51C2834);
       rect(r,locked?0x19EADDBE:p?0x40EADDBE:0x2EEADDBE);
    }
    if(!m.shuUI()&&m.upperCourt()&&i>=headquarters::skip(1,b.realm())){
       int inset=crimson?20:34,cy=r.y+r.h/2;
       textAt(b.title(k),r.x+inset,cy,r.w-2*inset-97,20,silk);
       textAt(p?p->name:locked?L"왕 필요":L"공석",r.x+r.w-inset-97,cy,97,p?21:17,p?snow:grey,2);
       if(p&&p->extra)textAt(L"겸",r.x+r.w-22,cy,21,12,silk,1);
       return;
    }
    if(!m.shuUI()&&crimson&&!on&&!locked&&((m.upperCourt()&&i<3)||((m.tab()==0||m.tab()==2)&&!i))){
       grad(r,0xFF58342C,0xFF35241F);rect(r,0x80937E5C);
    }
    if(!m.shuUI()&&b.isHan()&&m.tab()==1){
       if(!on&&i>=2&&m.isChief(i)){
          grad(r,0xFF50335C,0xFF32213E);
          rect(r,0x979B7CAA);
          line(r.x+1,r.y,r.x+r.w-1,r.y,0xC3D2AB71);
       }
       const int cy=r.y+r.h/2;
       textAt(b.title(k),r.x+12,cy,r.w-137,19,on?0xFFFFE4A7:silk,1);
       S who=p?p->name:locked?S(L"황제 필요"):S(L"공석");
       textAt(who,r.x+r.w-115,cy,108,p?20:16,p?snow:grey,1);
       if(p&&p->extra)textAt(L"겸",r.x+r.w-29,cy,24,13,0xFFF2CE85,1);
       return;
    }
    const int delta=r.h>=77?15:r.h>=65?14:13;
    const int y=r.y+r.h/2+delta;
    textAt(b.title(k),r.x+4,r.y+r.h/2-delta,r.w-8,on?20:19,on?0xFFFFE4A7:locked?0xFFC6C6BD:silk,1);
    const S name=p?p->name:!b.ok?L"확인 불가":locked&&aide(b.realm(),k)&&b.tier>=2?S(L"개부 필요"):locked?S(titles::title[b.need(k)])+L" 필요":L"공석";
    const bool held=p&&b.suspended(k);
    textAt(name,r.x+26,y,r.w-52,p?(r.h>=80?22:18):17,p?snow:0xFFC5C7B9,1);
    if(p&&p->extra)textAt(L"겸",r.x+r.w-39,y,31,16,0xFFF2CE85,1);
    if(held)textAt(L"보류",r.x+4,y,35,13,peach,1);
 }
#include "ShuRosterPaint.h"
 void glassArmy(const Model& m,int old){
    const int pg=m.armyPage(m.index),base=m.pageStart(pg),end=m.pageStart(pg+1),total=m.count();
    if(old==-2){
       auto band=[&](int tier,int first,int n,int y){
          int count=0;for(int j=first;j<first+n;j++)count+=m.b.office[m.views()[m.group].seats[j]].who!=0;
          const bool open=m.b.tier>=tier;
          RectI tag{47,y-17,101,34};box(tag,open?enamel():0xFF635F54);atBox(titles::title[tier],tag,17,snow);
          textAt(std::to_wstring(n)+L"직",166,y,62,18);
          line(235,y,752,y,0x38F2DFB2);
          S info=open?L"재임 "+std::to_wstring(count)+L"   ·   공석 "+std::to_wstring(n-count):S(titles::title[tier])+L"부터 임명 가능";
          textAt(info,762,y,228,17,grey,2);
       };
       if(!pg&&m.b.isWu()){
          band(3,0,12,188);band(2,12,8,474);
       }else if(!pg){band(3,0,8,192);band(2,8,8,448);}
       else if(pg==1)band(1,base,16,192);
       else{band(1,base,8,192);band(0,base+8,8,448);}
       box({1016,220,7,444},0x88565140);box({1016,220+148*pg,7,148},accent());
       textAt(std::to_wstring(base+1)+L" – "+std::to_wstring(end)+L" / "+std::to_wstring(total)+L"직",398,681,276,16,grey,1);
       int n=0;for(int i=0;i<total;i++)n+=m.b.office[m.views()[m.group].seats[i]].open;
       textAt(L"군부 개방 "+std::to_wstring(n)+L" / "+std::to_wstring(total),747,681,253,16,silk,2);
    }
    for(int j=base;j<end;j++)if(old==-2||old==Post+j||m.hover==Post+j||j==m.index)glassCard(m,j);
 }
 void glassStatus(const Model& m){
    const auto& b=m.b;const int t=m.tab(),n=m.count();const bool split=m.splitWei();
    const auto& list=m.views()[m.group];int count=0,opened=0,need=4;
    for(int j=0;j<n;++j){int k=list.seats[j];count+=b.office[k].who!=0;opened+=b.office[k].open;need=std::min(need,b.need(k));}
    if(m.shuUI()){
      auto team=headquarters::collect(b,t);
      auto total=headquarters::capacity(t,b.realm());
      S title=t==2&&!crimson?L"통합 충원  ":t==5?L"개부  ":L"충원  ";
      textAt(title+std::to_wstring(team.count)+L" / "+std::to_wstring(total),46,190,190,18,snow);
      if(crimson&&(t==0||t==2)){
        auto v=headquarters::council(b);bool active=v.chief&&v.secret==8;
        textAt(L"통합 "+std::to_wstring(v.n)+L" / 21",264,190,170,18,silk);
        textAt(L"운영 "+commandStaff::percent(v.eff),457,190,180,18,silk);
        textAt(active?L"승상부·상서대 연동":!v.chief?L"승상 공석":L"상서대 결원  ·  연동 중단",674,190,341,18,active?snow:0xFFFFAB81,2);
      }
      if(t==0&&green&&!b.locked()){
        auto eff=headquarters::makeMarch(b).view();
        textAt(L"운영 "+commandStaff::percent(eff.home)+L"    통합 "+commandStaff::percent(eff.united),264,190,442,17,silk);
      }
      if(m.upperCourt()){rule(62,304,1014,0xFFA58F64);rule(62,592,1014,0xFFA58F64);}
      if(green&&t==2){textAt(L"궁중 · 감찰",828,281,189,18,silk,1);}
      if(t==5){
         auto r=hanLeader;auto lead=b.hasHead()?b.get(b.office[b.head].who):nullptr;
         inkFrame(r,true);
         textAt(lead?b.hanName():S(b.readOnly?L"개부 전":L"개부할 장군 선택"),r.x,r.y+22,r.w,20,silk,1);
         textAt(lead?lead->name+(b.readOnly?L"":L"   ·   변경"):S(b.tier<2?L"공부터 개부 가능":L"군부 장군"),r.x,r.y+53,r.w,18,snow,1);
      }
      if(b.isHan()&&t==1){
         for(int j=1;j<n;++j){
            if(m.isChief(j))continue;
            const auto above=m.cardRect(j-1),below=m.cardRect(j);
            int x=below.x+below.w/2;
            if(above.x+above.w/2==x&&above.y+above.h<below.y)
               box({x-1,above.y+above.h,2,below.y-above.y-above.h},0xFFC7AB72);
         }
      }
      if(t==1||t==3)return;
      int end=m.secretariat()?10:split?(b.isWei()?(t==2?10:8):11):n;
      if(split){
        textAt(m.divisionAt(end),799,213,211,18,silk,1);
        for(int j=end;j<n-1;++j){auto z=m.cardRect(j);int cx=z.x+z.w/2;
          line(cx,z.y+z.h,cx,m.cardRect(j+1).y,0xFFA28C68);}
      }
      for(int a=0;a<end;){
        auto first=m.cardRect(a);int l=a+1;
        while(l<end&&m.cardRect(l).y==first.y)++l;
        if(a||t==5){
          auto prev=a?m.cardRect(a-1):hanLeader;
          int mid=split?(b.isWei()?402:423):m.secretariat()?409:crimson?526:538;
          auto cx=[&](int i){auto z=m.cardRect(i);return z.x+z.w/2;};
          int y=(prev.y+prev.h+first.y)/2;
          const C wire=0xFFA28C68;
          line(mid,prev.y+prev.h-1,mid,y,wire);
          line(cx(a),y,cx(l-1),y,wire);
          for(int k=a;k<l;k++)line(cx(k),y,cx(k),first.y,wire);
          if((l-a)%2==0&&l<end)line(mid,y,mid,first.y+first.h,wire);
        }
        a=l;
      }
      return;
    }
    if((b.isHan()&&t==1)||t==5){
       const bool general=t==5;
       const auto team=headquarters::collect(b,t);
       const int total=headquarters::capacity(t,b.realm());
       textAt(general?L"충원":L"삼공부 충원",44,195,124,17,grey);
       textAt(std::to_wstring(team.count)+L" / "+std::to_wstring(total),general?105:175,195,104,19);
       textAt(std::to_wstring(team.count*100/total)+L"%",general?211:274,195,78,18,accent());
       S effect=!general&&!opened?L"황제부터 임명 가능  ·  태부와 대사마는 효과 제외":
           general&&!b.hasHead()?(b.tier<2?L"공부터 개부 가능":b.readOnly?L"개부한 장군이 없습니다":L"아래에서 개부할 장군을 선택하십시오"):headquarters::caption(b,t);
       textAt(effect,325,195,695,17,silk,2);
       const C wire=0x99C2B79B;
       if(!general){
          // The three columns are grouped by their chiefs, without wires under translucent cards.
          return;
       }
       const auto chief=b.hasHead()?b.get(b.office[b.head].who):nullptr;
       const RectI r=hanLeader;
       grad(r,plum?0xFF694177:crimson?0xFF923B29:green?0xFF23664F:0xFF295B80,plum?0xFF392441:crimson?0xFF5D221A:green?0xFF134533:0xFF163C5C);rect(r,0xFFE7BE7D,2);
       textAt(chief?b.hanName()+L"부":S(b.readOnly?L"개부 전":L"개부할 장군 선택"),r.x,r.y+22,r.w,21,silk,1);
       textAt(chief?chief->name+(b.readOnly?L"":L"   ·   변경"):S(b.readOnly?L"공 이상에서 개부 가능":L"군부에서 임명한 장군"),r.x,r.y+54,r.w,18,snow,1);
       if(!b.isHan())return;
       int bottom=r.y+r.h;
       for(int i:{0,3,5,6}){
          const auto first=m.cardRect(i);
          const int n=i==0?3:i==3?2:i==5?1:4,y=(bottom+first.y)/2;
          line(538,bottom,538,y,wire);
          auto x=[&](int j){auto a=m.cardRect(j);return a.x+a.w/2;};
          if(n>1)line(x(i),y,x(i+n-1),y,wire);
          for(int j=i;j<i+n;j++)line(x(j),y,x(j),first.y,wire);
          bottom=first.y+first.h;
          if(n==2)line(538,y,538,bottom,wire);
       }
       return;
    }
    if(m.upperCourt()){
       const int off=headquarters::skip(1,b.realm());
       const int cy=(m.cardRect(off).y+m.cardRect(0).y+m.cardRect(0).h)/2;
       const auto team=headquarters::collect(b,1);
       textAt(b.isWei()?L"삼공부":L"상공",46,188,160,20,silk);
       textAt(b.tier<4?L"황제부터 임명 가능":L"충원율 제외",727,188,278,17,grey,2);
       textAt(L"구경",46,cy,70,20,silk);
       textAt(std::to_wstring(team.count)+L" / 11",129,cy,101,19);
       textAt(std::to_wstring(team.count*100/11)+L"%",239,cy,86,18,accent());
       line(322,cy,705,cy,0x38F2DFB2);
       textAt(b.tier>=3?headquarters::caption(b,1):S(L"왕부터 임명 가능"),715,cy,290,18,silk,2);
       return;
    }
    const bool side=split||m.secretariat();
    const int col=b.isWei()?(t==2?10:8):b.isHan()?11:10;
    if(side){
       textAt(m.section(),44,195,90,20,silk);
       const int divider=m.secretariat()?810:764;
       line(divider,184,divider,660,0x44F2DFB2);
       textAt(m.secretariat()?L"궁중 · 감찰":m.divisionAt(col),divider+15,195,214,20,silk,1);
       if(split)for(int j=col;j<n-1;j++){
          RectI r=m.cardRect(j);int cx=r.x+r.w/2;line(cx,r.y+r.h,cx,m.cardRect(j+1).y,0x99C2B79B);
       }
    }
    int left=side?144:44;
    textAt(side?L"통합 충원":L"충원",left,195,side?80:58,17,grey);
    int q=left+(side?85:66);
    textAt(std::to_wstring(count)+L" / "+std::to_wstring(n),q,195,97,19);
    const int pct=(1000*count+n/2)/n;
    textAt(std::to_wstring(pct/10)+(pct%10?L"."+std::to_wstring(pct%10):S())+L"%",q+92,195,75,18,accent());
    S effect;
    if(!opened)effect=S(titles::title[need])+L"부터 임명 가능";
    else effect=headquarters::caption(b,t);
    textAt(effect,side?398:325,195,side?(m.secretariat()?405:351):700,side?15:17,silk,2);
    if(m.secretariat()){
       auto top=m.cardRect(0);line(461,top.y+top.h,461,m.cardRect(1).y,0xA8C2B79B);
    }
 }
 void glassInfo(const Model& m){
    const auto& b=m.b;const int j=m.detailIndex(),k=m.detailSeat(),t=m.tab();
    const bool head=m.headDetail();
    const int parent=head?0:m.superiorAt(j);const auto& slot=b.office[k];const auto& role=roleOf(b,k);
    const Man* p=b.get(slot.who);
    bool proposal=!m.mode&&m.pending()&&k==m.seat();
    if(proposal)p=m.req.to?b.get(m.req.person):nullptr;
    const int other=!p?0:proposal?p->other(m.req.from):p->other(k);
    const int grade=commandLimit::gradeFor(b.realm(),k);
    S kind=martial(b.realm(),k)?L"무관":L"문관";
    if(!m.military())kind+=(head||m.isChief(j))?L" 장관":parent?L" 속관":L" 관원";
    textAt(kind+L"  ·  "+std::to_wstring(grade)+L"위계",1085,202,175,17,grey);
    if(proposal||!slot.open)textAt(proposal?L"변경 예정":p?L"보류":L"미개방",1260,202,140,16,peach,2);
    textAt(b.title(k),1085,251,315,32,silk);
    textAt(p?p->name:slot.open?L"공석":L"미개방",1085,302,other?112:315,25,p?snow:grey);
    if(other)textAt(L"겸 "+b.title(other),1200,303,201,18,grey,2);
    const S description=b.isHan()?b.hanWork(k):b.isWu()?wu::posts[k].work:green?job(k,t):wei::posts[k].work;
    detailCopy(description);
    line(1085,383,1400,383,0x48F2DFB2);
    const int base=commandLimit::bySeat(b.realm(),k);
    const int cap=other?commandLimit::combined(b,k,other):base;
    bool online=b.preview||InterlockedCompareExchange(&commandLimit::online,0,0);
    textAt(other?L"겸직 지휘 상한":slot.open?L"기본 지휘":L"개방 시 지휘",1085,423,145,18,silk);
    textAt(!online?S(L"원작 지휘 유지"):cap?digits(cap)+L"명":S(L"무관직 기준"),1230,422,170,online&&cap?26:18,snow,2);
    textAt(other&&online?L"기본 지휘 "+digits(base):L"기본 봉록",1085,458,154,16,grey);
    const int monthly=other?commandLimit::salary(b,k,other):commandLimit::monthlyPay(grade);
    textAt((other?L"합산 월 금 ":L"월 금 ")+digits(monthly),1238,458,162,17,silk,2);
    auto pair=[&](int row,S name,S value){
       int y=507+47*row;
       textAt(name,1085,y,95,18,grey);textAt(value,1180,y,220,19,row==3&&p?accent():snow,2);
    };
    pair(0,L"필요 작위",titles::title[b.need(k)]);
    pair(1,(m.upperCourt()||m.separateAt(j))?L"소속":L"상관",(m.upperCourt()||m.separateAt(j))?S(m.divisionAt(j)):head||m.isChief(j)?S(L"군주"):parent?b.title(parent):m.splitWei()&&t==0&&j>=2&&j<8?S(L"중서감 · 중서령"):S(L"—"));
    int stat=int(std::max_element(role.w,role.w+5)-role.w);
    const wchar_t* dutyLabel=L"직능 적성";
    if(t==0&&(green||b.isWu())&&!m.isChief(j)){
       int ref=green?k:headquarters::wuRef(k);
       dutyLabel=ref==16?L"군무 · 겸직 권장":ref==26?L"군사 전략":ref==17?L"군사 참모":ref==27?L"행정·참모":L"행정";
    }
    if(t==5&&!head&&commandStaff::fullDual(b,k))dutyLabel=L"군무 · 겸직 권장";
    pair(2,dutyLabel,!martial(b.realm(),k)?civilWeights(b,k):S(role.title)+L" · "+columnText[LeadCol+stat]+L" "+std::to_wstring(role.w[stat])+L"%");
    pair(3,L"적합도",p&&p->measured()?points(fitOf(b,k,*p))+L"점":S(L"—"));
 }
 void glassFooter(const Model& m,int draftCount=0){
   const auto& b=m.b;const bool pending=m.mode!=1&&m.pending();
   const int h=m.mode?-1:m.hover;
   if(m.shuUI()&&!m.shuList()&&!pending&&!m.mode&&!m.wait&&m.note.empty()&&!b.readOnly){
     const int t=m.tab();
     const S effect=t==0&&b.locked()?L"황제부터 승상부 개방":t==5&&!b.hasHead()?L"개부할 장군을 선택하십시오":headquarters::caption(b,t);
     textAt(effect,45,750,990,18,silk);
   }else{
   textAt(L"도시",45,753,52,18,grey);textAt(std::to_wstring(b.cities),103,753,76,21);
   line(182,741,182,765,0x60F2DFB2);
   textAt(L"관직 개방",219,753,102,18,grey);
   textAt(std::to_wstring(draftCount?draftCount:b.capacity())+L" / "+std::to_wstring(draftCount?draftCount:b.total()),324,753,124,21);
   }
   if(!m.mode&&!m.shuUI()){
     bool hot=h==Diagnostics&&!m.wait;
     box(diagButton,hot?0xFF614034:0x70211E19);
     rect(diagButton,hot?accent():0xC7DBB197,hot?2:1);
     atBox(L"진단",diagButton,18,hot?snow:peach);
   }
   if(b.readOnly){
      textAt(b.info.empty()?L"관직에 마우스를 올리면 직무와 봉록을 확인할 수 있습니다":b.info,558,753,812,18,grey,2);
      return;
   }
   S message=m.mode==1?S():m.note;
   if(pending){
      auto p=b.get(m.req.person);
      if(p)message=p->name+L"   ·   "+(m.req.to?b.combined(p->other(m.req.from),m.req.to)+(m.req.incumbent?L" 교체 예정":L" 임명 예정"):b.title(m.req.from)+L" 해임 예정");
   }
   if(m.wait)message=L"게임에서 변경 사항 확인 중";
       if(!m.mode&&m.canEditArmy()){
       box(army::launch,h==army::Enter?0xFF43564D:enamel());
       rect(army::launch,h==army::Enter?silk:accent(),h==army::Enter?2:1);
       atBox(L"인사편집",army::launch,20,snow);
       if(!message.empty())textAt(message,723,753,343,16,peach,1);
    }else if(!message.empty())textAt(message,558,753,499,16,peach,1);
   const int first=pending?2:0;
   for(int i=first;i<first+2;i++){
      auto r=act(i);bool main=i==1||i==2;
      bool enabled=m.mode!=1&&!m.wait&&(i==0?m.canRemove():i==1?m.recommend()!=0:true);
      const bool hot=enabled&&h==Release+i;
      box(r,!enabled?0x380C100C:hot?main?enamel():0xFF614034:main?enamel():0x70211E19);
      rect(r,!enabled?0x55787065:main?accent():0xC7DBB197,hot?2:1);
      atBox(i==0?L"해임":i==1?L"추천":i==3?L"취소":!m.req.to?L"해임 확정":m.req.incumbent?L"교체 확정":m.joining()?L"겸직 확정":L"임명 확정",r,20,enabled?main?snow:peach:0xFFAAA99D);
   }
 }
 void glassHint(const Model& m){
   const auto& b=m.b;int t=b.tier,n=b.capacity(),next=0;
   for(int k=1;k<=N;k++)next+=listed(b.realm(),k)&&b.need(k)<=t+1&&(!aide(b.realm(),k)||b.hasHead());
   if(m.canName()){
      const RectI r=kingPanel;
      const bool show=m.crownVisible();
      const C edge=0xFFD3B378;
      const C dark=plum?0xFF302039:crimson?0xFF36231F:green?0xFF182B22:0xFF182634;
      const C top=plum?0xFF523460:crimson?0xFF573328:green?0xFF254937:0xFF233F5C;
      box({r.x+3,r.y+5,r.w+2,r.h+2},0x75000000);
      box(r,dark);grad({r.x,r.y,r.w,60},top,dark);rect(r,edge);
      corners({r.x+5,r.y+5,r.w-10,r.h-10},10,0xFFB5965F);
      const int mid=r.x+r.w/2;
      textAt(t==4?L"황제  ·  국호 미지정":L"왕  →  황제",r.x+14,111,r.w-28,22,silk,1);
      line(r.x+21,139,mid-9,139,0x83DBB977);gem(mid,139,4,edge);line(mid+9,139,r.x+r.w-21,139,0x83DBB977);
      if(t==4){
         textAt(L"이미 황제로 즉위했습니다",362,169,370,19,snow,1);
         textAt(L"추가 비용 없음",362,208,370,18,silk,1);
      }else{
      textAt(L"예비금 제외",368,169,148,16,grey);
      textAt(b.hasTreasury()?digits(b.usableGold()):S(L"—"),557,169,169,18,b.hasTreasury()&&b.usableGold()<b.crownCost?peach:snow,2);
      textAt(L"관직 개방",368,208,140,16,grey);
      textAt(std::to_wstring(n)+L" → "+std::to_wstring(next),551,208,175,18,snow,2);
      }
      if(show){
         const bool hot=m.hover==King;
         grad(crownButton,hot?0xFFBC6331:0xFF974A25,hot?0xFF923818:0xFF6C2E19);
         rect(crownButton,hot?0xFFFFE4A5:0xFFE1B978);
         atBox(t==4?S(L"국호 선택"):crownLabel(b.crownCost),crownButton,20,0xFFFFE9AF);
      }else if(t==4)textAt(L"진행 중인 임면을 먼저 마치세요",358,265,380,17,grey,1);
      else{
         line(366,236,728,236,0x50DBB977);
         textAt(L"칭제 비용",368,265,142,17,silk);
         textAt(L"금 "+digits(b.crownCost),546,265,180,18,silk,2);
      }
      return;
   }
   RectI hint{389,79,452,138};box(hint,b.isHan()?0xFF40234B:b.isWu()?0xFF52291F:green?0xFF15392C:0xFF183A53);rect(hint,0xFFD6B57C,2);
   S heading=titles::title[t],reason=L"현재 모든 관직에 임명할 수 있어.";
   if(t==4&&kingdoms::known(b.country.id))reason=L"국호  "+kingdoms::label(b.country.id);
   if(t<4){
      heading+=S(L"  →  ")+titles::title[t+1];
      if(t==3)reason=S(L"도시별 금 1만을 남기고 금 ")+digits(b.crownCost)+L" 지출";
      else reason=S(L"도시 ")+std::to_wstring(titles::threshold[t+1])+L"곳 보유  ·  "+std::to_wstring(std::max(0,titles::threshold[t+1]-b.cities))+L"곳 더 필요";
   }else heading+=L"  ·  최고 작위";
   const auto aides=std::to_wstring(headquarters::capacity(5,b.realm())-1);
   if(!b.hasHead()&&t==4)reason=L"개부할 장군을 고르면 속관 "+aides+L"직이 열립니다.";
   textAt(heading,412,110,407,22,silk);textAt(reason,412,150,407,18);
   S count=L"관직 개방   "+std::to_wstring(n);
   count+=t==4?S(L" / ")+std::to_wstring(b.total()):L" → "+std::to_wstring(next)+L"직    (+"+std::to_wstring(next-n)+L"직)";
   if(!b.hasHead()&&t>=1&&t<4)count=std::to_wstring(n)+L"직 → "+std::to_wstring(next)+L"직   ·   개부 시 "+aides+L"직 추가";
   textAt(count,412,184,407,17,grey);
 }
 void forceList(const Model& m){
   const auto panel=m.forcePanel();
   box(panel,0xFF1D201F);rect(panel,0xFFCDB078);
   textAt(L"세력 선택",405,105,155,20,silk);
   textAt(L"관제",570,105,78,17,grey,1);
   textAt(L"작위",654,105,75,17,grey,1);
   textAt(L"재임",740,105,100,17,grey,1);
   line(391,130,877,130,0x87C4A773);
   for(int j=0;j<forceRows&&j+m.offset<m.rowCount();++j){
     const int i=m.offset+j;
     const auto& entry=m.directoryBooks[i];auto r=m.forceRow(j);
     int y=r.y+26;
     bool active=i==m.selectedForce,hot=m.hover==ForceRow+i;
     if(active||hot)box(r,hot?0xFF56503C:0xFF343D37);
     if(active)box({r.x,r.y+6,3,r.h-12},0xFFEAC885);
     textAt(entry.king,405,y,150,entry.king.size()>5?16:20,active?silk:snow);
     if(!i&&entry.king.size()<=3)textAt(L"내 세력",487,y,74,15,silk,1);
     const auto nation=entry.isWei()?L"조위":entry.isWu()?L"동오":entry.isHan()?L"한":L"촉한";
     C color=entry.isWei()?0xFFA5D4F9:entry.isWu()?0xFFFFB4A7:entry.isHan()?0xFFE3C2F6:0xFFADE3AE;
     textAt(nation,570,y,78,18,color,1);
     textAt(entry.tier?titles::title[entry.tier]:L"없음",654,y,75,18,silk,1);
     textAt(std::to_wstring(entry.filled())+L" / "+std::to_wstring(entry.total()),735,y,110,18,snow,1);
     line(401,r.y+53,r.x+r.w-9,r.y+53,0x36DFD4AD);
   }
   if(m.limit()){
     auto r=m.track(),t=m.thumb();
     box({r.x+8,r.y,4,r.h},0xFF4C504A);
     box({t.x+6,t.y,8,t.h},m.hover==ScrollBar?snow:silk);
   }
 }
 void glassCourt(const Model& m,int old,bool prepared,void(*saveTree)(),int totalOverride=0){
   const bool full=old==-2;
   if(full&&!navigation){
      if(!prepared)glassBase(m.shuList());
      glassTop(m);tabsRow(m);
   }
    // The general selector is opaque over the entire department and detail columns.
    // Preserve the surrounding header, tabs and footer, including their dimming.
    if(m.shuChief()&&m.tab()==5){
       if(full)glassFooter(m,totalOverride);
       if(m.rankVisible())glassHint(m);
       if(m.forceMenu)forceList(m);
       return;
    }
    if(m.shuList())shuTable(m,old);
    else if(m.military()){
      if(!armyRestored)glassArmy(m,old);
   }else{
      if(full){
         glassStatus(m);
         if(saveTree&&!m.mode){g.Flush(FlushIntentionSync);saveTree();}
      }
      // Keep the cached tree neutral when the pointer leaves the commander's button.
      if(!m.mode&&m.hover==HanChoose&&m.tab()==5)rect(hanLeader,snow,2);
      for(int i=0;i<m.count();i++)if(full||old==Post+i||m.hover==Post+i||i==m.index)glassCard(m,i);
   }
    if(!m.shuList())glassInfo(m);
   if(full)glassFooter(m,totalOverride);
   if(m.rankVisible())glassHint(m);
   if(m.forceMenu)forceList(m);
 }



