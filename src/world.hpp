#pragma once
#include "harbour.hpp"

struct World:Harbour {
    std::vector<Range> land,transparent;
    Range sea,ship,prop,gate,mill,airship,cloud,birds,glitter;
    std::vector<V> balloons;
    struct Stream {V p;float w,h;V d;};
    std::vector<Stream> streams;
    void tree(V p,float h,bool fine){
        V trunk=rgb(0x5d3924);
        V c=rgb(0x668133)*rng(.53f,1.29f);
        if(rng.f()<.077f)c=rgb(0xbb6528);
        V lean=dir(tau*rng.f())*.078f;
        rod(p-Y*.33f,p+(lean+Y*.76f)*h,h*.048f,h*.011f,trunk,Wood,6,false);
        if(rng.f()<.18f){
            for(int i=0;i<4;i++) {
                V a=p+Y*(h*(.16f+i*.164f));
                float r=(.194f-i*.031f)*h;
                rod(a,a+Y*h*(.58f-i*.064f),r,.015f,c*.45f,Leaf,10);
            }
            return;
        }
        for(int i=0;i<(fine?7:4);i++){
            V d=dir(i*2.39f)*rng(.14f,.3f);
            V a=p+(lean+d+Y*rng(.51f,.86f))*h;
            if(i==0)a=p+(lean+Y*.91f)*h;
            line(p+(lean*.51f+Y*rng(.26f,.49f))*h,a,h*.019f,trunk,Wood,4);
            float r=rng(.17f,.27f)*h;
            V color=c*rng(.58f,1.15f);
            // Interleaved leaf clusters use crown normals for soft canopy lighting.
            ell(a,{r,.86f*r,r},color*.73f,Leaf,6,4);
            for(int j=0;j<(fine?29:5);j++){
                V n=rng.ball(),q=a+n*r;
                V x=norm(cross(n,Z))*rng(.22f,.51f)*r,y=cross(x,n);
                rect(q,x,y,color*(.82f+.42f*n.y),Leaf,n);
            }
        }
    }
    void cliff(V p,float radius,float depth,int n,int rows,float seed,bool floating) {
        uint32_t k=uint32_t(v.size());
        V tint=rgb(0x796555)*rng(.68f,1.28f);
        for(int j=0;j<=rows;j++){
            float t=float(j)/rows;
            for(int i=0;i<=n;i++){
                float a=tau*(i%n)/n;
                V d=dir(a);
                float f=postal_rock(seed,d.x,t*1.5f,d.z),g=postal_rock(seed+17,d.x,0,d.z);
                float r=(.983f+g*.46f+f*1.17f)*(floating?powf(std::max(0.f,1.f-t*t*.94f),.71f):1+t*.38f);
                float y=t*depth+f*radius*.22f;
                if(j==0){r=.966f+g*.21f;y=0;}
                V pos=p+d*(radius*r)-Y*y;
                V col=tint*rng(.88f,1.12f)*(.95f+f*.95f-t*.36f);
                if(t<.06f+g*.29f)col=rgb(0x545726);
                pt(pos,d,col,Stone);
            }
        }
        for(int j=0;j<=rows;j++)for(int i=0;i<=n;i++){
            auto a=k+j*(n+1);
            V d=v[a+(i+1)%n].p-v[a+(i+n-1)%n].p;
            V b=v[a+i+(j==rows?0:n+1)].p-v[a+i-(j==0?0:n+1)].p;
            v[a+i].n=norm(cross(b,d));
        }
        grid(k,n,rows);
        auto bottom=pt(p-Y*(depth+.06f*radius),-Y,tint*.35f,Stone);
        for(int i=0;i<n;i++)tri(bottom,k+rows*(n+1)+i,k+rows*(n+1)+i+1);
        // A low grassy crown closes over the actual eroded rim.
        uint32_t cap=uint32_t(v.size());
        for(int j=0;j<=9;j++)for(int i=0;i<=n;i++){
            float t=j/9.f;
            V pos=p+(v[k+i].p-p)*t;
            pos.y+=radius*t*(1-t)*.115f*(1+.25f*sinf(t*10+i*tau/n*6));
            pt(pos,Y,rgb(0x798e32)*rng(.75f,1.12f),Grass);
        }
        grid(cap,n,9);
        if(floating) {
            for(int i=0;i<n/3;i++){
                V d=dir(tau*rng.f());
                float t=rng(.12f,.67f),r=radius*rng(.048f,.17f);
                V a=p+d*radius*(1-t*t)*.9f-Y*depth*(t-.09f);
                rod(a,a-Y*r*rng(1.6f,3.7f)-d*r*.7f,r,r*.16f,tint*rng(.48f,.88f),Stone,7);
            }
            for(int i=0;i<n/2;i++){
                V a=p+dir(tau*rng.f())*radius*rng(.15f,.71f)-Y*depth*.43f;
                float step=depth*rng(.051f,.097f),offset=rng(0,tau);
                for(int j=0;j<11;j++){
                    V b=a+V{cosf(j*.92f+offset)*.27f,-1,sinf(j*1.36f)*.25f}*step;
                    line(a,b,radius*(.0041f-.00033f*j),iron,Wood,4);a=b;
                }
            }
        }
    }
    // kind 0 orchard, 1 harbour citadel, 2 mill, 3 lighthouse, 4 houses, 5 high wilderness
    void island(V p,float r,int kind,bool floating=true,bool fine=true) {
        begin();
        float depth=floating?r*rng(.86f,1.48f):p.y+8.f;
        cliff(p,r,depth,fine?128:40,fine?52:15,rng(1,160),floating);
        solid(p,r*.981f,1.22f,-depth*.7f);
        if(floating)solid(p-Y*(depth*.7f),r*.55f,0,-depth*.32f);
        if(kind==1) {
            city(p,r);
            if(floating){
                boiler(p+dir(pi+.57f)*(.884f*r)+Y*.114f*r,.204f*r,pi+.6f);
                boiler(p+dir(pi-.32f)*(.943f*r)+Y*.093f*r,.131f*r,pi-.32f);
                for(int k=0;k<3;k++)ring(p-Y*(r*(.051f+k*.043f)),X,Z,r*1.009f,r*.014f,k==1?verdigris:bronze,Copper,120);
            }else{
                boiler(p+dir(1.62f)*(.851f*r)+Y*.138f*r,.238f*r,1.62f);
            }
        }
        if(kind==2)tower(p-Z*r*.264f,r*.137f,r*.697f,2);
        if(kind==3)tower(p,r*.17f,r*.97f,0);
        if(kind==4||kind==2||kind==3) {
            int num=kind==4?9:4;
            for(int i=0;i<num;i++){
                float a=i*tau/num;
                V q=p+dir(a)*r*.55f;
                float w=std::min(7.5f,r*(kind==2?.179f:.325f));
                house(q,w,w*rng(.96f,1.82f),w*1.18f,a,fine);
            }
        }
        int trees=fine?int(std::min(47.f,r*1.47f)):int(std::min(14.f,r*.5f));
        for(int i=0;i<trees;i++){
            float a=rng(0,tau);
            float rad=rng(kind==1?.812f:.21f,.93f);
            if(kind==2 && cosf(a)<-.64f)continue;
            float h=std::min(r*.58f,10.4f)*rng(.29f,1.06f);
            V q=p+dir(a)*rad*r;
            tree(q,h,fine);
            if(h>3.5f)solid(q,h*.18f,h*.91f);
        }
        if(kind==0||kind==5)tree(p,std::min(15.f,r*.72f),fine);
        if(fine)for(int i=0;i<145;i++){
            V d=dir(rng(0,tau));V q=p+d*rng(.83f,.994f)*r;
            float s=rng(.31f,1.38f);
            ell(q,{s,.83f*s,s},rgb(0x486329)*rng(.47f,1.44f),Leaf,7,5);
            if(i%4==0)for(int j=0;j<16;j++){
                V n=rng.ball();
                ell(q+n*s,{.118f,.118f,.118f},j%3?rgb(0xfa6759):bone,Flower,4,3);
            }
        }
        if(fine && p.y>9 && kind!=5) {
            V d=dir(pi+rng(-.92f,.92f));
            streams.push_back({p+d*r*.926f,r*.119f,std::min(p.y+1,r*1.8f),d});
            V t=dir(pi+.91f);
            streams.push_back({p+t*r*.92f,r*.064f,std::min(p.y+1,r*1.57f),t});
        }
        land.push_back(end(p,r*2.87f+13));
    }
    void waterfall(const Stream& s){
        V x=cross(Y,s.d);
        for(int k=0;k<5;k++){
            auto start=uint32_t(v.size());
            for(int i=0;i<=28;i++){
                float t=i/28.f;
                V q=s.p+s.d*s.w*(sqrtf(t)*1.9f+.19f*k)-Y*(t*s.h-.13f)+x*(.061f*sinf(t*22+k)+.16f*t*sinf(t*11));
                for(int side:{-1,1})pt(q+x*(s.w*(side*(.32f+.28f*t)+(k-2)*.16f)),s.d,linen,Falls,(side+1)*.5f,t);
            }
            grid(start,1,28);
        }
    }
    void skiff(V p,float a){
        Basis b=rotation(a);
        ell(p,{1.66f,.95f,4.7f},teak,Wood,20,10,b);
        ring(p+Y*.36f,b.x*1.6f,b.z*4.48f,1,.101f,bone,Wood,30);
        line(p,p+Y*8,.13f,teak,Wood);
        for(float s:{-1.f,1.f}){
            V tip=p+b.z*(s*3.6f)+Y*1.5f;
            face(p+Y*7.85f,tip,p+Y*1.5f,p+Y*1.5f,s<0?linen:rgb(0xe68948),Fin,b.x);
            line(p+Y*7.85f,tip,.033f,iron);
        }
        solid(p,2.3f,7.7f);
    }
    void quay(V p,float a,int count){
        Basis b=rotation(a);
        begin();
        float L=count*9.6f;
        box(p-Y*2,{22,4,L},rgb(0x948678),Stone,b);
        solid(p,L*.35f,.1f,-3);
        for(int i=0;i<count;i++) {
            V q=p+b.z*((i+.5f)*9.6f-L*.5f);
            house(q+b.x*2,8.52f,rng(7,18),8.1f,a+pi*.5f);
            V post=q-b.x*10;
            line(post-Y*4,post+Y*4,.13f,iron);
            ell(post+Y*4,{.323f,.47f,.323f},lamp,Light);
            rod(post+Y*4.42f,post+Y*4.9f,.52f,.02f,bronze,Copper);
            if(i+1<count)festoon(post+Y*3.7f,post+Y*3.7f+b.z*9.6f);
            market(q,b,i);
            if(i%2==0)skiff(post-b.x*6-Y*2,a+.22f);
            for(int j=-4;j<4;j++){
                V u=q-b.x*3+b.z*float(j)+Y*3.5f;
                face(u,u+b.z,u+b.z-b.x*4-Y*1.2f,u-b.x*4-Y*1.2f,j%2?(i%3?verdigris:cherry):linen,Fin,Y);
            }
        }
        land.push_back(end(p,L+20));
    }
    void balloon(){
        auto k=uint32_t(v.size());
        for(int j=0;j<=32;j++){
            float u=j/32.f,b=pi*(u-.5f);
            for(int i=0;i<=96;i++){
                float a=i*tau/96;V d=dir(a);
                float r=cosf(b)*(1+.21f*sinf(b))*(1-.026f*cosf(12*a));
                pt(d*r+Y*sinf(b)*1.21f,norm(d*cosf(b)+Y*sinf(b)),bone,Silk,i/96.f,2*u-1);
            }
        }
        grid(k,96,32);
        for(float t:{-.56f,.12f,.58f})ring(Y*t*1.21f,X,Z,sqrtf(1-t*t)*(1+.21f*t),.016f,gold,Brass,48);
        for(int i=0;i<8;i++)line(dir(tau*i/8)*.79f-Y*.58f,dir(tau*i/8)*.199f-Y*1.69f,.009f,iron);
        rod(-Y*1.97f,-Y*1.65f,.204f,.258f,teak,Wood,12);
        ring(-Y*1.65f,X,Z,.253f,.022f,gold,Brass,20);
        ell(-Y*1.52f,{.082f,.221f,.082f},lamp,Light);
    }
    // Fold the distant shoreline into successive ridges. The low-water channel
    // stays navigable along the whole postal route, including the western turn.
    void shore(V center,float yaw,float width,float run,float coast) {
        Basis b=rotation(yaw);begin();
        const int cols=178,rows=73;
        int first=int(v.size());
        float seed=(yaw+1)*14.f;
        for(int j=0;j<=rows;j++)for(int i=0;i<=cols;i++){
            float x=width*(float(i)/cols-.5f),u=float(j)/rows;
            float shore=coast+54*sinf(.0073f*x+seed)+22*sinf(.027f*x+seed*.21f);
            float z=shore+run*u,f=postal_rock(seed,x*.0072f,z*.0072f,2);
            float h=-8+sat(u*7.5f)*(15+f*127+19*sinf(x*.011f+u*7)+u*85);
            V p=center+b.x*x+b.z*z+Y*h;
            V color=rgb(0x667535)*(.7f+f);
            if(h<3.4f)color=rgb(0x878265);
            if(h>64)color=rgb(0x545043);
            pt(p,Y,color,Mountain);
        }
        for(int j=0;j<=rows;j++)for(int i=0;i<=cols;i++){
            int k=first+i+j*(cols+1);
            V x=v[k+(i==cols?0:1)].p-v[k-(i?1:0)].p;
            V z=v[k+(j==rows?0:cols+1)].p-v[k-(j?cols+1:0)].p;
            v[k].n=norm(cross(z,x));
        }
        grid(first,cols,rows);
        for(int i=0;i<3100;i++){
            V p=v[first+rng.next()%((cols+1)*(rows+1))].p;
            if(p.y<2.f||p.y>83||i%3==0)continue;
            float h=rng(3,11);
            V c=rgb(0x475227)*rng(.53f,1.24f);
            for(int k=0;k<4;k++){
                V o=dir(k*1.87f)*(k?4.2f:0.f);
                ell(p+o+Y*h*.156f,{h*.59f,h*(.64f-.065f*k),h*.59f},c,Leaf,6,3);
            }
        }
        land.push_back(end(center,1600));
    }
    void meadow(V p,float r) {
        begin();
        V colors[]={rgb(0xef4e33),rgb(0xffbc34),bone,rgb(0xb4a7ff)};
        for(int j=0;j<6600;j++){
            float a=rng(0,tau),t=rng(.35f,.958f);
            V q=p+dir(a)*r*t;
            q.y+=r*t*(1-t)*.115f*(1+.25f*sinf(t*10+a*6));
            V tilt=dir(a+rng(0,2))*rng(.055f,.22f);
            V side=cross(Y,tilt)*.35f;
            V peak=q+Y*rng(.12f,.52f)+tilt;
            V col=rgb(0x81932a)*rng(.44f,1.32f);
            face(q-side,q+side,peak,peak,col,Grass,norm(Y+tilt*6));
            if((j%7)==0 && sinf(a*9+t*15)>.04f){
                V flower=colors[(int(a*4)+int(t*7))%4];
                ell(peak,{.085f,.062f,.085f},flower,Flower,4,3);
            }
        }
        land.push_back(end(p,r*1.1f));
    }
    void make(){
        v.reserve(4140000);idx.reserve(13400000);
        island({64,48,145},35,1);
        island({-53,61,97},21,2);
        island({-94,39,208},43,1,false);
        island({37,84,257},21,0);
        island({-66,76,314},27,3);
        island({80,47,318},31,4);
        island({-39,44,413},30,2);
        island({152,51,396},35,1);
        island({46,23,506},39,3,false);
        island({202,16,542},49,2,false);
        island({155,25,693},48,1,false);
        island({-10,11,589},34,4,false);
        island({62,22,757},34,2,false);
        island({-75,14,646},33,4,false);
        island({-146,38,819},41,2);
        island({-268,34,744},48,1,false);
        island({-201,26,677},23,3);
        island({-26,42,16},11,0);
        island({48,39,24},12,4);
        quay({161,2,584},-.38f,6);
        quay({60,2,582},pi-.48f,6);
        quay({67,2,700},-.97f,5);
        quay({-25,2,674},pi-.97f,5);
        for(int i=0;i<107;i++){
            float ang=rng(0,tau);
            float r=rng(4,29);V p=V{0,0,363}+dir(ang)*rng(294,693);
            p.y=rng(26,173);
            bool clear=true;
            for(int j=0;j<12;j++)if((postal_gate(j).p-p).length()<r+132)clear=false;
            if((p-V{0,55,0}).length()<185)clear=false;
            if(clear)island(p,r,5,true,false);
        }
        for(int i=0;i<45;i++){
            V p{rng(-330,340),rng(52,170),rng(90,910)};
            if(i<6)p=std::array<V,6>{{{-25,71,62},{30,73,101},{-34,95,181},{21,94,196},{-51,72,432},{87,51,635}}}[i];
            bool clear=true;for(int j=0;j<12;j++)if((postal_gate(j).p-p).length()<27)clear=false;
            if(clear)balloons.push_back(p);
        }
        land.push_back(viaduct({-103,13,620},{-90,13,693},5));
        land.push_back(viaduct({223,10,560},{164,10,689},9));
        begin();
        festoon({87,32,574},{152,32,608});
        festoon({85,31,580},{150,31,614});
        land.push_back(end({115,32,590},55));
        shore({0,0,375},pi*.5f,2360,773,258);
        shore({0,0,375},-pi*.5f,2360,773,364);
        shore({0,0,375},0,2090,753,566);
        shore({0,0,375},pi,2090,753,565);
        meadow({-53,61,97},21);meadow({37,84,257},21);meadow({48,39,24},12);
        meadow({46,23,506},39);meadow({-201,26,677},23);meadow({-26,42,16},11);
        begin();
        for(const auto& s:streams)waterfall(s);
        transparent.push_back(end());
        begin();rect({},X*2900,Z*2900,bone,Sea,Y);sea=end();
        begin();buildCourier(*this);ship=end();
        begin();propeller(*this);prop=end();
        begin();clockGate(*this);gate=end();
        begin();rotor();mill=end();
        begin();waterMill();paddle=end();
        begin();balloon();airship=end();
        begin();rect({},X,Y,linen,Steam,Z);cloud=end();
        begin();
        for(int i=0;i<90;i++){
            V p=rng.ball()*V{36,7,19};
            for(float s:{1.f,-1.f})face(p,p+X*.43f*s+Y*.19f,p+X*.81f*s,p+Z*.168f,linen,Bird,Y);
        }
        birds=end();
        begin();
        for(int j=0;j<450;j++){
            V p=rng.ball()*rng(2.f,44.f);
            rect(p,X*.024f,Y*.024f,lamp,Spark,Z);
        }
        glitter=end();
    }
};
