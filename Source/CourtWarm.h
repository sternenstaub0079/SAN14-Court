#pragma once
// The renderer owns the glyph cache. Prime only text from a roster snapshot;
// never touch game pointers, the live model, the backing surface or saved layers.
static bool preheat(const Book& book,bool (*stop)()=nullptr,bool firstOnly=false){
 if(!book.ok||!supported(book.ruler))return false;
 const auto cancelled=[&](){return stop&&stop();};
 if(cancelled())return false;
 Model trial;
 trial.b=book;trial.focus();trial.note=book.info;
 Bitmap scratch(2,2,PixelFormat32bppPARGB);
 if(scratch.GetLastStatus()!=Ok)return false;
 Graphics g(&scratch);Paint p(g);
 p.selectCourtColor(book);
 p.glassTop(trial);
 if(cancelled())return false;
 p.tabsRow(trial);
 if(cancelled())return false;
 if(!trial.military())return false;
 if(trial.shuList()){
    p.shuTable(trial);p.glassFooter(trial);
    if(cancelled())return false;
    trial.hover=RankHelp;p.glassHint(trial);trial.hover=-1;
 }else{
 const int start=trial.pageStart(trial.armyPage(trial.index)),end=trial.pageStart(trial.armyPage(trial.index)+1);
 for(int i=start;i<end;++i){
    if(cancelled())return false;
    p.glassCard(trial,i);
 }
 if(cancelled())return false;
 p.glassArmy(trial,-2);
 if(cancelled())return false;
 p.glassInfo(trial);p.glassFooter(trial);
 if(cancelled())return false;
 // Both card tints and the detail text otherwise miss the cache on first hover.
 for(int i=start;i<end;++i){
    if(cancelled())return false;
    trial.hover=Post+i;
    p.glassCard(trial,i);p.glassInfo(trial);
 }
 trial.hover=-1;
 if(cancelled())return false;
 p.glassCard(trial,start);trial.hover=RankHelp;p.glassHint(trial);trial.hover=-1;
 }
 if(firstOnly)return true;
 // Prepare the first visible page of each remaining bureau, not the full roster.
 for(int group=0;group<trial.viewCount();++group){
    if(trial.views()[group].tab==4)continue;
    if(cancelled())return false;
    trial.group=group;trial.index=0;
    p.tabsRow(trial);p.glassStatus(trial);
    for(int i=0;i<trial.count();++i){
       if(cancelled())return false;
       p.glassCard(trial,i);
    }
    if(cancelled())return false;
    p.glassInfo(trial);
 }
 return true;
}

// Warm one small, bounded group of labels per idle worker iteration. Do not
// copy live officer pointers, mutate the player's selection or simulate a vote.
static bool warmPart(const Book& book,int part,bool (*stop)()){
 if(!book.ok||!supported(book.ruler)||(stop&&stop()))return false;
 Model m;m.b=book;
 Bitmap bmp(2,2,PixelFormat32bppPARGB);if(bmp.GetLastStatus()!=Ok)return false;
 Graphics g(&bmp);Paint p(g);p.selectCourtColor(book);
 if(part==2){
    m.focus();
    if(m.canChoose()&&!(stop&&stop())){
       m.refresh();m.mode=1;p.dialogInk=true;p.draw(m,-2,true);
    }
    return true;
 }
 int j=-1,ordinal=3;
 for(int i=0;i<m.viewCount();++i){
    const int tab=m.views()[i].tab;
    if(tab==4)continue;
    if(tab==5?part<2:ordinal++==part){j=i;break;}
 }
 if(j<0)return false;
 m.group=j;m.index=0;
 if(part==1){
    m.press(HanChoose);
    if(m.shuChief()&&!(stop&&stop()))p.shuTable(m);
 }else{
    p.tabsRow(m);p.glassStatus(m);
    for(int i=0;i<m.count();++i){
       if(stop&&stop())return false;
       p.glassCard(m,i);
    }
    if(stop&&stop())return false;
    p.glassInfo(m);p.glassFooter(m);
 }
 return true;
}
