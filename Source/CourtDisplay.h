#pragma once
// Private copy of the board. Only the game's rendering thread touches D3D.
// Never hold a reference to a swap chain buffer across Present or ResizeBuffers.
#include <d3d11.h>
#include <dxgi.h>
#include <wrl/client.h>
#include <atomic>
#include <memory>
#include <vector>
#include <cstdio>
namespace courtDisplay {
using Microsoft::WRL::ComPtr;
enum class Result {Idle,Window,Copy,NoChain,Query,Foreign,Unsupported,Lost,Upload,Exception,Wait,NeedPixels};
static const char* title(Result r){
 switch(r){
 case Result::Window:return "window";case Result::Copy:return "copy-submitted";
 case Result::NoChain:return "no-chain";case Result::Query:return "query-failed";
 case Result::Foreign:return "other-target";case Result::Unsupported:return "unsupported-buffer";
 case Result::Lost:return "device-lost";case Result::Upload:return "upload-failed";
 case Result::Exception:return "callback-error";case Result::Wait:return "no-frame";
 case Result::NeedPixels:return "need-pixels";
 default:return "idle";
 }
}
enum class Route {DefaultWindow,Forced,Fullscreen,Descriptor,Uncertain,Scaled,Conflict};
static const char* reason(Route r){
 switch(r){
 case Route::Forced:return "forced";
 case Route::Fullscreen:return "dxgi-full";
 case Route::Descriptor:return "fullscreen-desc";
 case Route::Uncertain:return "unknown-popup";
 case Route::Scaled:return "buffer-mismatch";
 case Route::Conflict:return "mode-disagreement";
 default:return "windowed";
 }
}
struct Info {
 unsigned ticket=0,width=0,height=0,format=0,samples=0,vendor=0,device=0,effect=0;
 int fullscreen=-1,windowed=-1;
 Route route=Route::DefaultWindow;
 HRESULT modeHr=E_PENDING;
 ULONGLONG checked=0;
 uintptr_t chainKey=0;
 Result result=Result::Idle; HRESULT hr=S_OK;
};
struct Board {
 HWND game{}; unsigned ticket{},cw{},ch{},mode{};
 bool popup=true;
 court::RectI canvas{};
 unsigned margin{};
 std::vector<unsigned> pixels;
};
// An edge-to-edge window and a fullscreen game can have identical client rectangles.
// Treat the two DXGI observations separately. Neither describes the user's menu setting.
static Route choose(const Board& b,const Info& i){
 if(!b.mode)return Route::DefaultWindow;
 if(b.mode==2)return Route::Forced;
 if(i.fullscreen==1)return i.windowed==1?Route::Conflict:Route::Fullscreen;
 if(i.windowed==0)return i.fullscreen==0?Route::Conflict:Route::Descriptor;
 if(b.popup&&i.fullscreen<0)return Route::Uncertain;
 if(b.popup&&(b.cw!=i.width||b.ch!=i.height))return Route::Scaled;
 return Route::DefaultWindow;
}
static bool bgra(DXGI_FORMAT f){
 return f==DXGI_FORMAT_B8G8R8A8_UNORM||f==DXGI_FORMAT_B8G8R8A8_UNORM_SRGB||
        f==DXGI_FORMAT_B8G8R8X8_UNORM||f==DXGI_FORMAT_B8G8R8X8_UNORM_SRGB;
}
static bool supported(const D3D11_TEXTURE2D_DESC& d){
 return d.Width>=320&&d.Height>=180&&d.Width<=8192&&d.Height<=8192&&
   d.Width*d.Height<=16777216&&d.SampleDesc.Count==1&&d.SampleDesc.Quality==0&&
   d.MipLevels==1&&d.ArraySize==1&&d.Usage==D3D11_USAGE_DEFAULT&&
   (bgra(d.Format)||d.Format==DXGI_FORMAT_R8G8B8A8_UNORM||d.Format==DXGI_FORMAT_R8G8B8A8_UNORM_SRGB);
}
// Project the same click rectangle to the back buffer. Avoid applying Windows DPI twice.
static court::RectI project(const Board& b,unsigned w,unsigned h){
 auto r=b.canvas;
 auto x=[&](int a){return int((int64_t(a)*w+b.cw/2)/b.cw);};
 auto y=[&](int a){return int((int64_t(a)*h+b.ch/2)/b.ch);};
 return {x(r.x),y(r.y),x(r.x+r.w)-x(r.x),y(r.y+r.h)-y(r.y)};
}
// The UI owns the DIB. Lend its scaled pixels only to the exact matching board.
// Exclude writes during memcpy, never during a driver call or allocation.
struct ScaledView {
 SRWLOCK lock=SRWLOCK_INIT;
 const void* bits=nullptr;
 std::weak_ptr<const Board> source;
 void revoke(){
   AcquireSRWLockExclusive(&lock);bits=nullptr;source.reset();ReleaseSRWLockExclusive(&lock);
 }
 void offer(const std::shared_ptr<const Board>& b,const void* p){
   AcquireSRWLockExclusive(&lock);source=b;bits=p;ReleaseSRWLockExclusive(&lock);
 }
 // Avoid retaining a shared lock if the driver's caller unwinds via SEH.
 void copyAndRelease(bool ok,size_t bytes,void* output){
   __try{if(ok)memcpy(output,bits,bytes);}
   __finally{ReleaseSRWLockShared(&lock);}
 }
 bool read(const std::shared_ptr<const Board>& b,unsigned w,unsigned h,void* output){
   if(!b||!output||w!=b->cw||h!=b->ch||!TryAcquireSRWLockShared(&lock))return false;
   const bool ok=bits&&source.lock()==b;
   copyAndRelease(ok,size_t(w)*h*4,output);
   return ok;
 }
};
static ScaledView scaledView;
struct Painter {
 ComPtr<ID3D11Texture2D> image;
 std::shared_ptr<const Board> last;
 court::BoardScaler scale{};
 std::vector<unsigned> upload;
 DXGI_FORMAT fmt{};unsigned width=0,height=0;
 void reset(){
    image.Reset();last.reset();std::vector<unsigned>().swap(upload);width=height=0;
 }
 HRESULT copy(ID3D11Texture2D* dst,const D3D11_TEXTURE2D_DESC& d,const std::shared_ptr<const Board>& b){
   if(!supported(d)||!dst||!b||!b->cw||!b->ch||b->pixels.size()!=court::W*court::H)return E_INVALIDARG;
   ComPtr<ID3D11Device> device;dst->GetDevice(&device);
   if(!device)return E_FAIL;
   ComPtr<ID3D11DeviceContext> context;device->GetImmediateContext(&context);
   if(!context)return E_FAIL;
   ComPtr<ID3D11Device> prev;
   if(image)image->GetDevice(&prev);
   if(device.Get()!=prev.Get()||fmt!=d.Format||width!=d.Width||height!=d.Height){
     reset();
     D3D11_TEXTURE2D_DESC td{};
     td.Width=d.Width;td.Height=d.Height;td.Format=d.Format;td.ArraySize=td.MipLevels=td.SampleDesc.Count=1;
     td.Usage=D3D11_USAGE_DEFAULT;
     HRESULT hr=device->CreateTexture2D(&td,nullptr,&image);
     if(FAILED(hr)||!image)return FAILED(hr)?hr:E_FAIL;
     fmt=td.Format;width=td.Width;height=td.Height;
   }
   if(last!=b){
     upload.resize(size_t(width)*height);
     const auto box=project(*b,width,height);
     if(!scaledView.read(b,width,height,upload.data())&&
        !scale.blit(b->pixels.data(),upload.data(),width,height,box,{0,0,court::W,court::H},b->margin))return E_INVALIDARG;
     if(!bgra(fmt)){
       for(auto& p:upload)p=(p&0xff00ff00u)|((p&255u)<<16)|((p>>16)&255u);
     }
     context->UpdateSubresource(image.Get(),0,nullptr,upload.data(),width*4,0);
     last=b;
   }
   context->CopyResource(dst,image.Get());
   return S_OK;
 }
};
static Painter painter;
static std::shared_ptr<const Board> latest;
static std::atomic<bool> live{false},cleanup{false};
static std::atomic<unsigned> blocked{0};
static SRWLOCK reportLock=SRWLOCK_INIT,drawLock=SRWLOCK_INIT;
static Info report;
static Info status(){
 AcquireSRWLockShared(&reportLock);Info copy=report;ReleaseSRWLockShared(&reportLock);return copy;
}
static void publish(const Info& i){
 AcquireSRWLockExclusive(&reportLock);report=i;ReleaseSRWLockExclusive(&reportLock);
}
static void stop(){
 if(live.exchange(false)){std::atomic_store(&latest,std::shared_ptr<const Board>{});cleanup=true;}
}
static void submit(const std::shared_ptr<const Board>& b){
 std::atomic_store(&latest,b);live=true;
}
template<class Swap> static void draw(Swap* chain,const std::shared_ptr<const Board>& b){
 if(!b)return;
 auto was=status();
 const ULONGLONG now=GetTickCount64();
 Info i{};i.ticket=b->ticket;i.checked=now;i.chainKey=reinterpret_cast<uintptr_t>(chain);
 const bool same=i.ticket==was.ticket&&i.chainKey==was.chainKey;
 if(same&&blocked==i.ticket&&now-was.checked<1500)return;
 if(blocked==i.ticket)blocked=0;
 auto fail=[&](Result r,HRESULT hr){i.hr=hr;i.result=r;publish(i);painter.reset();blocked=i.ticket;};
 if(!chain){fail(Result::NoChain,E_POINTER);return;}
 DXGI_SWAP_CHAIN_DESC sd{};
 HRESULT hr=chain->GetDesc(&sd);
 if(FAILED(hr)){fail(Result::Query,hr);return;}
 if(sd.OutputWindow!=b->game && (!sd.OutputWindow||GetAncestor(sd.OutputWindow,GA_ROOT)!=b->game)){
   i.result=Result::Foreign;publish(i);return;
 }
 i.windowed=int(sd.Windowed);i.effect=unsigned(sd.SwapEffect);
 // No repeated texture lookups on the normal window path. Detect a silent
 // mode change even when the application has not resized its window.
 if(same&&was.result==Result::Window&&i.windowed==was.windowed&&
    i.effect==was.effect&&now-was.checked<400)return;
 ComPtr<ID3D11Texture2D> target;
 hr=chain->GetBuffer(0,IID_PPV_ARGS(target.GetAddressOf()));
 if(FAILED(hr)||!target){fail(Result::Query,hr);return;}
 D3D11_TEXTURE2D_DESC d{};target->GetDesc(&d);
 i.width=d.Width;i.height=d.Height;i.format=unsigned(d.Format);i.samples=d.SampleDesc.Count;
 const bool fresh=!same||i.width!=was.width||i.height!=was.height||i.format!=was.format||
            i.windowed!=was.windowed||i.samples!=was.samples||i.effect!=was.effect||
            (was.result!=Result::Window&&was.result!=Result::Copy&&was.result!=Result::NeedPixels);
 const bool probe=fresh||now-was.checked>=400;
 if(probe){
   BOOL full=FALSE;
   i.modeHr=chain->GetFullscreenState(&full,nullptr);
   if(i.modeHr==S_OK)i.fullscreen=int(full!=FALSE);
   i.route=choose(*b,i);
   if(!fresh){i.vendor=was.vendor;i.device=was.device;}
 }else i=was;
 if(fresh){
   ComPtr<ID3D11Device> dev;target->GetDevice(&dev);
   if(!dev){fail(Result::Query,E_POINTER);return;}
   hr=dev->GetDeviceRemovedReason();if(FAILED(hr)){fail(Result::Lost,hr);return;}
   ComPtr<IDXGIDevice> dx;ComPtr<IDXGIAdapter> ad;DXGI_ADAPTER_DESC desc{};
   if(SUCCEEDED(dev.As(&dx))&&dx&&SUCCEEDED(dx->GetAdapter(&ad))&&ad&&SUCCEEDED(ad->GetDesc(&desc))){
      i.vendor=desc.VendorId;i.device=desc.DeviceId;
   }
 }
 if(i.route==Route::DefaultWindow){
    if(fresh||was.result!=Result::Window)painter.reset();
    if(probe){i.result=Result::Window;publish(i);}
    return;
 }
 if(!supported(d)){fail(Result::Unsupported,DXGI_ERROR_UNSUPPORTED);return;}
 auto current=std::atomic_load(&latest);
 if(!live||!current||current->game!=b->game||current->ticket!=b->ticket)return;
 if(current->pixels.empty()){
    if(probe||was.result!=Result::NeedPixels){i.result=Result::NeedPixels;publish(i);}
    return;
 }
 hr=painter.copy(target.Get(),d,current);
 if(FAILED(hr)){fail(Result::Upload,hr);return;}
 if(probe||i.result!=Result::Copy){i.result=Result::Copy;publish(i);}
}
}
