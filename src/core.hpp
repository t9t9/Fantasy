#pragma once
#include <cmath>
#include <vector>
#include <array>
#include <cstdint>
#include <algorithm>
#include <string>
#include <stdexcept>
#include <cstdio>
#include <cstring>

constexpr float pi=3.14159265359f, tau=pi*2;
inline float sat(float t){return std::clamp(t,0.f,1.f);}
struct V {
    float x=0,y=0,z=0;
    V operator+(V p)const{return {x+p.x,y+p.y,z+p.z};}
    V operator-(V p)const{return {x-p.x,y-p.y,z-p.z};}
    V operator-()const{return {-x,-y,-z};}
    V operator*(float s)const{return {x*s,y*s,z*s};}
    V operator/(float s)const{return *this*(1/s);}
    V operator*(V p)const{return {x*p.x,y*p.y,z*p.z};}
    V& operator+=(V p){return *this=*this+p;}
    float length()const{return sqrtf(x*x+y*y+z*z);}
};
constexpr V X{1,0,0},Y{0,1,0},Z{0,0,1};
inline float dot(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;}
inline V cross(V a,V b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
inline V norm(V a){float l=a.length();return l>.000001f?a/l:Y;}
inline V dir(float a){return {sinf(a),0,cosf(a)};}
inline V rgb(uint32_t c){V v=V{float(c>>16&255),float(c>>8&255),float(c&255)}/255;return v*v;}
struct Rand {
    uint32_t s=918163;
    uint32_t next(){s^=s<<13;s^=s>>17;s^=s<<5;return s;}
    float f(){return (next()>>8)*(1.f/16777216);}
    float operator()(float a,float b){return a+f()*(b-a);}
    V ball(){V d=dir(f()*tau);float t=f()*2-1;return Y*t+d*sqrtf(1-t*t);}
};
struct Gate {V p;float yaw,r;};
struct Flight {
    V p;
    float yaw,speed,vy,bank,turn,elapsed,burst,flash,impact,combo,propeller;
    uint32_t next,perfect,crashes,running,assist,free,assisted;
};
struct Controls {float throttle=0,steer=0,lift=0;uint32_t boost=0;};
struct Obstacle {V p;float r,low,high;};
static_assert(sizeof(Flight)==84 && sizeof(Gate)==20 && sizeof(Controls)==16);
extern "C" {
    Gate postal_gate(uint32_t);
    void postal_reset(Flight*);
    void postal_tick(Flight*,const Controls*,const Obstacle*,uint32_t,float);
    void postal_recover(Flight*);
    float postal_rock(float,float,float,float);
    void postal_volume(uint8_t*,uint32_t);
}
struct Basis {
    V x=X,y=Y,z=Z;
    V apply(V p)const{return x*p.x+y*p.y+z*p.z;}
};
inline Basis rotation(float yaw,float pitch=0,float roll=0) {
    V a=dir(yaw+pi*.5f),b=Y*cosf(pitch)-dir(yaw)*sinf(pitch);
    return {a*cosf(roll)+b*sinf(roll),b*cosf(roll)-a*sinf(roll),cross(a,b)};
}
struct Camera {
    V p;
    Basis frame;
    float tanFov=.445f,aspect=16.f/9;
    V project(V world)const {
        V d=world-p;
        float z=dot(frame.z,d),s=1/(std::max(.1f,z)*tanFov);
        return {dot(frame.x,d)*s/aspect,dot(frame.y,d)*s,z};
    }
    bool visible(V c,float radius)const{
        V d=c-p;
        float z=dot(frame.z,d);
        return z+radius>0 && z-radius<1900 &&
            fabsf(dot(frame.x,d))<z*tanFov*aspect+radius*(1+tanFov*aspect) &&
            fabsf(dot(frame.y,d))<z*tanFov+radius*(1+tanFov);
    }
};
constexpr float dt=1.f/120;
inline V sunDir(){return norm({-.46f,.305f,1});}
