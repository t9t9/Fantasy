#pragma once
#include "geometry.hpp"

// A stitched envelope with a lathed stern, a keel, two outriggers and separate rotors.
inline void buildCourier(Mesh& m) {
    const V origin{0,.58f,0};
    auto hull=[&](float u,float a,float extra=0.f) {
        float rr=1.55f*sqrtf(std::max(0.f,1-u*u))*(1+.23f*u);
        return origin+Z*(u*4.2f)+(X*cosf(a)+Y*sinf(a))*(rr+extra);
    };
    auto gores=uint32_t(m.v.size());
    for(int j=0;j<=96;j++) {
        float u=sinf((j/96.f-.5f)*pi);
        for(int i=0;i<=240;i++){
            float a=tau*i/240;
            V p=hull(u,a,.027f*fabsf(sinf(10*a)));
            V n=norm(cross(hull(u,a+.001f)-hull(u,a-.001f),hull(std::min(1.f,u+.001f),a)-hull(std::max(-1.f,u-.001f),a)));
            if(j==0)n=-Z;if(j==96)n=Z;
            m.pt(p,n,linen,Silk,i/240.f,u);
        }
    }
    m.grid(gores,240,96);
    for(int i=0;i<20;i++){
        float a=tau*i/20;
        for(int j=0;j<36;j++){
            float u=-.98f+1.96f*j/36;
            m.line(hull(u,a,.027f),hull(u+1.96f/36,a,.027f),.012f,gold,Brass,5);
        }
    }
    for(float u:{-.952f,-.85f,-.838f,-.57f,-.55f,-.19f,.26f,.28f,.62f,.87f,.92f}){
        V p=origin+Z*(u*4.2f);
        float r=(hull(u,0)-p).length();
        m.ring(p,X,Y,r+.03f,.025f,gold,Brass,88);
        for(int i=0;i<20;i++)m.ell(hull(u,tau*i/20,.05f),{.032f,.032f,.032f},bronze,Copper,6,4);
    }
    for(int i=0;i<4;i++) {
        float a=pi*.25f+i*pi*.5f;
        V d=X*cosf(a)+Y*sinf(a),n=cross(Z,d);
        auto fin=[&](float u,float v){
            float r=.58f+.68f*u+v*(1.24f-.75f*u);
            return origin+d*r+Z*(-3.96f+u*2.08f-v*.48f);
        };
        for(int j=0;j<7;j++)for(int k=0;k<4;k++){
            float u=j/7.f,v=k/4.f;
            V p=fin(u,v),q=fin(u+1/7.f,v),r=fin(u+1/7.f,v+.25f),s=fin(u,v+.25f);
            m.face(p,q,r,s,j==1?bone:verdigris,Fin,n);
            if(k==3)m.line(s,r,.034f,gold);
            if(j==0||j==6)m.line(p,s,.032f,gold);
            m.line(q,r,.012f,bronze);
        }
    }
    V tail=origin-Z*4.02f;
    m.rod(tail,tail-Z*.37f,.49f,.345f,bronze,Copper,40);
    m.ring(tail-Z*.31f,X,Y,.39f,.052f,gold,Brass);
    m.rod(tail-Z*.38f,tail-Z*.4f,.29f,.29f,iron,Iron,32);
    for(int i=0;i<12;i++){
        V d=X*cosf(i*pi/6)+Y*sinf(i*pi/6);
        m.line(tail-Z*.42f,tail-Z*.42f+d*.31f,.012f,gold);
    }
    m.ring(tail-Z*.43f,X,Y,.19f,.025f,lamp,Light);
    m.ell(tail-Z*.44f,{.12f,.12f,.08f},lamp,Light);
    V gondola=Y*-1.6f;
    m.ell(gondola,{.77f,.51f,2.58f},teak,Wood,50,22);
    for(float f:{-.3f,0.f,.22f}) {
        float s=sqrtf(1-f*f/.28f);
        m.ring(gondola+Y*f,X*(.77f*s),Z*(2.56f*s),1,.029f,gold,Brass,72);
    }
    m.box(gondola+Y*.39f,{1.03f,.51f,2.8f},teak,Wood);
    m.box(gondola+Y*.69f,{1.31f,.136f,3.1f},verdigris,Copper);
    for(float s:{-1.f,1.f}) {
        for(int j=-2;j<=2;j++) {
            V p=gondola+V{.535f*s,.39f,j*.51f};
            m.ring(p,Z,Y,.18f,.035f,gold,Brass,16);
            m.ell(p,{.028f,.16f,.16f},lamp,Light);
        }
        for(float z:{-2.32f,-.80f,1.12f,2.65f}) {
            V p=gondola+V{s*.63f,.2f,z*.65f};
            m.line(hull(z/4.2f,s>0?-.35f:pi+.35f),p,.021f,iron);
            m.line(hull(z/4.2f,s>0?-.72f:pi+.72f),p,.017f,gold);
        }
        V engine={s*2.43f,-.94f,-1.44f};
        m.rod(engine-Z*.75f,engine+Z*.84f,.35f,.21f,bronze,Copper,28);
        m.ell(engine+Z*.86f,{.2f,.2f,.32f},verdigris,Copper);
        m.face(gondola+V{0,.4f,-1.6f},engine-Z*.5f,engine+Z*.76f,gondola+V{0,.4f,.7f},verdigris,Fin,Y);
        for(float t:{-.65f,-.38f,.08f,.56f}){
            m.ring(engine+Z*t,X,Y,.302f-.088f*t,.03f,gold,Brass,28);
        }
        for(float z:{-.5f,.59f}){
            m.line(engine+Z*z,gondola+V{0,.02f,z-1},.067f,gold);
            m.line(engine+Z*z,hull((z-1)/4.2f,s>0?0:pi),.034f,bronze);
        }
        m.ring(engine-Z*.75f,X,Y,.292f,.042f,lamp,Light);
        m.line(engine-Z*.05f,engine+X*(s*1.04f),.04f,gold);
        m.ell(engine+X*(s*1.04f),{.092f,.092f,.092f},s>0?V{.15f,.85f,.66f}:V{1,.09f,.012f},Light);
    }
    V stern=gondola-Z*1.67f;
    m.box(stern+Y*.38f,{.87f,.42f,.13f},lamp,Light);
    for(int i=-2;i<=2;i++)m.line(stern+V{i*.22f,.14f,-.09f},stern+V{i*.22f,.6f,-.09f},.024f,teak,Wood);
    m.box(stern+Y*.64f,{1.2f,.098f,.6f},verdigris,Copper);
    m.line(stern-Z*.46f,stern-Z*.46f-Y*.43f,.033f,bronze);
    m.ell(stern-Z*.46f-Y*.44f,{.102f,.134f,.102f},lamp,Light);
}
inline void propeller(Mesh& m){
    m.ell({},{.158f,.158f,.213f},gold,Brass,16,12);
    for(int i=0;i<3;i++){
        Basis b=rotation(0,.18f,i*tau/3);
        m.ell(b.y*.59f,{.095f,.6f,.033f},teak,Wood,10,8,b);
        m.ell(b.y*1.08f,{.063f,.095f,.034f},gold,Brass,10,8,b);
    }
}
inline void clockGate(Mesh& m){
    m.ring({},X,Y,1,.029f,gold,Brass,120);
    m.ring({},X,Y,1.041f,.008f,bronze,Copper,120);
    m.ring({},X,Y,.962f,.0105f,lamp,GateRim,120);
    m.ring({},X,Y,1.022f,.004f,lamp,GateRim,120);
    for(int j=0;j<60;j++){
        float a=tau*j/60;
        Basis b=rotation(0,0,a);V d=b.y;
        bool main=j%5==0;
        m.box(d*1.02f,{.015f,main?.13f:.062f,.017f},gold,Brass,b);
        if(main) {
            m.ell(d*1.097f,{.024f,.04f,.024f},lamp,GateRim,8,5,b);
            m.ell(d*.934f,{.019f,.054f,.019f},gold,Brass,8,5,b);
        }
    }
    for(float s:{-1.f,1.f}){
        for(int i=0;i<3;i++){
            V p=V{s*1.035f,-i*.053f,0};
            m.rod(p,p+V{s*(.38f-i*.072f),.144f,0},.028f,.002f,gold,Brass);
        }
    }
}
