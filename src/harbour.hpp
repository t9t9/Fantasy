#pragma once
#include "town.hpp"

struct Harbour:Town {
    std::vector<std::pair<V,float>> wheels;
    Range paddle;
    void waterMill() {
        line(-Z*1.7f,Z*1.7f,.38f,teak,Wood,14);
        for(float s:{-1.f,1.f}){
            V p=Z*1.21f*s;
            ring(p,X,Y,3.03f,.136f,teak,Wood,64);
            ring(p,X,Y,2.83f,.08f,gold,Brass,64);
            ring(p,X,Y,1.46f,.11f,bronze,Copper);
            rod(p-Z*.41f,p+Z*.41f,.58f,.58f,bronze,Copper,18);
            ring(p+Z*(s*.43f),X,Y,.42f,.101f,gold,Brass);
            for(int i=0;i<12;i++){
                V a=rotation(0,0,i*pi/6).x;
                line(p,p+a*3.32f,.095f,teak,Wood);
                ell(p+a*2.86f+Z*s*.13f,{.107f,.107f,.107f},gold,Brass,7,4);
            }
        }
        for(int i=0;i<24;i++){
            Basis b=rotation(0,0,i*pi/12);
            box(b.x*3.16f,{.63f,.11f,2.45f},teak,Wood,b);
            box(b.x*3.451f,{.078f,.13f,2.6f},bronze,Copper,b);
        }
    }
    void market(V p,Basis b,int i){
        V x=b.x,z=b.z;
        Rand pick{unsigned(77281+i*194)};
        for(float t:{-1.f,1.f}){
            V a=p-x*6.77f+z*(t*3.83f);
            line(a,a+Y*2.44f,.062f,teak,Wood);
            rod(a+Y*1.72f,a+Y*2.12f,.184f,.15f,lamp,Light);
            line(a+Y*2.07f,a+Y*2.12f,.204f,gold);
            line(a+Y*1.67f,a+Y*1.73f,.21f,iron);
        }
        V shop=p-x*6;
        box(shop+Y*.48f,{1.2f,.956f,6.9f},teak,Wood,b);
        for(int k=0;k<5;k++){
            V q=shop+Y+z*(1.37f*(k-2));
            V color=rgb(std::array<unsigned,5>{0xe24327,0x91b52b,0xe68621,0x782946,0xecb533}[(k+i)%5]);
            box(q,{1.2f,.26f,1.31f},rgb(0x9c653d),Wood,b);
            for(int j=0;j<22;j++) {
                V r=q+x*pick(-.45f,.45f)+z*pick(-.55f,.55f)+Y*pick(.14f,.28f);
                ell(r,{.126f,.131f,.126f},color*pick(.74f,1.3f),Stucco,5,3);
            }
        }
        for(int j=0;j<3;j++) {
            V q=p-x*pick(8.f,9.2f)+z*(j*.75f+1.98f);
            float r=pick(.36f,.64f);
            rod(q,q+Y*r*1.94f,r*.91f,r,teak,Wood,11);
            for(float u:{.15f,.8f,1.81f})ring(q+Y*r*u,X,Z,r,.052f,iron,Iron,11);
        }
        if(i==0||i==4){
            V center=p-x*12.42f+Y*.658f;
            wheels.emplace_back(center,atan2f(-x.x,-x.z));
            line(center,center+x*3,.47f,iron,Iron);
            solid(center,3,3.45f,-3.f);
        }
    }
    void conduit(V a,V b,float r) {
        V d=b-a;
        rod(a,b,r,r,bronze,Copper,14);
        for(float t:{.04f,.36f,.84f,.977f}){
            V q=a+d*t;
            rod(q,q+norm(d)*r*.27f,r*1.17f,r*1.17f,gold,Brass,14);
        }
    }
    void boiler(V center,float r,float yaw) {
        Basis b=rotation(yaw);
        V front=b.z,side=b.x;
        V p=center;
        // Sealed copper drum, windows, a manifold and two banks of chimney flues.
        rod(p-Y*r,p+Y*r*.59f,r*.96f,r,rgb(0x8b452b),Copper,40);
        ell(p+Y*r*.6f,{r,r*.81f,r},bronze,Copper,40,15);
        ell(p-Y*r,{r*.96f,r*.48f,r*.96f},iron,Iron,32,10);
        for(float t:{-.96f,-.83f,-.26f,.13f,.52f,.71f}){
            ring(p+Y*r*t,X,Z,r*(.997f+t*.02f),r*.028f,gold,Brass,44);
            for(int j=0;j<24;j++){
                V a=p+Y*r*t+dir(tau*j/24)*r*(1.027f+t*.02f);
                ell(a,V{1,1,1}*r*.027f,bronze,Brass,5,3);
            }
        }
        for(int i=0;i<12;i++){
            V d=dir(tau*i/12),a=p+d*r*.983f+Y*r*.314f;
            rod(a-d*.08f,a+d*r*.104f,r*.113f,r*.112f,i%3?iron:lamp,i%3?Iron:Light,16);
            ring(a+d*r*.107f,cross(Y,d),Y,r*.129f,r*.031f,gold,Brass,19);
        }
        for(float s:{-1.f,1.f}){
            V q=p+side*r*s*.761f+front*r*.8f;
            conduit(q-Y*r*.72f,q+Y*r*.54f,r*.096f);
            conduit(q-Y*r*.72f,q-Y*r*.72f-front*r*.63f,r*.096f);
            ell(q-Y*r*.72f,V{1,1,1}*r*.116f,bronze,Copper);
            V a=p+side*r*s*.638f-front*r*.19f+Y*r*1.07f;
            V top=a+Y*r*(1.23f+s*.37f)+side*r*.33f*s;
            conduit(a,top,r*.115f);
            rod(top,top+Y*.46f,r*.145f,r*.188f,iron,Iron,19);
            vents.push_back(top);
        }
        for(int j=0;j<4;j++) {
            float y=(j*.133f-.77f)*r;
            ring(p+Y*y,front,side,r*1.023f,r*.051f,j%2?bronze:gold,Brass,37);
        }
    }
    Range viaduct(V a,V b,int arches){
        V x=norm(b-a),z=cross(x,Y);
        float len=(b-a).length(),span=len/arches;
        Basis axes{x,Y,z};
        begin();
        box((a+b)*.5f,{len,1.11f,4.78f},rgb(0x856e4f),Stone,axes);
        for(float s:{-1.f,1.f})line(a+Y+z*s*2.34f,b+Y+z*s*2.34f,.13f,iron,Iron);
        for(int j=0;j<=arches;j++){
            V p=a+x*(span*j);
            box(p-Y*p.y*.51f,{2.7f,p.y*1.06f,5.24f},rgb(0xb39c7c),Stone,axes);
            if(j==arches)break;
            for(float s:{-1.f,1.f}){
                V q=p+z*s*2.25f;
                for(int i=0;i<16;i++){
                    float t=pi*i/16;
                    auto edge=[&](float a){return q+x*(span*.5f*(1-cosf(a)))-Y*(span*.5f*(1-sinf(a))+.83f);};
                    V u=edge(t),v=edge(t+pi/16);
                    face(u,v,v+Y*(p.y-v.y),u+Y*(p.y-u.y),rgb(0xb79872),Stone,z*s);
                    line(u,v,.326f,bone,Stone);
                    if(i%3==0){V post=q+x*(span*i/16);line(post,post+Y,.06f,iron,Iron);}
                }
            }
            solid(p,2.16f,1,-p.y);
            for(int i=1;i<6;i++)solid(p+x*(span*i/6),2.5f,1,-2.52f);
        }
        return end((a+b)*.5f,len);
    }
};
