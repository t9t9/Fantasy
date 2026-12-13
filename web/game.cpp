#include "../src/world.hpp"
#define API(name) extern "C" __attribute__((export_name(#name)))
World w;
Flight f;
struct Synth {
    static constexpr int rate=48000,frames=2400;
    struct Block {int16_t samples[frames*2];} block;
    #include "sound.inc"
} audio;
API(mix) int16_t* mix(bool audible,bool paused){
    audio.mix(audio.block,audible,f.speed,paused);
    return audio.block.samples;
}
API(bell) void bell(float hz){audio.bell(hz,.11f);}
API(ding) void ding(){audio.ding(f.next,f.combo>0);}
Camera cam;
Gate route[12];
uint8_t noise[64*64*64];
struct Batch {
    uint32_t first,count,alpha;
    V p;
    Basis b;
    float scale,val,val2;
} list[4096],current;
static_assert(sizeof(Batch)==18*4 && sizeof(Camera)==14*4);
unsigned used;
void model(V p={},Basis b={},float s=1,float val=0,float val2=0){
    current={0,0,current.alpha,p,b,s,val,val2};
}
void draw(const Range& r){
    if(used>=std::size(list))__builtin_trap();
    current.first=r.first;current.count=r.count;list[used++]=current;
}
API(boot) uint32_t* boot(){
    w.make();
    postal_reset(&f);
    for(unsigned i=0;i<12;i++)route[i]=postal_gate(i);
    postal_volume(noise,sizeof noise);
    static uint32_t table[]={
        uintptr_t(w.v.data()),w.v.size(),uintptr_t(w.idx.data()),w.idx.size(),
        uintptr_t(&f),uintptr_t(route),uintptr_t(noise),uintptr_t(&cam),uintptr_t(list),
        w.ship.first,w.ship.count,w.land.size()
    };
    return table;
}
API(reset) void reset(){ postal_reset(&f); }
API(recover) void recover(){ postal_recover(&f); }
API(tick) void tick(float speed,float turn,float lift,unsigned boost){
    Controls input{speed,turn,lift,boost};
    postal_tick(&f,&input,w.obstacles.data(),w.obstacles.size(),dt);
}
API(terrain) unsigned terrain(){
    used=0;current={};model();
    for(auto& r:w.land)draw(r);
    return used;
}
#include "follow.inc"
API(view) unsigned view(float t,float aspect,int mode,float orbit,float elevation,float zoom,bool reflect){
    used=0;current={};
    bool hideShip=mode==2;
    if(mode==0){
        float a=.72f+.11f*sinf(t*.113f);
        V p=f.p-dir(a)*14.6f+Y*(3.76f+.38f*sinf(t*.49f));
        bool narrow=aspect<1.16f;
        cam={p,rotation(a-atanf((narrow?0.f:.34f)*.46f*aspect),narrow?-.40f:-.107f),narrow?.68f:.46f,aspect};
    }else if(hideShip){
        cam={f.p+Y*.21f+dir(f.yaw)*1.3f,rotation(f.yaw+orbit,-.02f-elevation+f.vy*.015f,f.bank*.39f),.58f,aspect};
    }else cam=follow(f,aspect,orbit,zoom,elevation);
    if(reflect){
        cam.p.y=-cam.p.y;
        cam.frame.x.y*=-1;cam.frame.y.y*=-1;cam.frame.z.y*=-1;
    }
    #include "view.inc"
    return used;
}
