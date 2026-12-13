#define _UNICODE
#include "renderer.hpp"
#include "hud.hpp"
#include "audio.hpp"
#include <windowsx.h>
#include <chrono>
#include <io.h>
#include <fcntl.h>
#include <memory>
#include <filesystem>
#include <cwchar>

using GameClock=std::chrono::steady_clock;
namespace fs=std::filesystem;
struct App {
    Renderer gpu;
    Session game;
    Overlay hud;
    Sound sound;
    HWND window=nullptr;
    bool drag=false,focused=true,maxed=false,quit=false,dirty=true,takePhoto=false;
    POINT cursor{};
    RECT regular{};
    bool keys[256]{};
    void fullscreen(){
        if(!maxed) {
            GetWindowRect(window,&regular);
            MONITORINFO m{sizeof(m)};GetMonitorInfoW(MonitorFromWindow(window,MONITOR_DEFAULTTONEAREST),&m);
            auto r=m.rcMonitor;SetWindowLongPtrW(window,GWL_STYLE,WS_POPUP|WS_VISIBLE);
            SetWindowPos(window,HWND_TOP,r.left,r.top,r.right-r.left,r.bottom-r.top,SWP_FRAMECHANGED);
        }else{
            SetWindowLongPtrW(window,GWL_STYLE,WS_OVERLAPPEDWINDOW|WS_VISIBLE);
            SetWindowPos(window,nullptr,regular.left,regular.top,regular.right-regular.left,regular.bottom-regular.top,SWP_FRAMECHANGED|SWP_NOZORDER);
        }
        maxed=!maxed;
    }
    void cover(){
        game.start();game.state=Screen::Cover;
    }
    void key(int k) {
        dirty=true;
        auto &s=game;
        if(k==VK_F11){fullscreen();return;}
        if(k=='M'){s.muted=!s.muted;s.message(s.muted?L"소리 꺼짐":L"소리 켜짐");return;}
        if(k>='1'&&k<='3'){
            s.quality=k-'1';s.message(k=='1'?L"화질  ·  성능":k=='2'?L"화질  ·  균형":L"화질  ·  울트라");return;
        }
        if(k==VK_F3){s.info=!s.info;return;}
        if(k==VK_F12){takePhoto=true;return;}
        switch(s.state){
        case Screen::Cover:
            if(k==VK_ESCAPE)quit=true;
            if(k==VK_RETURN||k=='W'||k=='F'||k=='E'||k==VK_SPACE) {
                s.start(k=='E',k=='F');sound.bell(523.25f,.1f);
            }
            return;
        case Screen::Pause:
            if(k==VK_ESCAPE||k=='P')s.state=Screen::Flying;
            if(k==VK_RETURN)s.start(s.f.free);
            if(k=='Q')cover();
            return;
        case Screen::Delivered:
            if(k==VK_RETURN)s.start();
            if(k=='E'){s.f.free=1;s.state=Screen::Flying;s.guide=5;}
            if(k==VK_ESCAPE||k=='Q')cover();
            return;
        case Screen::Flying:break;
        }
        if(k==VK_ESCAPE||k=='P')s.state=Screen::Pause;
        if(k=='H')s.clean=!s.clean;
        if(k=='C'){s.cockpit=!s.cockpit;s.orbit=s.elevation=0;}
        if(k=='R'){
            if(s.f.free){s.start(true);}else postal_recover(&s.f);
            s.orbit=s.elevation=0;
        }
        if(k=='F'){
            if(!s.f.free){s.f.assist^=1;s.message(s.f.assist?L"자동 항해 시작":L"수동 조종");}
            else s.message(L"자유 비행에서는 직접 조종하세요.");
        }
    }
    void click(int x,int y) {
        if(game.state==Screen::Cover) {
            float factor=std::min(gpu.H/1080.f,gpu.W/1310.f);
            float u=(x-gpu.W*.246f)/factor,v=(y-gpu.H*.693f)/factor;
            if(fabsf(u)<202 && fabsf(v)<42)key(VK_RETURN);
            else if(fabsf(u)<216&&v>60&&v<130)key(u<0?'F':'E');
        }else if(game.state==Screen::Flying){
            cursor={x,y};drag=true;SetCapture(window);
        }
    }
    LRESULT event(UINT m,WPARAM w,LPARAM l){
        int x=GET_X_LPARAM(l),y=GET_Y_LPARAM(l);
        switch(m) {
        case WM_GETMINMAXINFO:((MINMAXINFO*)l)->ptMinTrackSize={800,500};return 0;
        case WM_ERASEBKGND:return 1;
        case WM_CLOSE:quit=true;return 0;
        case WM_ACTIVATEAPP:
            focused=w!=0;
            if(!focused) {
                std::fill_n(keys,256,false);drag=false;
                if(game.state==Screen::Flying)game.state=Screen::Pause;
            }
            dirty=true;return 0;
        case WM_KEYDOWN:
            if(w<256){if(!keys[w] && !(l&(1LL<<30)))key(int(w));keys[w]=true;}return 0;
        case WM_KEYUP:if(w<256)keys[w]=false;return 0;
        case WM_LBUTTONDOWN:case WM_RBUTTONDOWN:click(x,y);return 0;
        case WM_LBUTTONUP:case WM_RBUTTONUP:drag=false;ReleaseCapture();return 0;
        case WM_CAPTURECHANGED:drag=false;return 0;
        case WM_MOUSEWHEEL:
            game.zoom=std::clamp(game.zoom-1.55f*GET_WHEEL_DELTA_WPARAM(w)/120.f,10.f,36.f);return 0;
        case WM_MOUSEMOVE:
            if(drag){
                game.orbit-=(x-cursor.x)*.0046f;
                game.elevation=std::clamp(game.elevation+(y-cursor.y)*.0039f,-.85f,1.11f);
                cursor={x,y};dirty=true;
            }
            return 0;
        }
        return DefWindowProcW(window,m,w,l);
    }
    Controls input()const{
        auto flag=[&](int a,int b){return keys[a]||keys[b]?1.f:0.f;};
        return {flag('W',VK_UP)-flag('S',VK_DOWN),flag('D',VK_RIGHT)-flag('A',VK_LEFT),
            flag(VK_SPACE,'E')-flag(VK_SHIFT,'Q'),unsigned(keys[VK_CONTROL])};
    }
    void step(Controls c){
        auto &s=game;
        if(s.state==Screen::Pause)return;
        s.clock+=dt;
        if(s.state==Screen::Cover){s.f.propeller+=dt*5;return;}
        if(s.state==Screen::Delivered){s.f.propeller+=dt*2.8f;return;}
        if(!drag){s.orbit*=.958f;s.elevation*=.958f;}
        auto &f=s.f;
        auto n=f.next,crashes=f.crashes;
        if(f.running)s.guide-=dt;
        s.notice-=dt;
        postal_tick(&f,&c,gpu.w.obstacles.data(),uint32_t(gpu.w.obstacles.size()),dt);
        if(n!=f.next){
            sound.ding(f.next,f.combo>0);dirty=true;
            if(s.finish())s.delivered();
        }
        if(crashes!=f.crashes){sound.bell(116.54f,.14f);dirty=true;}
    }
    void paint(bool refresh){
        auto &s=game;
        Camera cam=s.camera(float(gpu.W)/gpu.H);
        if(refresh||dirty)hud.upload(gpu,s,cam);
        dirty=false;
        Flight visual=s.f;
        if(s.state==Screen::Cover)visual.free=1;
        gpu.render(cam,visual,s.clock,s.dim(),s.cockpit);
    }
    void photo(){
        wchar_t path[32768]{};
        GetModuleFileNameW(nullptr,path,32768);
        auto folder=fs::path(path).parent_path()/L"Photos";
        SYSTEMTIME now;GetLocalTime(&now);
        wchar_t name[128];
        swprintf(name,128,L"Aurelia-%04d%02d%02d-%02d%02d%02d-%03d.png",now.wYear,now.wMonth,now.wDay,now.wHour,now.wMinute,now.wSecond,now.wMilliseconds);
        try{fs::create_directories(folder);capture(gpu,(folder/name).c_str());game.message(L"사진을 저장했습니다.");}
        catch(...){game.message(L"사진 폴더에 저장할 수 없습니다.");}
        takePhoto=false;dirty=true;
    }
    int soundtrack(){
        _setmode(_fileno(stdout),_O_BINARY);
        gpu.w.make();
        Sound::Block block;
        for(int i=0;i<67*120;i++){
            if(i==83*4)key('F');
            step({});
            if(i%3==0){
                sound.mix(block,true,game.f.speed,false);
                if(fwrite(block.samples,1,sizeof(block.samples),stdout)!=sizeof(block.samples))return 3;
            }
        }
        return game.state==Screen::Delivered?0:4;
    }
    int smoke(){
        auto send=[&](int k,bool down){
            SendMessageW(window,down?WM_KEYDOWN:WM_KEYUP,k,0);
        };
        auto press=[&](int k){send(k,true);send(k,false);};
        auto draw=[&](){paint(true);DX(gpu.swap->Present(0,0));};
        press(VK_RETURN);send('W',true);send(VK_SPACE,true);send('D',true);
        for(int i=0;i<60;i++)step(input());
        send('W',false);send(VK_SPACE,false);send('D',false);
        if(game.f.speed<5||game.f.p.y<56||game.f.yaw<=0)return 5;
        draw();press(VK_ESCAPE);
        auto stamp=game.f.elapsed;
        step(input());
        if(game.state!=Screen::Pause||game.f.elapsed!=stamp)return 6;
        draw();press(VK_ESCAPE);press('C');press('H');
        if(!game.clean||!game.cockpit)return 7;
        press('1');gpu.size(960,540,game.quality);draw();
        press('2');gpu.size(1200,720,game.quality);draw();
        press('3');press('R');press('C');press('H');press('F');
        gpu.size(1280,720,game.quality);draw();
        for(int i=0;i<120*68;i++)step(input());
        if(game.state!=Screen::Delivered||game.f.next!=12)return 8;
        draw();press('E');step(input());draw();
        if(game.state!=Screen::Flying||!game.f.free)return 9;
        press(VK_ESCAPE);press('Q');draw();
        if(game.state!=Screen::Cover)return 10;
        press(VK_ESCAPE);
        DestroyWindow(window);
        puts("PASS Windows input, manual flight, pause, both cameras, resize, presets, recovery, delivery, free flight, menu");
        return quit?0:11;
    }
    int play(HINSTANCE h,bool test=false){
        WNDCLASSW type{};
        type.hInstance=h;type.lpszClassName=L"AureliaGame";
        type.hCursor=LoadCursorW(nullptr,IDC_ARROW);type.hIcon=LoadIconW(h,MAKEINTRESOURCEW(101));
        type.lpfnWndProc=[](HWND window,UINT m,WPARAM w,LPARAM l)->LRESULT{
            auto self=reinterpret_cast<App*>(GetWindowLongPtrW(window,GWLP_USERDATA));
            if(m==WM_NCCREATE) {
                self=static_cast<App*>(((CREATESTRUCT*)l)->lpCreateParams);
                SetWindowLongPtrW(window,GWLP_USERDATA,(LONG_PTR)self);self->window=window;
            }
            return self?self->event(m,w,l):DefWindowProcW(window,m,w,l);
        };
        RegisterClassW(&type);
        RECT area{};SystemParametersInfoW(SPI_GETWORKAREA,0,&area,0);
        int width=std::min({1920L,area.right-area.left-64,(area.bottom-area.top-88)*16/9});
        RECT r{0,0,width,width*9/16};AdjustWindowRect(&r,WS_OVERLAPPEDWINDOW,FALSE);
        int winW=r.right-r.left,winH=r.bottom-r.top;
        window=CreateWindowW(type.lpszClassName,L"AURELIA  ·  노을 우편선",WS_OVERLAPPEDWINDOW,
            (area.right+area.left-winW)/2,(area.bottom+area.top-winH)/2,winW,winH,nullptr,nullptr,h,this);
        if(!window)throw std::runtime_error("CreateWindowW");
        gpu.init(window,width,width*9/16,game.quality);
        paint(true);DX(gpu.swap->Present(0,0));
        if(test)return smoke();
        ShowWindow(window,SW_SHOW);
        sound.init();
        auto prev=GameClock::now();float accum=0,uiAge=0,measure=0;int frames=0;
        while(!quit){
            MSG m;
            while(PeekMessageW(&m,nullptr,0,0,PM_REMOVE)){
                if(m.message==WM_QUIT)quit=true;
                TranslateMessage(&m);DispatchMessageW(&m);
            }
            if(quit)break;
            auto now=GameClock::now();float delta=std::chrono::duration<float>(now-prev).count();prev=now;
            GetClientRect(window,&r);
            if(r.right<64||r.bottom<64||IsIconic(window)){Sleep(45);continue;}
            if(r.right!=gpu.W||r.bottom!=gpu.H||game.quality!=gpu.quality){
                gpu.size(r.right,r.bottom,game.quality);dirty=true;
            }
            accum+=std::min(delta,.1f);uiAge+=delta;
            while(accum>=dt){step(input());accum-=dt;}
            sound.pump(!game.muted&&focused,game.f.speed,game.state==Screen::Pause);
            measure+=delta;++frames;
            if(measure>.6f){game.fps=frames/measure;frames=0;measure=0;}
            bool refresh=game.state==Screen::Flying&&!game.clean&&uiAge>.032f;
            paint(refresh);if(refresh)uiAge=0;
            if(takePhoto)photo();
            DX(gpu.swap->Present(1,0));
            if(!focused||game.state==Screen::Pause)Sleep(52);
        }
        DestroyWindow(window);
        return 0;
    }
    int preview(const std::wstring& mode,int width,int height){
        gpu.init(nullptr,width,height);
        bool film=mode==L"--film";
        if(film)_setmode(_fileno(stdout),_O_BINARY);
        if(mode==L"--benchmark"){
            game.start(false,true);paint(true);gpu.readback();
            auto begin=GameClock::now();
            for(int i=0;i<240;i++){
                step({});step({});paint(i%2==0);
            }
            gpu.readback();
            auto duration=std::chrono::duration<double>(GameClock::now()-begin).count();
            printf("%.1f FPS (%dx%d, 240 rendered frames, offscreen, no vsync)\n",240/duration,width,height);
            return 0;
        }
        const int stills[]={1,94,200,357,564,891,1157,1404,1491,1644,1860,1974};
        unsigned shot=0;
        for(int i=0;i<2010;i++){
            if(i==83)key('F');
            for(int stepIndex=0;stepIndex<4;stepIndex++)step({});
            if(film){
                paint(true);auto pixels=gpu.readback();
                if(fwrite(pixels.data(),1,pixels.size(),stdout)!=pixels.size())return 3;
            }else if(shot<sizeof(stills)/sizeof(int)&&i==stills[shot]){
                paint(true);
                auto name=L"Aurelia-"+Overlay::num(shot)+L".png";
                capture(gpu,name.c_str());
                printf("Frame %u gate %u\n",shot,game.f.next);shot++;
            }
        }
        return game.state==Screen::Delivered&&game.f.crashes==0?0:4;
    }
};
int wmain(int argc,wchar_t** argv){
    SetProcessDPIAware();
    try {
        Drawing system;
        auto app=std::make_unique<App>();
        if(argc>1){
            std::wstring mode=argv[1];
            if(mode==L"--smoke")return app->play(GetModuleHandleW(nullptr),true);
            if(mode==L"--audio")return app->soundtrack();
            if(mode==L"--film"||mode==L"--stills"||mode==L"--benchmark"){
                int w=argc>2?std::clamp(_wtoi(argv[2]),640,4096):1920;
                return app->preview(mode,w,w*9/16);
            }
        }
        return app->play(GetModuleHandleW(nullptr));
    }catch(std::exception& e){
        if(argc==1)MessageBoxA(nullptr,e.what(),"Aurelia",MB_ICONERROR);
        else fprintf(stderr,"%s\n",e.what());
        return 1;
    }
}
