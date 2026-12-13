#pragma once
#include "craft.hpp"

struct Town : Mesh {
    Rand rng;
    std::vector<Obstacle> obstacles;
    std::vector<V> mills,vents;
    void solid(V p,float r,float h,float bottom=0) {obstacles.push_back({p,r,bottom,h});}
    // A heavy timber frame with a pitched tiled roof, shutters, dormers, copper guttering.
    void house(V p,float w,float h,float d,float angle,bool fine=true){
        Basis b=rotation(angle); V x=b.x,z=b.z;
        V paint=rgb(0xf9e1bb)*rng(.68f,1.04f),roof=rng.f()<.57f?rgb(0x227477):rgb(0xbd4930);
        float pitch=w*rng(.39f,.68f);
        box(p+Y*(h*.45f),{w,h*1.1f,d},paint,Stucco,b);
        V top=p+Y*h;
        for(float s:{-1.f,1.f}) {
            V eave=top+x*(s*w*.56f)-Y*(pitch*.12f),ridge=top+Y*pitch;
            float l=d*.5f+.34f;
            face(eave-z*l,eave+z*l,ridge+z*l,ridge-z*l,roof,Roof,norm(x*(pitch*s)+Y*w*.5f));
            line(eave-z*l,eave+z*l,.092f,teak,Wood);
            V q=top+z*(d*.5f*s);
            face(q-x*w*.5f,q+x*w*.5f,q+Y*pitch,q+Y*pitch,paint,Stucco,z*s);
            line(q+Y*pitch,q,.075f,teak,Wood);
            line(q-x*w*.51f,q+x*w*.51f,.102f,teak,Wood);
            for(float t:{-1.f,1.f}){
                line(q+x*(w*.5f*t),q+x*(w*.5f*t)-Y*h,.11f,teak,Wood);
                line(q+x*(w*.55f*t)-Y*(pitch*.1f),q+Y*pitch,.13f,teak,Wood);
            }
        }
        line(top+Y*pitch-z*(d*.54f),top+Y*pitch+z*(d*.54f),.114f,roof,Tile);
        if(fine){
            for(float s:{-1.f,1.f}){
                V e=top+z*(s*d*.5f);
                for(float t:{-1.f,1.f})line(e+x*w*.47f*t,e+x*w*.47f*t-Y*h,.068f,bronze,Copper);
                V entry=p+z*(s*(d*.5f+.114f));
                box(entry+Y*1.27f,{1.65f,2.54f,.2f},teak,Wood,b);
                box(entry+Y*1.19f,{1.32f,2.37f,.31f},verdigris,Wood,b);
                box(entry+Y*2.6f,{2.13f,.17f,.98f},roof,Tile,b);
                ell(entry+Y*2.28f+z*s*.26f,{.096f,.142f,.096f},lamp,Light);
                for(float t:{-.272f,.254f}){
                    V a=top+z*(d*t)+x*(w*.337f*s)+Y*(pitch*.248f);
                    float size=std::min(.78f,w*.129f);
                    box(a+Y*size*.47f,V{2.04f,1.58f,1.68f}*size,paint,Stucco,b);
                    V front=a+x*(s*(1.03f*size));
                    rect(front+Y*size*.54f,z*size*.491f,Y*size*.617f,pane,Glass,x*s);
                    line(front-Y*.07f,front+Y*size*1.11f,.038f,teak,Wood);
                    for(float side:{-1.f,1.f}){
                        V lip=front+z*(side*size)+Y*size*1.21f;
                        V tip=front+Y*size*1.88f;
                        face(lip,tip,tip-x*(s*size*2.13f),lip-x*(s*size*2.13f),roof,Roof,norm(z*side+Y));
                        face(lip,tip,front+Y*size*1.17f,front+Y*size*1.17f,teak,Wood,x*s);
                    }
                }
            }
        }
        int levels=std::max(1,int(h/2.9f));
        for(int k=0;k<levels;k++) {
            V q=p+Y*((k+.54f)*h/levels);
            if(k) box(p+Y*(k*h/levels),{w+.12f,.143f,d+.12f},teak,Wood,b);
            for(int side=0;side<4;side++){
                Basis bb=rotation(angle+side*pi*.5f);
                float length=side%2?d:w;
                int n=std::max(1,int(length/1.96f));
                for(int j=0;j<n;j++){
                    V cen=q+bb.z*((side%2?w:d)*.5f+.035f)+bb.x*length*((j+.5f)/n-.5f);
                    rect(cen,bb.x*.468f,Y*.807f,teak,Wood,bb.z);
                    cen+=bb.z*.035f;
                    rect(cen,bb.x*.37f,Y*.696f,rng.f()<.32f?lamp*rng(.31f,.81f):pane,Glass,bb.z);
                    if(!fine)continue;
                    rect(cen+bb.z*.018f,bb.x*.029f,Y*.70f,teak,Wood,bb.z);
                    rect(cen+bb.z*.021f,bb.x*.37f,Y*.034f,teak,Wood,bb.z);
                    if(k==levels-1) {
                        box(cen-Y*.8f,{1.1f,.135f,.44f},paint,Stucco,bb);
                        for(float s:{-1.f,1.f})rect(cen+bb.x*(s*.65f),bb.x*.17f,Y*.74f,verdigris,Wood,bb.z);
                        if(rng.f()<.38f) {
                            ell(cen-Y*.63f+bb.z*.17f,{.58f,.24f,.24f},rgb(0x4f751e),Leaf,8,4,bb);
                            for(int r=0;r<6;r++)ell(cen-Y*rng(.41f,.73f)+bb.z*.35f+bb.x*rng(-.49f,.49f),
                            {.115f,.115f,.115f},rng.f()<.5f?cherry:rgb(0xff91b3),Flower,5,3);
                        }
                    }
                }
            }
        }
        V chimney=top+x*w*.26f+z*d*.27f;
        box(chimney+Y*pitch*.56f,{.74f,pitch*1.12f,.67f},paint*.72f,Stucco,b);
        box(chimney+Y*pitch*1.1f,{.94f,.24f,.89f},teak,Wood,b);
        if(fine && rng.f()<.25f)vents.push_back(chimney+Y*pitch*1.15f);
        solid(p,std::max(w,d)*.58f,h+pitch);
    }
    void tower(V p,float r,float h,int style=0){
        V q=p+Y*h;
        V wall=rgb(0xefdabb)*rng(.75f,1.15f);
        rod(p-Y*r*.3f,q,r*1.05f,r,wall,Stucco,24);
        for(float t:{.18f,.69f,.94f,1.f}) {
            V a=p+Y*(h*t);
            rod(a-Y*.18f,a+Y*.18f,r*1.075f,r*1.09f,t==1?bronze:wall*.51f,t==1?Copper:Stone,24);
        }
        for(int j=0;j<10;j++){
            V d=dir(j*tau/10);
            for(float t:{.36f,.56f,.81f}){
                V a=p+d*r*1.022f+Y*(t*h);
                rect(a,cross(d,Y)*r*.082f,Y*h*.056f,rng.f()<.25f?lamp*.48f:pane,Glass,d);
            }
        }
        if(style==2){
            V hub=q-Y*r*.33f-Z*(r*1.28f);
            ell(q,{r*1.08f,r*.72f,r*1.08f},bronze,Copper,20,10);
            line(hub+Z*r*.5f,hub-Z*.35f,.34f,teak);
            mills.push_back(hub-Z*.41f);
        } else if(style==1) {
            V center=q+Y*r*.22f;
            rod(q,center,r*1.18f,r*1.15f,bronze,Copper,40);
            ell(center,{1.14f*r,1.048f*r,1.14f*r},bronze,Copper,64,25);
            for(float t:{.15f,.36f,.74f}){
                ring(center+Y*r*t,X,Z,r*1.14f*sqrtf(1-t*t/1.102f),.076f,gold,Brass,58);
            }
            for(int j=0;j<14;j++){
                V d=dir(j*tau/14),a=center+d*r*1.049f+Y*r*.472f;
                rod(a-d*.23f,a+d*.26f,r*.133f,r*.133f,iron,Iron,20);
                ring(a+d*.27f,cross(Y,d),Y,r*.134f,.114f,gold,Brass,24);
                ring(center,d*1.149f,Y*1.06f,r,.05f,gold,Brass,22,5,pi*.5f);
            }
            V cap=center+Y*r;
            rod(cap,cap+Y*r*.36f,r*.22f,r*.2f,verdigris,Copper,20);
            ell(cap+Y*r*.36f,{r*.23f,r*.22f,r*.23f},gold,Brass);
            for(int j=0;j<3;j++) {
                V a=q+dir(1.33f+.39f*j)*r*.94f,b=a+Y*(r*(1.25f+j*.39f))+X*(j*.71f);
                rod(a,b,r*.102f,r*.079f,bronze,Copper,14);
                for(float t:{.18f,.57f,.93f})line(a+(b-a)*t,a+(b-a)*t+Y*.38f,r*.119f,gold,Brass,14);
                rod(b-Y*r*.13f,b,r*.12f,r*.15f,iron,Iron,16);
                vents.push_back(b);
            }
        } else {
            for(int j=0;j<12;j++){
                V a=q+dir(tau*j/12)*r*.85f;
                line(a,a+Y*r*.89f,r*.066f,teak,Wood);
            }
            V cap=q+Y*r*.89f;
            rod(q,cap,r*.72f,r*.72f,iron,Iron,12);
            rod(cap,cap+Y*r*1.94f,r*1.22f,r*.12f,verdigris,Tile,24);
            ring(cap,X,Z,r*1.22f,.086f,gold,Brass,40);
            line(cap+Y*r*1.7f,cap+Y*r*2.64f,.077f,gold);
            ell(cap+Y*r*2,{r*.17f,r*.17f,r*.17f},gold,Brass);
            for(int j=0;j<4;j++){
                V d=dir(j*pi*.5f),pos=q+d*r*1.026f-Y*r;
                ring(pos,cross(Y,d),Y,r*.576f,.123f,gold,Brass,36);
                rect(pos+d*.018f,cross(Y,d)*r*.56f,Y*r*.56f,bone,Clock,d);
            }
            V flag=cap+Y*r*2.57f;
            face(flag,flag+X*r,flag+X*r-Y*r*.08f,flag-Y*r*.4f,cherry,Fin);
        }
        solid(p,r*1.15f,h+(style==0?3:1.3f)*r);
    }
    void city(V p,float r){
        // Asymmetrical tiers make the silhouette readable from both approach directions.
        tower(p-X*r*.07f+Z*r*.1f,r*.271f,r*1.03f,1);
        tower(p+X*r*.26f+Z*r*.07f,r*.114f,r*1.44f);
        tower(p-X*r*.4f+Z*r*.11f,r*.094f,r*.97f);
        for(int k=0;k<2;k++) {
            float radius=r*(.44f+k*.285f);
            int n=k?17:9;
            for(int j=0;j<n;j++){
                float a=tau*j/n+.15f*k;
                V center=p+dir(a)*radius;
                float h=r*rng(.38f,.75f)*(1-k*.49f);
                if(j%5==3)tower(center,r*rng(.075f,.112f),h*1.22f,(j==3||j==13)?1:0);
                else house(center,r*rng(.19f,.251f),h,r*rng(.221f,.31f),a+pi*.5f*(rng.next()%2),true);
            }
        }
    }
    void rotor(){
        ell({},{.47f,.47f,.427f},gold,Brass);
        for(int i=0;i<4;i++){
            V d=dir(0);float a=tau*i/4;d={cosf(a),sinf(a),0};V n=cross(Z,d);
            line({},d*7.1f,.105f,teak,Wood);
            line(d*1.82f+n*1.08f,d*7.1f+n*1.08f,.06f,teak,Wood);
            for(int k=0;k<=9;k++){
                V p=d*(1.82f+k*.586f);
                line(p,p+n*1.08f,.045f,teak,Wood);
                if(k<9)face(p,p+d*.51f,p+d*.51f+n*1.02f,p+n*1.02f,bone,Fin,-Z);
            }
        }
    }
    void festoon(V a,V b){
        cable(a,b,1,.03f,iron);
        for(int i=1;i<14;i++){
            float t=i/14.f;
            V p=a+(b-a)*t-Y*4*t*(1-t);
            V edge=norm(b-a)*.38f;
            face(p-edge,p+edge,p-Y*.97f,p-Y*.97f,i%3?cherry:bone,Fin);
        }
    }
};
