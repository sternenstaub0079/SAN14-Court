#pragma once
namespace replayTest {
static BYTE scope[0xa00]{},desc[0x80]{};
static int captured[11]{};
static int __fastcall intercept(void*,P d){
 memcpy(captured,shu::field<int*>(d,0),44);return 43;
}
static void fakePush(P,const char* name,const int* a,uintptr_t* end){
 if(strcmp(name,"CCollectionEventPlaybackState")||a[1]!=3||a[2]||a[3]||a[4]||a[5]||a[6]!=1||end[7])return;
 put<P>(baseImage,0x27d6c88,scope);put<P>(scope,0,baseImage+crownReplay::viewer);
 put<int>(scope,0x808,a[0]);put<int>(scope,0x9e8,1);put<P>(scope,0x850,scope);
 put<P>(desc,8,scope+0x810);
}
static int verify(const wchar_t* file){
 using namespace crownReplay;
 FILE* f=nullptr;CHECK(!_wfopen_s(&f,file,L"rb")&&f);
 std::vector<int> raw(2869480/4);CHECK(fread(raw.data(),4,raw.size(),f)==raw.size()&&fgetc(f)==EOF);
 fclose(f);auto backup=raw;CHECK(raw[12]>217&&raw[12]<2000);
 int forces[]={952,521,553,599},names[]={7,1,2,14};
 shu::Context c{dataWorld,fac,turn,7,945,6001,(P*)(dataWorld+0x158)};
 put<P>(baseImage,0x2780f60,dataWorld);
 put<P>(dataWorld,0xdf30+8*10,fac);
 for(int w=0;w<4;w++){
   int idx=17+raw[12]+accession::reference[w];
   CHECK(raw[idx]>=0&&raw[idx+1]<=2869480&&raw[idx+1]-raw[idx]==int(sizeof(Row))*rows[w]);
   auto first=raw.data()+raw[idx]/4;
   BYTE flags[454*16]{};
   for(int i=0;i<454;i++)flags[i*16+4]=1;
   for(int i:{114,120,122,185,194,232,430})flags[i*16+4]=0;
   CHECK(script(w,first,rows[w],flags));flags[120*16+4]=1;
   CHECK(!script(w,first,rows[w],flags));flags[120*16+4]=0;
   first[5]^=1;CHECK(!script(w,first,rows[w],flags));first[5]^=1;
   for(int which=0;which<5;which++){
      Book b{};b.king=L"왕";b.force=10;b.ruler=forces[w];b.homeId=6;b.date=2200101;
      b.country.id=names[w];b.advisor=818;
      auto add=[&](int id,int iq,bool valid=true){Man m{id,0,10,80,valid,L"후보"};m.stats[2]=iq;b.men.push_back(m);};
      add(b.ruler,100);add(440,77,which==0);add(818,84,which<=1);
      add(8180,200);add(333,99,false);add(806,96,which!=4);add(804,96,which==2);
      auto e=accession::make(b,true);
      if(!w)CHECK(e.envoyId==(which==0?440:which==1?818:which==2?804:which==3?806:0));
      if(which==4){CHECK(!fits(e));continue;}
      CHECK(fits(e));put<WORD>(fac,16,e.ruler);
      CHECK(enqueue(e,c,nullptr,fakePush)&&running());
      int speech=0,parameters=0,exclude=0,king=0;
      for(int j=0;j<rows[w];j++){
         int* r=first+j*11;int op=r[2];put<int*>(desc,0,r);
         if(op==34||op==82||op==56||op==98||op==101||op==96||op==106||op==223){
            int answer=route(op,intercept,nullptr,desc);
            CHECK(shu::field<int*>(desc,0)==r);
            if(op==34){CHECK(answer==1&&shu::field<P>(scope,0x810+0x130)==fac);continue;}
            CHECK(answer==43&&captured[0]==r[0]&&captured[2]==op);
            if(!w){
               for(int i=3;i<11;i++){
                  CHECK(captured[i]==(r[i]==440?e.envoyId:r[i]));
                  if(r[i]==440){speech+=op==96;parameters+=op==101;exclude+=op==223;}
               }
            }
            if(w==3){
               if(op==82)CHECK(captured[3]==6&&shu::field<P>(scope,0x810)==fac);
               if(op==56)CHECK(captured[5]==e.ruler);
               if(op==98)CHECK(captured[3]==e.ruler);
               if(op==96&&r[3]==-4){CHECK(captured[3]==e.ruler);++king;}
            }
            put<int>(scope,0x9e8,0);
            CHECK(route(op,intercept,nullptr,desc)==43&&!memcmp(captured,r,44));
            put<int>(scope,0x9e8,1);
         }
      }
      if(!w)CHECK(speech==9&&parameters==17&&exclude==1&&current.spoken==9);
      if(w==3)CHECK(king==4);
      put<P>(baseImage,0x27d6c88,nullptr);CHECK(!running());
   }
 }
 CHECK(raw==backup);
 puts("PASS CE 320 original event rows, 54 Liang/advisor/top INT/tie/no envoy, 9 speakers + 17 name parameters + 1 exclusion, 217 AI ruler, campaign untouched");
 return 0;
}
}
