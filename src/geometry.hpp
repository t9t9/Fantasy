#pragma once
#include "core.hpp"

enum Surface {
    Stucco,Stone,Grass,Leaf,Brass,Copper,Tile,Glass,Wood,Sea,Falls,Silk,
    Light,Mountain,Iron,Steam,Flower,GateRim,Bird,Spark,Fin,Clock,Roof,Black
};
struct Vertex {V p,n,c;float mat,u,v;};
struct Range {uint32_t first=0,count=0;V center{};float radius=0;};
struct Mesh {
    std::vector<Vertex> v;
    std::vector<uint32_t> idx;
    uint32_t start=0;
    void begin(){start=(uint32_t)idx.size();}
    Range end(V center={},float r=0) {return {start,uint32_t(idx.size()-start),center,r};}
    uint32_t pt(V p,V n,V c,int m,float s=0,float t=0){
        v.push_back({p,n,c,float(m),s,t});return uint32_t(v.size()-1);
    }
    void tri(uint32_t a,uint32_t b,uint32_t c) {idx.insert(idx.end(),{a,b,c});}
    void sq(uint32_t a,uint32_t b,uint32_t c,uint32_t d){tri(a,b,c);tri(a,c,d);}
    void face(V a,V b,V c,V d,V col,int m,V n={}){
        if(dot(n,n)<.1f)n=norm(cross(b-a,d-a));
        auto i=pt(a,n,col,m,0,0);pt(b,n,col,m,1,0);pt(c,n,col,m,1,1);pt(d,n,col,m,0,1);
        sq(i,i+1,i+2,i+3);
    }
    void rect(V p,V a,V b,V c,int m,V n={}){
        face(p-a-b,p+a-b,p+a+b,p-a+b,c,m,n);
    }
    void box(V p,V size,V c,int m=Stucco,Basis b={}){
        V a=b.x*(size.x*.5f),u=b.y*(size.y*.5f),d=b.z*(size.z*.5f);
        for(float f:{-1.f,1.f}) {
            rect(p+d*f,a,u,c,m,b.z*f);
            rect(p+a*f,d,u,c,m,b.x*f);
            rect(p+u*f,a,d,c,m,b.y*f);
        }
    }
    void grid(uint32_t i,int cols,int rows) {
        for(int y=0;y<rows;y++,i++)for(int x=0;x<cols;x++,i++)sq(i,i+1,i+cols+2,i+cols+1);
    }
    void ell(V p,V r,V c,int m,int seg=12,int rows=7,Basis b={}) {
        auto base=uint32_t(v.size());
        for(int j=0;j<=rows;j++) {
            float lat=pi*(float(j)/rows-.5f);
            for(int i=0;i<=seg;i++){
                V n=dir(tau*i/seg)*cosf(lat)+Y*sinf(lat);
                pt(p+b.apply(r*n),b.apply(norm({n.x/r.x,n.y/r.y,n.z/r.z})),c,m,float(i)/seg,float(j)/rows);
            }
        }
        grid(base,seg,rows);
    }
    void rod(V a,V b,float r,float r2,V col,int m,int seg=8,bool caps=true){
        V l=b-a;float length=l.length();if(length<.00001f)return;
        V z=l/length,x=norm(cross(fabsf(z.y)<.98f?Y:X,z)),y=cross(z,x);
        auto base=uint32_t(v.size());
        for(int i=0;i<=seg;i++){
            float u=float(i)/seg,ang=tau*u;V d=x*cosf(ang)+y*sinf(ang);
            V n=norm(d+z*((r-r2)/length));
            pt(a+d*r,n,col,m,u,0);pt(b+d*r2,n,col,m,u,1);
            if(i){auto k=base+i*2;sq(k-2,k,k+1,k-1);}
        }
        if(caps)for(int j=0;j<2;j++){
            V p=j?b:a,n=j?z:-z;float rad=j?r2:r;if(rad<.0001f)continue;
            auto k=uint32_t(v.size());
            for(int i=0;i<seg;i++){
                float t=tau*i/seg;pt(p+(x*cosf(t)+y*sinf(t))*rad,n,col,m,.5f+.5f*cosf(t),.5f+.5f*sinf(t));
                if(i>1)tri(k,k+i-1,k+i);
            }
        }
    }
    void line(V a,V b,float r,V c,int m=Brass,int sides=6){rod(a,b,r,r,c,m,sides,false);}
    void ring(V p,V x,V y,float r,float thick,V c,int m,int seg=40,int sides=6,float arc=tau){
        V z=norm(cross(x,y));
        auto k=uint32_t(v.size());
        for(int j=0;j<=seg;j++){
            float a=arc*j/seg;V d=x*cosf(a)+y*sinf(a),q=p+d*r;
            for(int i=0;i<=sides;i++){
                float t=tau*i/sides;V n=d*cosf(t)+z*sinf(t);
                pt(q+n*thick,n,c,m,float(j)/seg,float(i)/sides);
            }
        }
        grid(k,sides,seg);
    }
    void cable(V a,V b,float sag,float r,V c,int m=Iron,int steps=9){
        V last=a;
        for(int i=1;i<=steps;i++){
            float t=float(i)/steps;V q=a+(b-a)*t-Y*(4*t*(1-t)*sag);
            line(last,q,r,c,m,4);last=q;
        }
    }
};
inline const V gold=rgb(0xeda34d), bronze=rgb(0xac512b), verdigris=rgb(0x24706d),
    bone=rgb(0xffe1aa), linen=rgb(0xffedcc), cherry=rgb(0xc63323), teak=rgb(0x683b29),
    iron=rgb(0x302a2b), pane=rgb(0x23404b), lamp={1,.43f,.105f};
