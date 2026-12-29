#pragma once
// Owned by the single UI worker. No roster or assignment pointers are retained.
// Cache cropped, premultiplied ink only. A different string, size, colour or
// alignment is a distinct label, including long Korean combinations.
namespace lettering {
// All sizes are pixels at 1440x810. Reverse the 4 pt boost at 96 dpi, before fitting.
constexpr REAL increase=0.f;
using Key=std::tuple<S,int,int,int,int,C,bool>;
struct Label{
 std::unique_ptr<Bitmap> ink;
 std::list<Key>::iterator recent;
 int x,y,w,h;
 size_t cost()const{return size_t(w)*h*4;}
};
struct Store{
 std::map<Key,Label> labels;
 std::list<Key> order;
 size_t bytes=0;
 std::unique_ptr<Font> faces[20]{};
 bool print(Graphics& g,FontFamily* family,const S& text,RectI r,int size,C tint,int align,bool narrow){
   if(text.empty()||r.w<3||r.h<3)return true;
   Key key{text,r.w,r.h,size,align,tint,narrow};
   auto it=labels.find(key);
   if(it==labels.end()){
      StringFormat fmt(narrow?StringFormat::GenericTypographic():StringFormat::GenericDefault());
      fmt.SetAlignment(align==1?StringAlignmentCenter:align==2?StringAlignmentFar:StringAlignmentNear);
      fmt.SetLineAlignment(StringAlignmentCenter);
      fmt.SetFormatFlags(StringFormatFlagsNoWrap|StringFormatFlagsNoClip);
      Label label{};
      if(!narrow&&size>0&&size<=19){
         // Rasterize the real bold face once. Outlining every string with a path
         // is particularly costly for an uncached first page of Korean names.
         REAL px=size+increase;
         const int n=int(text.size());
         auto& base=faces[size];
         if(!base)base=std::make_unique<Font>(family,px,FontStyleBold,UnitPixel);
         auto& natural=*base;
         if(natural.GetLastStatus()!=Ok)return false;
         if((n+1)*px>r.w-2){
            RectF extent{};
            if(g.MeasureString(text.c_str(),n,&natural,PointF(0,0),&fmt,&extent)==Ok&&extent.Width>r.w-2)
               px*=(r.w-2)/extent.Width;
         }
         label.w=std::min(r.w,int(ceil((n+1)*px))+4);
         label.h=std::min(r.h,int(ceil(px*1.8f))+4);
         label.x=align==1?(r.w-label.w)/2:align==2?r.w-label.w:0;
         label.y=(r.h-label.h)/2;
         label.ink=std::make_unique<Bitmap>(label.w,label.h,PixelFormat32bppPARGB);
         if(label.ink->GetLastStatus()!=Ok)return false;
         {
            Graphics p(label.ink.get());
            p.Clear(Color(0u));p.SetTextRenderingHint(TextRenderingHintAntiAlias);
            SolidBrush fill{Color(tint)};
            std::unique_ptr<Font> fitted;
            if(px!=size+increase)fitted=std::make_unique<Font>(family,px,FontStyleBold,UnitPixel);
            // Keep original alignment for the full label, even in a cropped bitmap.
            RectF box(float(-label.x),float(-label.y),float(r.w),float(r.h));
            auto face=fitted?fitted.get():&natural;
            if(p.DrawString(text.c_str(),n,face,box,&fmt,&fill)!=Ok)return false;
            // Cover the antialiased edge a second time for reinforced numerals and names.
            p.DrawString(text.c_str(),n,face,box,&fmt,&fill);
         }
      }else{
         // Extend the layout on both sides without shifting the intended anchor.
         // Fit exceptional names from the entire outline instead of dropping glyphs.
         constexpr REAL pad=4096.f;
         RectF box(align==1?-pad:align==2?-2*pad:0,-128.f,REAL(r.w)+2*pad,REAL(r.h)+256.f);
         GraphicsPath path;
         if(path.AddString(text.c_str(),int(text.size()),family,FontStyleBold,size+increase,box,&fmt)!=Ok)return false;
         if(!path.GetPointCount())return true;
         RectF bounds{};
         if(path.GetBounds(&bounds)!=Ok||bounds.Width<=0||bounds.Height<=0)return false;
         REAL fit=std::min({1.f,(r.w-2.f)/bounds.Width,(r.h-2.f)/bounds.Height});
         const REAL w=bounds.Width*fit,h=bounds.Height*fit;
         REAL x=fit==1.f?bounds.X:align==1?(r.w-w)/2:align==2?r.w-w-1.f:1.f;
         REAL y=bounds.Y+(bounds.Height-h)/2;
         x=std::clamp(x,1.f,std::max(1.f,r.w-w-1.f));
         y=std::clamp(y,1.f,std::max(1.f,r.h-h-1.f));
         label.x=std::max(0,int(floor(x))-2);label.y=std::max(0,int(floor(y))-2);
         label.w=std::min(r.w,int(ceil(x+w))+2)-label.x;
         label.h=std::min(r.h,int(ceil(y+h))+2)-label.y;
         Matrix tr(fit,0,0,fit,x-fit*bounds.X-label.x,y-fit*bounds.Y-label.y);
         if(path.Transform(&tr)!=Ok)return false;
         label.ink=std::make_unique<Bitmap>(label.w,label.h,PixelFormat32bppPARGB);
         if(label.ink->GetLastStatus()!=Ok)return false;
         {
            Graphics p(label.ink.get());
            p.Clear(Color(0u));p.SetSmoothingMode(SmoothingModeAntiAlias);
            SolidBrush fill{Color(tint)};
            Pen stroke(Color(tint),std::clamp((size-12)*.034f,.16f,.62f)*fit);
            stroke.SetLineJoin(LineJoinRound);
            if(p.FillPath(&fill,&path)!=Ok||p.DrawPath(&stroke,&path)!=Ok)return false;
         }
      }
      while(!order.empty()&&(bytes+label.cost()>12*1024*1024||order.size()>=1536)){
         auto victim=labels.find(order.front());order.pop_front();
         bytes-=victim->second.cost();labels.erase(victim);
      }
      bytes+=label.cost();
      it=labels.emplace(std::move(key),std::move(label)).first;
      order.push_back(it->first);
      it->second.recent=std::prev(order.end());
   }else{
      order.splice(order.end(),order,it->second.recent);
   }
   const auto& l=it->second;
   return g.DrawImage(l.ink.get(),r.x+l.x,r.y+l.y,0,0,l.w,l.h,UnitPixel)==Ok;
 }
 void reset(){for(auto& f:faces)f.reset();order.clear();labels.clear();bytes=0;}
};
inline Store cache;
}

