#pragma once
#include <objidl.h>
#include <gdiplus.h>
#include "renderer.hpp"
struct Drawing {
    ULONG_PTR key=0;
    Drawing(){
        Gdiplus::GdiplusStartupInput input;
        if(Gdiplus::GdiplusStartup(&key,&input,nullptr)!=Gdiplus::Ok)throw std::runtime_error("GDI+ initialization");
    }
    ~Drawing(){Gdiplus::GdiplusShutdown(key);}
};
inline void capture(Renderer& gpu,const wchar_t *name) {
    auto p=gpu.readback();
    CLSID pngId={0x557cf406,0x1a04,0x11d3,{0x9a,0x73,0x00,0x00,0xf8,0x1e,0xf3,0x2e}};
    Gdiplus::Bitmap b(gpu.W,gpu.H,gpu.W*4,PixelFormat32bppARGB,p.data());
    if(b.Save(name,&pngId,nullptr)!=Gdiplus::Ok)throw std::runtime_error("PNG output");
}
inline Camera follow(const Flight& f,float aspect,float yaw,float zoom,float pitch=0){
    float heading=f.yaw+yaw;
    float elevation=.29f+pitch;
    V p=f.p-dir(heading)*cosf(elevation)*zoom+Y*(sinf(elevation)*zoom);
    p.y=std::max(1.4f,p.y);
    return {p,rotation(heading,.204f-elevation+f.vy*.008f,f.bank*.115f),.515f+f.speed*.0017f,aspect};
}
