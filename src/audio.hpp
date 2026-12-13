#pragma once
#include <mmsystem.h>
#include "core.hpp"

// Short, continuously streamed 48 kHz buffers. No external samples or audio thread.
struct Sound {
    static constexpr int rate=48000,frames=1200;
    struct Block {WAVEHDR header{};int16_t samples[frames*2]{};};
    HWAVEOUT handle=nullptr;
    Block queue[5]{};
    Rand random{732113};
    uint64_t tick=0;
    float wind=0,swell=0,prop=0,gain=0,velocity=0,level=0;
    struct Bell {float hz=0,age=0,amp=0,pan=0;} bells[32];
    unsigned next=0;
    void init(){
        WAVEFORMATEX fmt{WAVE_FORMAT_PCM,2,rate,rate*4,4,16,0};
        if(waveOutOpen(&handle,WAVE_MAPPER,&fmt,0,0,CALLBACK_NULL)!=MMSYSERR_NOERROR){handle=nullptr;return;}
        for(auto& b:queue){
            b.header.lpData=(char*)b.samples;b.header.dwBufferLength=sizeof(b.samples);
            waveOutPrepareHeader(handle,&b.header,sizeof(WAVEHDR));
        }
    }
    void bell(float hz,float amp,float delay=0.f,float pan=0.f){
        bells[next++%32]={hz,-delay,amp,pan};
    }
    void ding(unsigned gate,bool clear){
        static const float notes[]={392,493.88f,587.33f,659.26f,784,987.77f,880,659.26f,493.88f,587.33f,739.99f,784};
        float n=notes[(gate+11)%12];
        bell(n,.142f);bell(n*1.5f,.081f,.12f,-.2f);
        if(clear)bell(n*2,.053f,.231f,.21f);
        if(gate==12) {
            bell(196,.20f,.21f);bell(293.66f,.18f,.45f);bell(392,.14f,.62f);
            bell(493.88f,.125f,.802f);bell(587.33f,.13f,.99f);bell(784,.15f,1.38f);
        }
    }
    void pump(bool audible,float speed,bool paused){
        if(!handle)return;
        for(auto& b:queue){
            auto& h=b.header;if(h.dwFlags&WHDR_INQUEUE)continue;
            mix(b,audible,speed,paused);
            waveOutWrite(handle,&h,sizeof(h));
        }
    }
    void mix(Block& b,bool audible,float speed,bool paused) {
            for(int i=0;i<frames;i++,tick++){
                // A slow, original four-chord music-box loop with stereo overtones.
                if(tick%22200==0){
                    static constexpr float chords[4][5]={
                        {146.83f,220,293.66f,369.99f,440},{123.47f,185,246.94f,293.66f,369.99f},
                        {98,146.83f,196,246.94f,293.66f},{110,164.81f,220,293.66f,329.63f}};
                    static constexpr int arp[]={0,2,3,1,4,3,2,1,0,1,3,2,4,2,3,1};
                    unsigned k=unsigned(tick/22200);
                    auto chord=chords[(k/16)%4];
                    bell(chord[arp[k%16]],.037f,0,k%2?.26f:-.26f);
                    if(k%8==0)bell(chord[0]*.5f,.057f);
                    if(k%8==2||k%8==5)bell(chord[3+(k/8)%2]*2,.019f,.024f,.24f);
                }
                velocity+=(speed-velocity)*.00048f;
                float n=random.f()-.5f;
                wind+=(n-wind)*.044f;swell+=(n-swell)*.006f;
                prop+=(34+velocity*1.5f)*tau/rate;if(prop>tau)prop-=tau;
                float wave=(wind*.126f+swell*.47f+sinf(prop)*.009f+sinf(2*prop)*.004f)*(.24f+velocity*.054f);
                float l=wave,r=wave;
                for(auto &v:bells)if(v.amp>.00001f){
                    float t=v.age;v.age+=1.f/rate;
                    if(t<0)continue;
                    float z=t*tau*v.hz;
                    float a=v.amp*std::min(1.f,t*105)*(sinf(z)+sinf(2.003f*z)*.241f+sinf(3.01f*z)*.078f);
                    v.amp*=.999963f;
                    l+=a*(1-v.pan);r+=a*(1+v.pan);
                }
                float goal=audible?(paused?.18f:.77f):0;
                gain+=(goal-gain)*.001f;
                b.samples[i*2]=int16_t(std::clamp(l*gain,-1.f,1.f)*32760);
                b.samples[i*2+1]=int16_t(std::clamp(r*gain,-1.f,1.f)*32760);
            }
    }
    ~Sound(){
        if(!handle)return;
        waveOutReset(handle);
        for(auto &q:queue)waveOutUnprepareHeader(handle,&q.header,sizeof(WAVEHDR));
        waveOutClose(handle);
    }
};
