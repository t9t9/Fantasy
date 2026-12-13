#include "../src/world.hpp"
#include <cstdlib>
static void expect(bool x,const char* msg){if(!x){printf("FAIL %s\n",msg);exit(1);}}
int main(){
    World w;w.make();
    printf("mesh %zu vertices / %zu triangles / %zu solids\n",w.v.size(),w.idx.size()/3,w.obstacles.size());
    for(auto i:w.idx)expect(i<w.v.size(),"index");
    for(auto &p:w.v)expect(std::isfinite(p.p.length()+p.n.length()+p.c.length()),"finite");
    Flight f{};postal_reset(&f);
    auto tick=[&](Controls c){postal_tick(&f,&c,w.obstacles.data(),uint32_t(w.obstacles.size()),dt);};
    for(int i=0;i<120;i++)tick({});
    expect(f.elapsed==0 && !f.running,"idle");
    tick({1,1,1});expect(f.speed>0 && f.turn>0 && f.vy>0,"manual control");
    f.p=w.obstacles[0].p;tick({});
    expect(f.crashes==1 && f.elapsed>3 && f.p.z==0,"recovery");
    for(unsigned fast:{0u,1u}){
        postal_reset(&f);f.assist=1;
        for(int i=0;i<180*120 && f.next<12;i++){
            auto n=f.next;auto p=f.p;
            tick({0,0,0,fast});
            if(n!=f.next)printf("gate %u at %.2fs score %u\n",f.next,f.elapsed,f.perfect);
            if(f.crashes){
                printf("collision %.1f %.1f %.1f\n",p.x,p.y,p.z);
                for(auto o:w.obstacles)if(fabsf(o.p.x-p.x)<o.r+2 && fabsf(o.p.z-p.z)<o.r+2) printf("solid %.1f %.1f %.1f r %.1f\n",o.p.x,o.p.y,o.p.z,o.r);
                break;
            }
        }
        expect(f.next==12 && f.crashes==0 && f.perfect>=8,"flyable course");
        auto end=f.elapsed;tick({1});expect(end==f.elapsed,"finish");
        f.free=1;tick({1});expect(f.speed>0,"free flight");
    }
    printf("PASS\n");
}
