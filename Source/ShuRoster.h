#pragma once
// The list stores catalogue indices, never game pointers or screen row IDs.
namespace shuRoster {
constexpr int firstFilter=720, rows=12, top=247, step=36;
constexpr RectI chip(int i){return {42+147*i,168,139,36};}
constexpr RectI panel{25,146,1390,590};
constexpr RectI dismiss{1262,163,120,42};
constexpr RectI rail{1385,top,21,rows*step};
constexpr RectI lineBox(int j){return {42,top+j*step,1340,step};}
struct Row {int idx=0,k=0,g=0,cap=0,base=0,other=0;bool canLead=false;};
struct List {
 Row row[52]{};
 int place[52]{},totals[3]{},filter=0,start=0,size=0,locked=0;
 int last()const{return std::max(0,size-rows);}
 int end()const{return std::min(start+rows,size);}
 bool visible(int idx)const{return idx>=0&&idx<52&&place[idx]>=start&&place[idx]<end();}
 RectI bounds(int idx)const{return visible(idx)?lineBox(place[idx]-start):RectI{};}
 int firstOpen(const Book& b)const{
    for(int i=0;i<size;i++)if(b.office[row[i].k].open)return i;
    return 0;
 }
 void build(const Book& b,int f,int& index,bool keep,bool chiefs=false){
    filter=f;size=locked=0;totals[0]=totals[1]=totals[2]=0;
    std::fill_n(place,52,-1);
    const int count=chiefs?headCount(b.realm()):b.isWu()?52:48;
    for(int i=0;i<count;i++){
       const int k=chiefs?generalAt(b.realm(),i):troops(b.realm()).seats[i];const auto& s=b.office[k];
       const Man* p=b.get(s.who);
       ++totals[0];
       if(!s.open)++locked;
       else ++totals[p?1:2];
       if(f&&(!s.open||f!=(p?1:2)))continue;
       const int other=p?p->other(k):0,base=commandLimit::bySeat(b.realm(),k);
       row[size++]={i,k,band(b.realm(),k),p&&s.open?commandLimit::combined(b,k,other):base,base,other,chiefs&&mayOpen(b,k)};
    }
    std::sort(row,row+size,[](const Row& a,const Row& b){
       if(a.g!=b.g)return a.g<b.g;
       if(a.cap!=b.cap)return a.cap>b.cap;
       return a.idx<b.idx;
    });
    for(int j=0;j<size;j++)place[row[j].idx]=j;
    start=keep?std::clamp(start,0,last()):0;
    if(!size){index=0;return;}
    int i=keep&&index>=0&&index<52?place[index]:-1;
    if(i<0)i=keep?start:firstOpen(b);
    index=row[i].idx;
    if(!keep)start=std::min(last(),i);
    else if(!visible(index))start=std::clamp(i,0,last());
 }
};
}
