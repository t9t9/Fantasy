cbuffer Frame:register(b0){
    float4 eyeTime;
    float4 rightTan;
    float4 upTan;
    float4 frontPass;
    float4 light;
    float4 mapX;
    float4 mapY;
    float4 mapZ;
    float4 viewport;
    float4 screenSun;
    float4 effects;
    float4 craft;
};
cbuffer Object:register(b1) {
    float4 origin;
    float4 axisX;
    float4 axisY;
    float4 axisZ;
};
Texture3D<float> field:register(t0);
Texture2D sky:register(t1);
Texture2D<float> shadow:register(t2);
Texture2D mirror:register(t3);
Texture2D scene:register(t4);
Texture2D<float> depths:register(t5);
Texture2D bloom:register(t6);
Texture2D ui:register(t7);
Texture2D<float> craftShadow:register(t8);
SamplerState repeatTex:register(s0);
SamplerState linearTex:register(s1);
SamplerComparisonState pcf:register(s2);
static const float pi=3.14159265;
static const float nearZ=.18;
static const float farZ=3400;
static const float3 amber=float3(1.,.625,.303);
static const float3 luma=float3(.2126,.7152,.0722);
#define time eyeTime.w
#define eye eyeTime.xyz
#define sun light.xyz
float3 env(float3 d){
    float2 uv=float2(atan2(d.x,d.z)/(2*pi)+.5,(asin(clamp(d.y,-1,1))+.48)/2.12);
    return sky.SampleLevel(repeatTex,uv,0).rgb;
}
float n3(float3 p){return field.SampleLevel(repeatTex,p/64,0);}
float fb(float3 p){return n3(p)*.532+n3(p*2.01)*.266+n3(p*4.13)*.133+n3(p*8.3)*.068;}
float hash(float2 p){return frac(52.982*frac(dot(p,float2(.06711,.005837))));}
float4 full(uint i:SV_VertexID,out float2 uv:TEXCOORD):SV_Position{
    uv=float2((i<<1)&2,i&2);
    return float4(uv*float2(2,-2)+float2(-1,1),1,1);
}
float3 viewRay(float2 uv){
    float2 view=uv*float2(2,-2)+float2(-1,1);
    return normalize(frontPass.xyz+rightTan.xyz*(view.x*rightTan.w)+upTan.xyz*(view.y*upTan.w));
}
float4 skyPS(float4 sv:SV_Position,float2 uv:TEXCOORD):SV_Target {
    return float4(env(viewRay(uv)),1);
}
float3 worldToLight(float3 p) {
    return float3(dot(mapX,float4(p,1)),dot(mapY,float4(p,1)),dot(mapZ,float4(p,1)));
}
struct Attributes{float3 p:POSITION;float3 n:NORMAL;float3 col:COLOR;float3 data:TEXCOORD;};
struct Vary{
    float4 sv:SV_Position;
    float3 p:TEXCOORD0;
    float3 n:TEXCOORD1;
    float3 col:COLOR;
    float3 data:TEXCOORD2;
    float clipDist:SV_ClipDistance0;
};
float3 transform(float3 p){return axisX.xyz*p.x+axisY.xyz*p.y+axisZ.xyz*p.z;}
Vary surfaceVS(Attributes i){
    Vary o;
    float3 p=i.p;
    int m=int(i.data.x+.5);
    if(m==3||m==16)p.x+=sin(dot(p,float3(1.45,.57,.61))+time*1.41)*.056;
    if(m==18)p.y+=sin(time*4+p.z*5)*.193;
    if(m==19) {
        p.x+=sin(time*.64+p.y);
        p.y+=1.6*sin(time*.81+p.z);
    }
    o.p=origin.xyz+transform(p)*origin.w;
    o.n=transform(i.n);
    o.col=i.col;
    o.data=i.data;
    float3 q=o.p-eye;
    float d=dot(q,frontPass.xyz);
    o.sv=float4(dot(q,rightTan.xyz)/rightTan.w,dot(q,upTan.xyz)/upTan.w,(d-nearZ)*(farZ/(farZ-nearZ)),d);
    o.clipDist=frontPass.w==1?o.p.y+.02:1;
    return o;
}
float4 shadowVS(Attributes i):SV_Position {return float4(worldToLight(i.p),1);}
float3 craftClip(float3 p) {
    float3 d=p-craft.xyz;
    return float3(dot(d,normalize(mapX.xyz))*.2,dot(d,normalize(mapY.xyz))*.2,.5-dot(d,sun)/16);
}
float4 craftVS(Attributes i):SV_Position{
    return float4(craftClip(origin.xyz+transform(i.p)),1);
}
float visibility(float3 p,float3 N) {
    float3 uvw=worldToLight(p+N*.129+sun*.11);
    if(max(abs(uvw.x),abs(uvw.y))>.998)return 1.;
    uvw.xy=uvw.xy*float2(.5,-.5)+.5;
    float v=0;
    [unroll]for(int y=-1;y<=1;y++)[unroll]for(int x=-1;x<=1;x++){
        v+=shadow.SampleCmpLevelZero(pcf,uvw.xy+float2(x,y)*float2(1./6144,1./4096)*.92,uvw.z);
    }
    float3 local=craftClip(p+.019*sun+.009*N);
    if(max(abs(local.x),abs(local.y))<.999&&local.z>0&&craft.w>0) {
        local.xy=local.xy*float2(.5,-.5)+.5;
        v*=craftShadow.SampleCmpLevelZero(pcf,local.xy,min(.999,local.z));
    }
    return v/9;
}
float3 fog(float3 c,float3 ray,float dist){
    float s=saturate(dot(ray,sun));
    float f=1-exp(-max(0.,dist-12)*(.00098+.000094*max(0.,1-ray.y*3)));
    float3 air=lerp(float3(.269,.358,.38),float3(.616,.42,.262),pow(s,5));
    air+=float3(.27,.157,.081)*pow(s,29);
    return lerp(c,air,f*.82);
}
float3 bump(float3 n,float3 p,float h,float strength){
    float3 a=ddx(p),b=ddy(p),r1=cross(b,n),r2=cross(n,a);
    float det=dot(a,r1);
    float3 grad=sign(det)*(ddx(h)*r1+ddy(h)*r2);
    return normalize(n*max(abs(det),.0000001)-strength*grad);
}
float3 microfacet(float3 N,float3 V,float3 L,float3 f0,float r) {
    float3 h=normalize(V+L);
    float nh=saturate(dot(N,h)),nv=saturate(dot(N,V)),nl=saturate(dot(N,L));
    float a=r*r,a2=a*a,b=nh*nh*(a2-1)+1;
    float D=a2/max(.000002,pi*b*b),k=(r+1)*(r+1)*.125;
    float G=1/(4*(nv*(1-k)+k)*(nl*(1-k)+k));
    return D*G*lerp(f0,1.,pow(1-saturate(dot(V,h)),5));
}
float3 seaColor(Vary i,float3 V,float dist) {
    float2 q=i.p.xz;
    float3 p=float3(q.x,q.y,time);
    float rip=fb(p*float3(.67,2.12,.57))-.5,rip2=fb(p*float3(1.96,4.5,.97)+31)-.5;
    float2 d=float2(rip*.195+rip2*.097,rip2*.241+rip*.25+sin(p.x*1.32+p.y-time)*.012);
    float3 N=normalize(float3(d.x,1,d.y));
    float2 uv=i.sv.xy*viewport.zw;
    d*=lerp(1,.23,smoothstep(75,480,dist));
    float3 reflected=mirror.SampleLevel(linearTex,uv+d*float2(.126,.203),0).rgb;
    float facing=saturate(dot(N,V));
    float3 base=lerp(float3(.008,.079,.088),float3(.013,.054,.067),saturate(dist*.007));
    float3 c=lerp(base,reflected,.109+.81*pow(1-facing,3));
    float vis=visibility(i.p,float3(0,1,0));
    float glint=pow(saturate(dot(reflect(-V,N),sun)),820);
    c+=amber*vis*glint*19;
    c+=float3(.18,.286,.247)*(.22+rip)*vis*.28;
    return fog(c,-V,dist*.57);
}
float4 surfacePS(Vary i):SV_Target{
    int m=int(i.data.x+.5);
    float2 uv=i.data.yz;
    float3 p=i.p,N=normalize(i.n),c=i.col;
    float dist=length(eye-p);
    float3 V=(eye-p)/dist;
    if(m==9)return float4(seaColor(i,V,dist),1);
    if(m==10||m==15) {
        if(m==10){
            float q=fb(float3(p.x*3,p.z*3,p.y*.4+time*4));
            float t=n3(float3(p.x*9,p.z*9,p.y*.85+time*10));
            float breakup=smoothstep(.12,.84,t*.67+q*.61);
            float a=pow(saturate(1-abs(uv.x-.5)*2),.98)*(.17+q*.74)*(.21+breakup*.98)*(1-smoothstep(.44,1,uv.y));
            return float4(fog(lerp(float3(.25,.45,.51),float3(1.68,1.66,1.46),q+t*.29),-V,dist),a*.59);
        }
        float alpha=saturate(1-length(uv*2-1));
        float mist=fb(float3(uv*4,axisY.w*5));
        return float4(1.1,1.05,.97,alpha*mist*axisX.w);
    }
    if(m==19) {
        float a=saturate(1-length(uv*2-1));
        return float4(amber*4,a*a*(.4+.6*abs(sin(p.z+time*2))));
    }
    float noise=fb(p*1.81),micro=lerp(n3(p*14.3),.5,smoothstep(19,114,dist));
    float close=1-smoothstep(25,145,dist);
    float rough=.74,metal=0,ao=1,em=0,sub=0;
    float3 emission=0;
    if(m==13){
        float f=fb(p*.12);
        c=lerp(c,float3(.084,.093,.081),smoothstep(.72,.47,N.y));
        c*=.53+f*.74+noise*.45;
        N=bump(N,p,f,.57);
    }else if(m==1){
        float3 q=p*float3(.51,.75,.51);
        float t=fb(q+noise*.34);
        float fissure=abs(t-.45);
        float rid=abs(fb(q*3.28+float3(13,9,1))-.516);
        float strata=sin(p.y*4.5+1.72*fb(p*.4)+.74*p.x);
        float h=t+.187*noise+.058*micro+.138*rid+.019*strata;
        float lichen=smoothstep(.54,.76,noise*.34+t*.6+max(0.,N.y)*.22);
        c=lerp(c,float3(.133,.18,.037),lichen)*(.31+t*.84+noise*.5+micro*.24)*(.71+.28*smoothstep(.0,.075,rid)+.065*strata);
        ao=.55+smoothstep(.0,.09,fissure)*.45;
        N=bump(N,p,h,1.14);
    }else if(m==0||m==2||m==8){
        float f=.55*noise+.45*micro;
        if(m==8)f=fb(p*float3(4,32,4));
        if(m==0){
            float2 q=float2(abs(N.x)>abs(N.z)?p.z:p.x,p.y)*float2(1.9,3.8);
            q.x+=.5*floor(q.y);
            float2 e=abs(frac(q)-.5);
            float joint=smoothstep(.422,.499,max(e.x,e.y));
            float wear=smoothstep(.4,.74,fb(p*.67)+noise*.15);
            c*=1-wear*joint*.37*close;
            c*=.845+.259*fb(p*.48);
            f+=wear*(hash(floor(q))-.5-joint)*.32;
        }
        c*=.54+f*.8;
        N=bump(N,p,f,(m==2?.058:.024)*(.13+.87*close));
    }else if(m==3||m==16){
        float2 q=uv*2-1;
        float fleck=n3(p*7.9);
        clip(.78-dot(q,q)+.83*(fleck-.5)+1.56*(noise-.5));
        sub=.76;
        c*=.162+fleck*.747+noise*.79;
        ao=.57+.41*noise;
        N=normalize(N+.94*float3(noise-.5,micro*.64,n3(p*6)-.5));
    }else if(m==4||m==5||m==14){
        rough=m==4?.246:.397;
        metal=.83;
        float tarnish=smoothstep(.58,.74,noise*.8+micro*.2);
        c=lerp(c,float3(.035,.172,.142),tarnish*(m==5?.83:.25));
        N=bump(N,p,.3*micro+.7*noise,.021);
    }else if(m==6||m==22){
        float2 q=m==22?uv*float2(28,15):uv*float2(34,16);
        q.x+=floor(q.y)*.5;
        float2 tile=frac(q);
        float seam=smoothstep(.0,.09,tile.x)*smoothstep(.0,.09,tile.y);
        float h=sin(tile.x*pi)*.33+tile.y*.64;
        c*=(.71+hash(floor(q))*.45)*(.58+seam*.42)*(.7+noise*.57);
        N=bump(N,p,h,.051*(.27+.73*close));rough=.42;
    }else if(m==7){
        if(c.r>.26){em=2.8;}
        else {metal=.56;rough=.12;}
    }else if(m==11){
        float u=uv.x*20;
        float t=abs(uv.y);
        float stripe=step(1,fmod(floor(u)+40,2));
        float3 dye=axisX.w>.5?float3(.623,.064,.018):float3(.012,.18,.18);
        float3 painted=lerp(c,dye,stripe*.89);
        if(t>.55&&t<.84)painted=lerp(c,float3(.73,.086,.026),.95-stripe*.34);
        if(t>.85)painted=dye*.62;
        float scallop=t-.052*cos(u*3.14159);
        if(abs(scallop-.735)<.013 ||abs(t-.596)<.009||abs(t-.883)<.009)painted=float3(.98,.589,.142);
        float seam=pow(abs(cos(u*pi)),26);
        c=painted*(.66+.31*noise+.18*micro-seam*.39);
        sub=.32;
        rough=.55;
    }else if(m==12||m==17){
        em=m==12?4.6:axisX.w;
    }else if(m==18||m==20){
        sub=.46;
    }else if(m==21){
        float2 q=uv*2-1;
        clip(1-length(q));
        if((abs(q.x)<.029&&q.y>-.76&&q.y<.07)||(abs(q.x-q.y)<.049&&q.y<.381&&q.y>0)||
           (length(q)>.821 && cos(atan2(q.x,q.y)*12)>.82))c*=.02;
        em=.53;
    }
    float nv=saturate(dot(N,V)),nl=dot(N,sun);
    float shade=visibility(p,N);
    float3 ambient=lerp(float3(.065,.061,.051),float3(.261,.355,.434),saturate(.47+.49*N.y));
    ambient+=float3(.04,.026,.013)*pow(saturate(-nl),3);
    float3 f0=lerp(.039,c,metal);
    float3 spec=microfacet(N,V,sun,f0,rough);
    float3 sunColor=float3(4.47,2.94,1.62)*shade;
    float3 reflected=reflect(-V,N);
    float3 ibl=lerp(float3(.074,.062,.053),float3(.79,.965,1.19),saturate(.32+reflected.y));
    if(metal>.48)ibl=lerp(ibl,min(4,env(reflected)),.67);
    float3 fresnel=lerp(f0,1,pow(1-nv,5));
    float3 lit=c*ambient*ao*(1-.82*metal)+ibl*fresnel*(1-rough*.83)*lerp(.27,1.,metal)*ao;
    lit+=sunColor*(c*(1-metal)+spec)*saturate(nl);
    lit+=sub*c*sunColor*(.25+.82*pow(saturate(dot(-V,sun)),3))*saturate(.27-nl*.76);
    lit+=c*em+emission;
    return float4(fog(lit,-V,dist),1);
}
