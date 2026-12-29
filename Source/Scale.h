#pragma once
#include <emmintrin.h>
// Pixel-centred bilinear resampling of an premultiplied PARGB board. The DIB is top down.
// The caller owns the bitmap, DIB and scratch space on the UI thread only.
namespace court {
struct BoardScaler {
 struct Tap {int a,b,t;};
 Tap xs[8192]{},ys[8192]{};
 RectI prior{};
 alignas(16) unsigned rows[2][8192]{};
 static void axis(Tap* taps,int n,int src){
   for(int i=0;i<n;++i){
     const int fp=std::clamp(int((int64_t(2*i+1)*src*128+n/2)/n)-128,0,(src-1)*256);
     const int a=fp>>8;taps[i]={a,std::min(a+1,src-1),fp&255};
   }
 }
 static unsigned mix(unsigned a,unsigned b,unsigned w){
   const unsigned rb=0x00FF00FFu;
   const auto lo=(((a&rb)*(256-w)+(b&rb)*w+0x00800080u)>>8)&rb;
   const auto hi=(((a>>8)&rb)*(256-w)+((b>>8)&rb)*w+0x00800080u)&0xFF00FF00u;
   return lo|hi;
 }
 // Two 32-bit pixels per group, four identical component weights per pixel.
 // Use 16-bit lanes and keep the scalar +128 round-to-nearest rule.
 alignas(16) __m128i xweights[4096];
 void horizontal(unsigned* dst,const unsigned* src,int l,int r){
    int x=l;
    if(x<r&&(x&1)){
       auto p=xs[x];dst[x]=mix(src[p.a],src[p.b],p.t);++x;
    }
    const auto zero=_mm_setzero_si128(),round=_mm_set1_epi16(128);
    auto pair=[&](int i){
       auto u=_mm_loadl_epi64((const __m128i*)(src+xs[i].a));
       auto v=_mm_loadl_epi64((const __m128i*)(src+xs[i+1].a));
       auto both=_mm_unpacklo_epi32(u,v);
       auto a=_mm_unpacklo_epi8(both,zero),b=_mm_unpackhi_epi8(both,zero);
       const auto shift=_mm_mullo_epi16(_mm_sub_epi16(b,a),xweights[i/2]);
       return _mm_srli_epi16(_mm_add_epi16(_mm_add_epi16(_mm_slli_epi16(a,8),shift),round),8);
    };
    // The final tap can repeat the last source pixel; never read beyond it.
    for(;x+4<=r&&xs[x+3].a<W-1;x+=4){
       auto lo=pair(x),hi=pair(x+2);
       _mm_storeu_si128((__m128i*)(dst+x),_mm_packus_epi16(lo,hi));
    }
    for(;x<r;++x){
      auto p=xs[x];dst[x]=mix(src[p.a],src[p.b],p.t);
    }
 }
 static void vertical(unsigned* dest,const unsigned* a,const unsigned* b,int w,int l,int r){
    const __m128i weight=_mm_set1_epi16(short(w)),round=_mm_set1_epi16(128);
    const __m128i mask=_mm_set1_epi16(255);
    auto interp=[&](__m128i p,__m128i q){
       return _mm_srli_epi16(_mm_add_epi16(_mm_add_epi16(_mm_slli_epi16(p,8),round),
              _mm_mullo_epi16(_mm_sub_epi16(q,p),weight)),8);
    };
    int x=l;
    for(;x+4<=r;x+=4){
       auto p=_mm_loadu_si128((const __m128i*)(a+x));
       auto q=_mm_loadu_si128((const __m128i*)(b+x));
       auto lo=interp(_mm_and_si128(p,mask),_mm_and_si128(q,mask));
       auto hi=interp(_mm_srli_epi16(p,8),_mm_srli_epi16(q,8));
       _mm_storeu_si128((__m128i*)(dest+x),_mm_or_si128(lo,_mm_slli_epi16(hi,8)));
    }
    for(;x<r;++x)dest[x]=mix(a[x],b[x],w);
 }
 bool blit(const unsigned* source,void* dest,int w,int h,RectI box,RectI changed,unsigned dim=0x01000000u){
    if(!source||!dest||box.x<0||box.y<0||box.w<1||box.h<1||box.x+box.w>w||box.y+box.h>h||w>8192||h>8192)return false;
    auto pixels=static_cast<unsigned*>(dest);
    if(prior.w!=box.w||prior.h!=box.h||prior.x!=box.x||prior.y!=box.y){
      axis(xs,box.w,W);axis(ys,box.h,H);prior=box;
      for(int i=0;i+1<box.w;i+=2){
         int u=xs[i].t*65537,v=xs[i+1].t*65537;
         xweights[i/2]=_mm_set_epi32(v,v,u,u);
      }
      changed={0,0,W,H};
    }
    if(changed.w==W&&changed.h==H&&(box.w<w||box.h<h)){
      // The canvas itself is fully overwritten. Only initialize its margins.
      std::fill_n(pixels,size_t(w)*box.y,dim);
      std::fill(pixels+size_t(w)*(box.y+box.h),pixels+size_t(w)*h,dim);
      if(box.w<w)for(int y=box.y;y<box.y+box.h;y++){
         auto line=pixels+size_t(y)*w;
         std::fill(line,line+box.x,dim);std::fill(line+box.x+box.w,line+w,dim);
      }
    }
    auto start=[](int x,int n,int src){return std::max(0,(x-1)*n/src-1);};
    auto end=[](int x,int n,int src){return std::min(n,(x+1)*n/src+2);};
    const int l=start(changed.x,box.w,W),r=end(changed.x+changed.w,box.w,W);
    const int t=start(changed.y,box.h,H),bottom=end(changed.y+changed.h,box.h,H);
    int cached[2]={-1,-1};
    for(int y=t;y<bottom;y++){
      unsigned* to=pixels+(y+box.y)*w+box.x;
      if(box.w==W&&box.h==H){memcpy(to+l,source+y*W+l,4*(r-l));continue;}
      const auto v=ys[y];
      int a=v.a&1,b=v.b&1;
      if(cached[a]!=v.a){horizontal(rows[a],source+v.a*W,l,r);cached[a]=v.a;}
      if(v.a==v.b||!v.t){memcpy(to+l,rows[a]+l,4*(r-l));continue;}
      if(cached[b]!=v.b){horizontal(rows[b],source+v.b*W,l,r);cached[b]=v.b;}
      vertical(to,rows[a],rows[b],v.t,l,r);
    }
    return true;
 }
};
}

