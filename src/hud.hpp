#pragma once
#include "photo.hpp"
#include <memory>
enum class Screen { Cover,Flying,Pause,Delivered };
struct Session {
    Flight f{};
    Screen state=Screen::Cover;
    int quality=2;
    bool muted=false,clean=false,cockpit=false,info=false;
    float clock=0,orbit=0,elevation=0,zoom=19.5f,best=0,notice=0,guide=0,fps=0;
    std::wstring toast;
    int earned=0;
    Session(){postal_reset(&f);}
    bool finish()const{return f.next==12&&!f.free;}
    void start(bool free=false,bool assisted=false){
        postal_reset(&f);f.free=free;f.assist=assisted;
        clean=cockpit=false;state=Screen::Flying;
        orbit=elevation=notice=0;zoom=19.5f;guide=9;
    }
    void message(const wchar_t* value){
        toast=value;notice=1.96f;
    }
    void delivered(){
        state=Screen::Delivered;clean=cockpit=false;
        earned=f.perfect>=9&&f.crashes==0?3:f.perfect>=5?2:1;
        if(!f.assisted&&(best==0||f.elapsed<best))best=f.elapsed;
    }
    Camera camera(float aspect)const{
        if(state==Screen::Cover) {
            float a=.72f+.11f*sinf(clock*.113f);
            V p=f.p-dir(a)*14.6f+Y*(3.76f+.38f*sinf(clock*.49f));
            return {p,rotation(a-atanf(.34f*.46f*aspect),-.107f),.46f,aspect};
        }
        if(cockpit)return {f.p+Y*.21f+dir(f.yaw)*1.3f,rotation(f.yaw+orbit,-.02f-elevation+f.vy*.015f,f.bank*.39f),.58f,aspect};
        return follow(f,aspect,orbit,zoom,elevation);
    }
    float dim()const{
        if(state==Screen::Pause)return .69f;
        if(state==Screen::Delivered)return .51f;
        return 0;
    }
};

struct Overlay {
    using C=Gdiplus::Color;
    using Pt=Gdiplus::PointF;
    using Rect=Gdiplus::RectF;
    using Align=Gdiplus::StringAlignment;
    inline static const C cream=C(255,255,245,218),honey=C(255,255,206,125),ink=C(255,13,33,36);
    inline static const C faded=C(225,246,236,213);
    Gdiplus::Graphics* g=nullptr;
    float W,H;
    std::vector<unsigned char> pixels;
    void line(float x,float y,float a,float b,C c,float width=1.2f){
        Gdiplus::Pen pen(c,width);
        g->DrawLine(&pen,x,y,a,b);
    }
    void fill(float x,float y,float w,float h,C c){
        Gdiplus::SolidBrush b(c);g->FillRectangle(&b,x,y,w,h);
    }
    void shade(Rect r,C a,C b,float angle){
        Gdiplus::LinearGradientBrush brush(r,a,b,angle);
        brush.SetWrapMode(Gdiplus::WrapModeTileFlipXY);g->FillRectangle(&brush,r);
    }
    void circle(float x,float y,float r,C c,float width=1.24f){
        Gdiplus::Pen pen(c,width);g->DrawEllipse(&pen,x-r,y-r,2*r,2*r);
    }
    void diamond(float x,float y,float r,C c,bool filled){
        Pt v[]={{x,y-r},{x+r,y},{x,y+r},{x-r,y}};
        if(filled){Gdiplus::SolidBrush b(c);g->FillPolygon(&b,v,4);}
        else {Gdiplus::Pen pen(c,1.5f);g->DrawPolygon(&pen,v,4);}
    }
    // Text anchors refer to the optical centre of a line.
    void text(const std::wstring &s,float x,float y,float size,C c,int align=0,bool bold=false,
              const wchar_t *name=L"Malgun Gothic",bool shadow=true){
        Gdiplus::Font font(name,size,bold?Gdiplus::FontStyleBold:0,Gdiplus::UnitPixel);
        Gdiplus::StringFormat fmt(Gdiplus::StringFormat::GenericTypographic());
        fmt.SetAlignment(Align(align));fmt.SetLineAlignment(Gdiplus::StringAlignmentCenter);
        Gdiplus::SolidBrush b(c),dark(C(158,4,13,15));
        if(shadow)g->DrawString(s.c_str(),-1,&font,Pt{x+1.3f,y+2.f},&fmt,&dark);
        g->DrawString(s.c_str(),-1,&font,Pt{x,y},&fmt,&b);
    }
    void serif(const std::wstring& s,float x,float y,float size,C c=cream,int align=0){
        text(s,x,y,size,c,align,false,L"Georgia");
    }
    void wings(float x,float y,float s){
        circle(x,y,s*.71f,honey,1.75f);
        circle(x,y,s*.91f,honey,1.05f);
        for(int k=0;k<8;k++){
            float a=k*pi*.25f;
            line(x+cosf(a)*s*.71f,y+sinf(a)*s*.71f,x+cosf(a)*s*1.02f,y+sinf(a)*s*1.02f,honey);
        }
        diamond(x,y,s*.48f,honey,false);diamond(x,y,s*.21f,honey,true);
        for(float side:{-1.f,1.f}){
            for(int j=0;j<4;j++){
                float a=x+side*s*(1.06f-.021f*j),b=x+side*s*(2.63f-.33f*j),yy=y+s*(j*.19f-.23f);
                line(a,yy,b,yy,honey,s*.060f);line(b,yy,b+side*s*.125f,yy-s*.087f,honey,s*.060f);
            }
        }
    }
    static std::wstring num(int n){
        wchar_t str[32];swprintf(str,32,L"%02d",n);return str;
    }
    static std::wstring timer(float t){
        int t10=int(t*10.f);
        return num(t10/600)+L":"+num(t10/10%60)+L"."+std::to_wstring(t10%10);
    }
    void cover(const Session& s) {
        shade({-1,-1,W*.66f,H+2},C(215,5,18,22),C(0,6,25,26),0);
        shade({-1,H*.65f,W+2,H*.35f+1},C(0,3,17,19),C(163,1,15,18),90);
        float x=W*.246f,y=H*.33f;
        float scale=std::min(1.f,W/1830);
        wings(x,y-123,37);
        serif(L"AURELIA",x,y,145*scale,cream,1);
        text(L"노 을   우 편 선",x,y+109,32,honey,1,true);
        for(float a:{-1.f,1.f}){
            line(x+129*a,y+110,x+267*a,y+110,C(180,245,211,149));
            diamond(x+275*a,y+110,4,honey,true);
        }
        text(L"열두 개의 하늘문을 지나",x,y+202,25,cream,1);
        text(L"시계탑 항구에 마지막 편지를 전하세요.",x,y+244,25,cream,1);
        float w=396,b=H*.693f;
        fill(x-w/2,b-36,w,72,C(239,255,231,183));
        diamond(x-w/2+31,b,7,ink,false);
        text(L"항로 출발",x-27,b,27,ink,1,true,L"Malgun Gothic",false);
        text(L"ENTER",x+164,b+1,18,ink,2,true,L"Segoe UI",false);
        text(L"F   자동 항해",x-101,b+94,22,cream,1,true);
        line(x,b+84,x,b+106,C(127,248,225,194));
        text(L"E   자유 비행",x+103,b+94,22,cream,1,true);
        text(L"F11   전체 화면      M   "+std::wstring(s.muted?L"소리 켜기":L"음소거")+L"      ESC   종료",52,H-47,19,faded);
        serif(L"S K Y   P O S T     /     0 1",W-54,H-51,18,honey,2);
    }
    void pause(const Session& s) {
        float x=W/2;
        wings(x,134,32);
        text(L"잠시 정박 중",x,229,53,cream,1,true);
        line(x-343,300,x+343,300,C(149,255,220,154));
        std::wstring quality=s.quality==0?L"성능":s.quality==1?L"균형":L"울트라";
        std::wstring pairs[][2]={
            {L"W  /  S",L"가속  /  제동"},{L"A  /  D",L"왼쪽  /  오른쪽 선회"},
            {L"Space  /  Shift",L"상승  /  하강"},{L"Ctrl",L"고속 비행"},
            {L"F  /  R",L"자동 항해  /  직전 하늘문으로 복귀"},
            {L"마우스 끌기  /  휠",L"둘러보기  /  거리 조절"},
            {L"C  /  H  /  F12",L"시점 전환  /  화면 표시  /  사진 저장"},
            {L"1  ·  2  ·  3",L"화질 선택     "+quality},
            {L"F11  /  M",L"전체 화면  /  소리"},
        };
        for(int i=0;i<9;i++) {
            float y=355+i*54.f;
            text(pairs[i][0],x-318,y,23,honey,0,true);
            text(pairs[i][1],x+318,y,23,cream,2);
        }
        line(x-343,856,x+343,856,C(149,255,220,154));
        text(L"ESC   계속하기       ENTER   다시 시작       Q   첫 화면",x,932,23,cream,1,true);
    }
    void delivered(const Session& s){
        float x=W/2;
        wings(x,230,40);
        serif(L"A I R   M A I L     /     1 2   O F   1 2",x,326,21,honey,1);
        text(L"편지가 도착했습니다",x,425,65,cream,1,true);
        text(L"시계탑의 종소리가 온 항구에 울려 퍼집니다.",x,507,26,faded,1);
        for(int j=0;j<3;j++)diamond(x+(j-1)*51,604,14,honey,j<s.earned);
        std::wstring score=L"중심 통과  "+std::to_wstring(s.f.perfect)+L"  /  12      복귀  "+std::to_wstring(s.f.crashes)+L"회";
        text(score,x,675,25,cream,1,true);
        text((s.f.assisted?L"자동 항해 포함   ":L"비행 시간   ")+timer(s.f.elapsed)+
             (!s.f.assisted?L"      최고 기록   "+timer(s.best):L""),x,737,24,honey,1);
        line(x-337,810,x+337,810,C(149,255,220,154));
        text(L"ENTER   다시 도전        E   자유 비행        ESC   첫 화면",x,874,23,cream,1,true);
    }
    void navigation(const Session& s,const Camera& cam){
        const auto& f=s.f;
        shade({-1,-1,W+2,230},C(170,5,18,22),C(0,4,16,20),90);
        float u=53;
        auto section=f.free?L"자유 비행":f.next<4?L"바람꽃 정원":f.next<8?L"물안개 해협":L"시계탑 항구";
        bool compact=W<1400;
        if(!compact)wings(102,78,23);
        float left=compact?u:188;
        text(section,left,65,31,cream,0,true);
        if(!f.free){
            for(unsigned i=0;i<12;i++){
                float x=left+5+i*21.f+(i/4)*9;
                diamond(x,111,i==f.next?7.5f:5,i<=f.next?honey:faded,i<f.next);
            }
            text(num(f.next)+L" / 12",left+292,110,18,cream,0,true);
            serif(timer(f.elapsed),W/2,66,36,cream,1);
            if(f.assist)text(L"자동 항해",W/2,114,20,honey,1,true);
            Gate gate=postal_gate(f.next);
            V q=cam.project(gate.p);
            float d=(gate.p-f.p).length();
            bool on=fabsf(q.x)<.92f&&fabsf(q.y)<.84f&&q.z>0;
            int alt=std::lround(gate.p.y-f.p.y);
            if(!f.assist&&std::abs(alt)>=3){
                text(std::wstring(alt>0?L"상승   ":L"하강   ")+std::to_wstring(std::abs(alt))+L" m",W-55,146,23,honey,2,true);
            }
            if(on && d>15) {
                float y=(1-q.y)*H*.5f-gate.r*H/(2*cam.tanFov*q.z)-46;
                float x=(1+q.x)*W*.5f;
                if(y>146 && !(y<276 && fabsf(x-W*.5f)<182 && (s.notice>0||f.flash>0||f.impact>0))){
                    fill(x-49,y-18,98,36,C(147,6,22,22));
                    text(std::to_wstring(int(d+.5f))+L" m",x,y,22,cream,1,true);
                    diamond(x,y+29,5,honey,true);
                }
            }else if(!on){
                if(q.z<0)q={q.x<0?-1.f:1.f,0,1};
                float nx=q.x/(std::max(.001f,std::max(fabsf(q.x),fabsf(q.y))));
                float ny=q.y/(std::max(.001f,std::max(fabsf(q.x),fabsf(q.y))));
                float x=W*(.5f+.44f*nx),y=H*(.5f-.338f*ny);
                float a=atan2f(-ny,nx);
                circle(x,y,28,ink,6);circle(x,y,28,honey,2);
                for(int t:{-1,1})line(x+cosf(a)*13,y+sinf(a)*13,x+cosf(a+2.3f*t)*16,y+sinf(a+2.3f*t)*16,honey,4);
                text(std::to_wstring(int(d))+L" m",x,y+56,23,cream,1,true);
            }
        }else text(L"제한 없는 항로",left,109,19,honey);
        float r=W-54;
        serif(num(int(f.speed*3.6f+.5f)),r-198,66,42,cream,2);
        text(L"km/h",r-187,71,19,faded);
        line(r-117,45,r-117,86,C(160,245,217,170));
        serif(num(int(f.p.y+.5f)),r-36,66,42,cream,2);
        text(L"m",r-23,71,20,faded);
        if(s.info)text(std::to_wstring(int(s.fps+.5f))+L" FPS",r,123,19,honey,2,true);
        if(s.notice>0)text(s.toast,W/2,H*.215f,27,honey,1,true);
        else if(f.impact>0)text(L"항로 복귀     +3초",W/2,H*.215f,32,honey,1,true);
        else if(f.flash>0)text(f.combo>0?L"중심 통과    ·    가속":L"하늘문 통과",W/2,H*.215f,30,honey,1,true);
        if(s.guide>0||!f.running){
            shade({-1,H-190,W+2,191},C(0,3,13,16),C(186,3,18,21),90);
            text(f.free?L"W S   속도      A D   선회      Space   상승      Shift   하강      Esc   메뉴":
                L"W S   속도      A D   선회      Space   상승      Shift   하강      F   자동 항해      Esc   메뉴",
                W/2,H-53,22,cream,1,true);
        }else{
            text(L"ESC    메뉴",50,H-46,19,cream,0,true);
            if(!f.free)text(f.assist?L"F    수동 조종":L"F    자동 항해",W-51,H-46,19,cream,2,true);
        }
    }
    void upload(Renderer& r,const Session& s,const Camera& cam){
        pixels.resize(r.W*r.H*4);
        std::fill(pixels.begin(),pixels.end(),0);
        if(!(s.clean&&s.state==Screen::Flying)){
            Gdiplus::Bitmap canvas(r.W,r.H,r.W*4,PixelFormat32bppPARGB,pixels.data());
            Gdiplus::Graphics draw(&canvas);g=&draw;
            float scale=std::min(r.H/1080.f,r.W/1310.f);
            W=r.W/scale;H=r.H/scale;
            g->ScaleTransform(scale,scale);
            g->SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
            g->SetTextRenderingHint(Gdiplus::TextRenderingHintAntiAliasGridFit);
            if(s.state==Screen::Cover)cover(s);
            else if(s.state==Screen::Pause)pause(s);
            else if(s.state==Screen::Delivered)delivered(s);
            else navigation(s,cam);
            g->Flush(Gdiplus::FlushIntentionSync);
        }
        r.ctx->UpdateSubresource(r.hud.tex.Get(),0,nullptr,pixels.data(),r.W*4,0);
    }
};
