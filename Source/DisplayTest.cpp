// Offline tests only. A hidden output handle, a WARP device and a synthetic board.
// No game, external window, system display or monitor settings are touched.
#include "board.h"
#include "Scale.h"
#include "modcore_abi.h"
#include <cstdio>
#include <cstdlib>
#pragma comment(lib,"d3d11.lib")
#define REQUIRE(e) do{if(!(e)){fprintf(stderr,"FAIL %d %s\n",__LINE__,#e);exit(3);}}while(false)
static bool courtPopup=true;
static HWND owner,wnd,foregroundFixture;
static volatile LONG active=1;
static LONG readInt(volatile LONG* p){return *p;}
static void note(const char*){}
static court::RectI canvas;
static unsigned surfacePixels[court::W*court::H];
static unsigned courtMargin(bool){return 0xff090d0c;}
static struct{bool shuUI(){return true;}}state;
// Keep the system's foreground window untouched when testing application switches.
#define GetForegroundWindow() foregroundFixture
#include "CourtDisplayBridge.h"
#undef GetForegroundWindow
namespace cd=courtDisplay;
using Microsoft::WRL::ComPtr;
static int calls=0,regs=0;
static void __fastcall next(void*){calls++;}
static int readable(const void*,uintptr_t){return 1;}
static unsigned char* stub(const void* p,const void*){return (unsigned char*)p+1024;}
static void drop(void*){}
static int install(const char*,const S14_Hook* h,unsigned n){
 REQUIRE(n==1&&h->length==5&&!memcmp(h->target,h->expected,5));regs++;memcpy(h->target,h->replacement,5);return 1;
}
static void profile(const char* name){
 FILE* f=nullptr;fopen_s(&f,name,"rb");REQUIRE(f);
 std::vector<unsigned char> fixture(0x958000);
 auto start=fixture.data()+0x956fcb;
 REQUIRE(fread(start,1,118,f)==118);fclose(f);
 S14_CoreAPI core{};core.Readable=readable;core.MakeRelay=stub;core.FreeRelay=drop;core.InstallHooks=install;
 REQUIRE(!cd::attach(&core,fixture.data(),200));
 start[3]^=1;REQUIRE(!cd::attach(&core,fixture.data(),fixture.size()));start[3]^=1;
 start[117]^=1;REQUIRE(!cd::attach(&core,fixture.data(),fixture.size()));start[117]^=1;
 REQUIRE(cd::attach(&core,fixture.data(),fixture.size())&&regs==1);
 REQUIRE(!cd::attach(&core,fixture.data(),fixture.size())&&regs==1);puts("PASS CE profile, wrong version, occupied callback");
}
static bool copyFault(const std::shared_ptr<const cd::Board>& b,unsigned* dst){
 __try{cd::scaledView.read(b,1,1,dst);}
 __except(GetExceptionCode()==EXCEPTION_ACCESS_VIOLATION?EXCEPTION_EXECUTE_HANDLER:EXCEPTION_CONTINUE_SEARCH){return true;}
 return false;
}
static void faultRecovery(){
 auto b=std::make_shared<cd::Board>();b->cw=b->ch=1;unsigned out=0,valid=0xabcdef;
 auto inaccessible=VirtualAlloc(nullptr,4096,MEM_COMMIT|MEM_RESERVE,PAGE_NOACCESS);
 REQUIRE(inaccessible);cd::scaledView.offer(b,inaccessible);
 REQUIRE(copyFault(b,&out));
 REQUIRE(TryAcquireSRWLockExclusive(&cd::scaledView.lock));ReleaseSRWLockExclusive(&cd::scaledView.lock);
 cd::close();VirtualFree(inaccessible,0,MEM_RELEASE);
 cd::scaledView.offer(b,&valid);REQUIRE(cd::scaledView.read(b,1,1,&out)&&out==valid);cd::close();
 puts("PASS scaled transfer recovery and reopen");
}
static int test(unsigned w,unsigned h,unsigned cw,unsigned ch,DXGI_FORMAT fmt,unsigned mode,bool copy,bool reject=false){
 DXGI_SWAP_CHAIN_DESC sd{};sd.BufferDesc.Width=w;sd.BufferDesc.Height=h;sd.BufferDesc.Format=fmt;
 sd.SampleDesc.Count=1;sd.BufferUsage=DXGI_USAGE_RENDER_TARGET_OUTPUT;sd.BufferCount=1;
 sd.Windowed=TRUE;sd.OutputWindow=owner;sd.SwapEffect=DXGI_SWAP_EFFECT_DISCARD;
 ComPtr<IDXGISwapChain> sc;ComPtr<ID3D11Device> dev;ComPtr<ID3D11DeviceContext> ctx;
 HRESULT hr=D3D11CreateDeviceAndSwapChain(nullptr,D3D_DRIVER_TYPE_WARP,nullptr,0,nullptr,0,D3D11_SDK_VERSION,&sd,&sc,&dev,nullptr,&ctx);
 if(FAILED(hr)){printf("create hr=%08lx\n",hr);return 0;}
 auto b=std::make_shared<cd::Board>();b->ticket=++cd::serial;b->cw=cw;b->ch=ch;b->mode=mode;
 b->game=owner;b->margin=0xff090d0c;
 int unit=std::min(cw/16,ch/9);b->canvas={(int(cw)-unit*16)/2,(int(ch)-unit*9)/2,unit*16,unit*9};
 b->pixels.resize(court::W*court::H);
 for(int y=0;y<court::H;y++)for(int x=0;x<court::W;x++)b->pixels[y*court::W+x]=y<court::H/2?(x<court::W/2?0xffff0000:0xff0000ff):0xff00ff00;
 std::vector<unsigned char> fake(0x3200);
 *reinterpret_cast<IDXGISwapChain**>(fake.data()+0x3080)=sc.Get();
 std::vector<unsigned> scaled;
 if(copy&&cw==w&&ch==h){
   scaled.resize(size_t(cw)*ch);
   auto scTest=std::make_unique<court::BoardScaler>();
   REQUIRE(scTest->blit(b->pixels.data(),scaled.data(),cw,ch,b->canvas,{0,0,court::W,court::H},b->margin));
   cd::scaledView.offer(b,scaled.data());
   std::vector<unsigned> verify(scaled.size());
   REQUIRE(cd::scaledView.read(b,w,h,verify.data())&&verify==scaled);
   REQUIRE(!cd::scaledView.read(b,w-1,h,verify.data()));
   REQUIRE(!cd::scaledView.read(std::make_shared<cd::Board>(*b),w,h,verify.data()));
 }
 auto prior=cd::status();auto start=calls;
 cd::submit(b);foregroundFixture=nullptr;cd::beforePresent(fake.data());
 REQUIRE(cd::status().ticket==prior.ticket&&calls==start+1);
 foregroundFixture=owner;active=0;cd::beforePresent(fake.data());
 REQUIRE(cd::status().ticket==prior.ticket&&calls==start+2);
 active=1;cd::beforePresent(fake.data());REQUIRE(calls==start+3&&!cd::fault);
 auto i=cd::status();REQUIRE(i.ticket==b->ticket&&i.width==w&&i.height==h&&i.fullscreen==0);
 if(reject)REQUIRE(i.result==cd::Result::Unsupported);
 else REQUIRE(i.result==(copy?cd::Result::Copy:cd::Result::Window));
 if(copy){
   ComPtr<ID3D11Texture2D> dst,read;REQUIRE(SUCCEEDED(sc->GetBuffer(0,IID_PPV_ARGS(dst.GetAddressOf()))));
   D3D11_TEXTURE2D_DESC d{};dst->GetDesc(&d);d.Usage=D3D11_USAGE_STAGING;d.BindFlags=0;d.MiscFlags=0;d.CPUAccessFlags=D3D11_CPU_ACCESS_READ;
   REQUIRE(SUCCEEDED(dev->CreateTexture2D(&d,nullptr,&read)));
   auto sample=[&](int x,int y){
      ctx->CopyResource(read.Get(),dst.Get());
      D3D11_MAPPED_SUBRESOURCE map{};REQUIRE(SUCCEEDED(ctx->Map(read.Get(),0,D3D11_MAP_READ,0,&map)));
      unsigned v=((unsigned*)((BYTE*)map.pData+y*map.RowPitch))[x]&0xffffff;
      ctx->Unmap(read.Get(),0);return v;
   };
   REQUIRE(sample(w/4,h/4)==(cd::bgra(fmt)?0xff0000:0xff));
   REQUIRE(sample(3*w/4,h/4)==(cd::bgra(fmt)?0xff:0xff0000));
   REQUIRE(sample(w/2,h*3/4)==0xff00);
   if(ch*16>cw*9)REQUIRE(sample(w/2,0)==(cd::bgra(fmt)?0x090d0c:0x0c0d09));
   auto cached=cd::painter.image.Get();cd::draw(sc.Get(),b);REQUIRE(cached==cd::painter.image.Get());
   auto changed=std::make_shared<cd::Board>(*b);std::fill(changed->pixels.begin(),changed->pixels.end(),0xffffffff);
   cd::submit(changed);cd::draw(sc.Get(),b);REQUIRE(sample(w/2,h/2)==0xffffff);
   cd::submit(b);foregroundFixture=nullptr;cd::beforePresent(fake.data());
   REQUIRE(sample(w/2,h/2)==0xffffff);
   foregroundFixture=owner;cd::beforePresent(fake.data());REQUIRE(sample(w/4,h/4)==(cd::bgra(fmt)?0xff0000:0xff));
   cd::submit(changed);cd::beforePresent(fake.data());REQUIRE(sample(w/2,h/2)==0xffffff);
   auto other=std::make_shared<cd::Board>(*b);other->game=nullptr;cd::submit(other);cd::draw(sc.Get(),other);
   REQUIRE(cd::status().result==cd::Result::Foreign&&sample(w/2,h/2)==0xffffff);
   cd::submit(b);cd::draw(sc.Get(),b);REQUIRE(cd::status().result==cd::Result::Copy);
   dst.Reset();REQUIRE(SUCCEEDED(sc->ResizeBuffers(1,1280,720,fmt,0)));
   cd::draw(sc.Get(),b); REQUIRE(cd::status().width==1280);
 }
 cd::scaledView.revoke();REQUIRE(!cd::scaledView.read(b,cw,ch,surfacePixels));
 cd::stop();auto n=calls;cd::beforePresent(fake.data());REQUIRE(calls==n+1&&!cd::painter.image&&!cd::live);
 printf("PASS WARP client=%ux%u buffer=%ux%u fmt=%u %s\n",cw,ch,w,h,fmt,cd::title(i.result));return 1;
}
// Only the DXGI state replies are synthetic. The swap chain, texture writes,
// staging copies and readbacks still go through the windowed WARP device.
struct ModeFixture {
 IDXGISwapChain* chain{};BOOL windowed=TRUE,full=FALSE;
 HRESULT answer=S_OK;int probes=0;
 HRESULT GetDesc(DXGI_SWAP_CHAIN_DESC* desc){
   auto hr=chain->GetDesc(desc);if(SUCCEEDED(hr))desc->Windowed=windowed;return hr;
 }
 HRESULT GetBuffer(UINT n,REFIID id,void** p){return chain->GetBuffer(n,id,p);}
 HRESULT GetFullscreenState(BOOL* out,IDXGIOutput**){++probes;*out=full;return answer;}
};
static void modeCheck(bool popup,unsigned w,unsigned h){
 DXGI_SWAP_CHAIN_DESC d{};d.BufferDesc.Width=w;d.BufferDesc.Height=h;
 d.BufferDesc.Format=DXGI_FORMAT_B8G8R8A8_UNORM;d.SampleDesc.Count=1;
 d.BufferCount=1;d.BufferUsage=DXGI_USAGE_RENDER_TARGET_OUTPUT;d.OutputWindow=owner;d.Windowed=TRUE;
 ComPtr<IDXGISwapChain> sc;ComPtr<ID3D11Device> dev;ComPtr<ID3D11DeviceContext> ctx;
 REQUIRE(SUCCEEDED(D3D11CreateDeviceAndSwapChain(nullptr,D3D_DRIVER_TYPE_WARP,nullptr,0,nullptr,0,D3D11_SDK_VERSION,&d,&sc,&dev,nullptr,&ctx)));
 ModeFixture m{sc.Get()};
 canvas={0,0,int(w),int(h)};courtPopup=popup;cd::installed=true;cd::mode=1;
 auto feed=[&](bool paint){cd::feed(paint,w,h);};
 auto draw=[&](){cd::draw(&m,std::atomic_load(&cd::latest));return cd::status().result;};
 auto expire=[](){auto r=cd::status();r.checked=0;cd::publish(r);};
 feed(true);REQUIRE(draw()==cd::Result::Window);feed(true);REQUIRE(cd::metadataOnly);
 REQUIRE(draw()==cd::Result::Window&&m.probes==1);
 m.windowed=FALSE;m.full=TRUE;
 REQUIRE(draw()==cd::Result::NeedPixels);
 std::fill_n(surfacePixels,court::W*court::H,0xff23876b);feed(false);
 REQUIRE(draw()==cd::Result::Copy&&cd::status().route==cd::Route::Fullscreen);
 ComPtr<ID3D11Texture2D> src,read;
 REQUIRE(SUCCEEDED(sc->GetBuffer(0,IID_PPV_ARGS(src.GetAddressOf()))));
 D3D11_TEXTURE2D_DESC td{};src->GetDesc(&td);td.Usage=D3D11_USAGE_STAGING;
 td.BindFlags=td.MiscFlags=0;td.CPUAccessFlags=D3D11_CPU_ACCESS_READ;
 REQUIRE(SUCCEEDED(dev->CreateTexture2D(&td,nullptr,&read)));
 ctx->CopyResource(read.Get(),src.Get());
 D3D11_MAPPED_SUBRESOURCE map{};REQUIRE(SUCCEEDED(ctx->Map(read.Get(),0,D3D11_MAP_READ,0,&map)));
 REQUIRE(*(unsigned*)map.pData==0xff23876b);ctx->Unmap(read.Get(),0);
 m.windowed=TRUE;
 REQUIRE(draw()==cd::Result::Copy&&cd::status().route==cd::Route::Conflict);
 m.full=FALSE;expire();REQUIRE(draw()==cd::Result::Window&&!cd::painter.image);
 m.answer=E_FAIL;expire();REQUIRE(draw()==(popup?cd::Result::Copy:cd::Result::Window));
 REQUIRE(cd::status().fullscreen==-1&&cd::status().modeHr==E_FAIL);
 m.windowed=FALSE;REQUIRE(draw()==cd::Result::Copy&&cd::status().route==cd::Route::Descriptor);
 m.answer=S_OK;expire();REQUIRE(draw()==cd::Result::Copy&&cd::status().route==cd::Route::Conflict);
 m.windowed=TRUE;REQUIRE(draw()==cd::Result::Window);
 cd::close();REQUIRE(!cd::live);
 printf("PASS simulated DXGI mode changes %ux%u %s, actual WARP pixel readback\n",w,h,popup?"popup":"child");
}
static void decisions(){
 unsigned count=0;
 for(bool pop:{false,true})for(unsigned mode:{0u,1u,2u})for(int win:{0,1})for(int full:{-1,0,1})
 for(unsigned w:{1280u,1366u,1920u,2560u,2880u,3440u,3840u,5120u})for(bool mismatch:{false,true}){
   cd::Board b{};b.mode=mode;b.cw=w;b.ch=1080;b.popup=pop;
   cd::Info i{};i.fullscreen=full;i.windowed=win;i.width=mismatch?w/2:w;i.height=b.ch;
   auto route=cd::choose(b,i);
   if(mode==0)REQUIRE(route==cd::Route::DefaultWindow);
   else if(mode==2)REQUIRE(route==cd::Route::Forced);
   else if(full==1||!win)REQUIRE(route!=cd::Route::DefaultWindow);
   else if(!pop||(full==0&&!mismatch))REQUIRE(route==cd::Route::DefaultWindow);
   else REQUIRE(route==cd::Route::Scaled||route==cd::Route::Uncertain);
   ++count;
 }
 printf("PASS %u display policy cases\n",count);
}
int main(int argc,char** argv){
 if(argc==2)profile(argv[1]);
 cd::finish=next;
 owner=CreateWindowExW(0,L"STATIC",L"test",WS_POPUP,0,0,640,480,nullptr,nullptr,GetModuleHandleW(nullptr),nullptr);
 REQUIRE(owner);auto rgba=DXGI_FORMAT_R8G8B8A8_UNORM,bgra=DXGI_FORMAT_B8G8R8A8_UNORM;
 REQUIRE(test(1920,1080,3840,2160,rgba,1,true));
 REQUIRE(test(1920,1080,3840,2160,bgra,1,true));
 REQUIRE(test(3840,2160,3840,2160,rgba,1,false));
 REQUIRE(test(3840,2160,3840,2160,rgba,2,true));
 REQUIRE(test(1920,1200,2880,1800,bgra,1,true));
 REQUIRE(test(1920,1080,2880,1800,rgba,1,true));
 REQUIRE(test(1920,1080,2560,1440,bgra,1,true));
 REQUIRE(test(2560,1440,3840,2160,rgba,1,true));
 REQUIRE(test(2880,1800,2880,1800,rgba,1,false));
 REQUIRE(test(2880,1800,2880,1800,rgba,2,true));
 REQUIRE(test(1920,1080,1920,1080,rgba,1,false));
 REQUIRE(test(1920,1080,1920,1080,rgba,2,true));
 REQUIRE(test(1280,720,1920,1080,bgra,1,true));
 REQUIRE(test(2560,1440,3840,1600,bgra,1,true));
 REQUIRE(test(1920,1080,3840,2160,DXGI_FORMAT_R10G10B10A2_UNORM,1,false,true));
 faultRecovery();decisions();
 modeCheck(true,1920,1080);modeCheck(false,1920,1080);modeCheck(true,1280,720);
 modeCheck(true,3840,2160);modeCheck(true,2880,1800);
 cd::installed=true;courtPopup=false;cd::feed(true,3840,2160);REQUIRE(cd::live&&cd::metadataOnly);cd::close();
 courtPopup=true;cd::mode=0;cd::feed(true,3840,2160);REQUIRE(!cd::live);
 cd::mode=1;cd::feed(true,3840,2160);REQUIRE(cd::live);cd::close();REQUIRE(!cd::live);
 D3D11_TEXTURE2D_DESC td{};td.Width=3840;td.Height=2160;td.MipLevels=td.ArraySize=1;
 td.Format=rgba;td.SampleDesc.Count=4;REQUIRE(!cd::supported(td));
 td.SampleDesc.Count=1;td.Format=DXGI_FORMAT_R16G16B16A16_FLOAT;REQUIRE(!cd::supported(td));
 td.Format=rgba;td.Width=7680;td.Height=4320;REQUIRE(!cd::supported(td));
 puts("PASS child, disabled, restart, MSAA, FP16, oversize");
 DestroyWindow(owner);puts("PASS callback, focus change, refresh, cache, cleanup, output mismatch, fallback");return 0;
}
