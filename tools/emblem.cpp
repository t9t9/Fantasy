#include <windows.h>
#include <cmath>
#include <cstdio>
#include <cstdint>
#include <algorithm>
#pragma pack(push,1)
struct Icon {
    uint16_t reserved=0,type=1,count=1;
    uint8_t w=64,h=64,colors=0,z=0;
    uint16_t planes=1,bits=32;
    uint32_t bytes=40+64*64*4+512,offset=22;
    BITMAPINFOHEADER bitmap{40,64,128,1,32,0,64*64*4,0,0,0,0};
    uint32_t rgb[4096]{};
    uint8_t mask[512]{};
};
#pragma pack(pop)
int main(){
    Icon ico;
    for(int j=0;j<64;j++)for(int i=0;i<64;i++){
        float x=i-31.5f,y=j-31.5f,r=sqrtf(x*x+y*y),a=atan2f(y,x);
        if(r>31.5f)continue;
        uint32_t c=0xff103b40;
        if((r>27&&r<30)||(r>21&&r<22.5f)||(cosf(a*12)>.91f&&r>23&&r<27))c=0xffe5ac55;
        if(fabsf(x)*.45f+fabsf(y)*.19f<4||fabsf(y)*.52f+fabsf(x)*.225f<4)c=0xffffda90;
        if(r<6)c=0xff9e4422;
        if(r<3)c=0xfffff7d3;
        ico.rgb[i+j*64]=c;
    }
    auto f=fopen("build/aurelia.ico","wb");if(!f)return 1;
    fwrite(&ico,1,sizeof(ico),f);
    return fclose(f);
}
