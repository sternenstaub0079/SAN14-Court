#pragma once
// The font data stays in the read-only module resources. No Windows font registration.
// Only the rendering worker touches this collection, from startup to renderer shutdown.
namespace typography {
struct Collection {
 PrivateFontCollection local;
 std::unique_ptr<FontFamily> family;
 bool load(HINSTANCE module) {
    for(int id:{301,302}){
       const auto resource=FindResourceW(module,MAKEINTRESOURCEW(id),RT_RCDATA);
       if(!resource)return false;
       const DWORD bytes=SizeofResource(module,resource);
       const auto p=LockResource(LoadResource(module,resource));
       if(!p||!bytes||bytes>INT_MAX||local.AddMemoryFont(p,int(bytes))!=Ok)return false;
    }
    family=std::make_unique<FontFamily>(L"Gowun Batang",&local);
    return family->IsAvailable()&&family->IsStyleAvailable(FontStyleRegular)&&family->IsStyleAvailable(FontStyleBold);
 }
};
inline Collection* loaded=nullptr;
inline BYTE* shuSheet=nullptr;
inline bool init(HINSTANCE module){
 if(loaded)return true;
 auto data=FindResourceW(module,MAKEINTRESOURCEW(304),RT_RCDATA);
 if(data&&SizeofResource(module,data)==1440*810*4)shuSheet=(BYTE*)LockResource(LoadResource(module,data));
 auto faces=std::make_unique<Collection>();
 if(!faces->load(module))return false;
 loaded=faces.release();return true;
}
inline void shutdown(){lettering::cache.reset();delete loaded;loaded=nullptr;}
}
