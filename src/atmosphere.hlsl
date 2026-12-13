// HDR environment in cylindrical coordinates. Computed once, sampled in all views.
Texture3D<float> field : register(t0);
SamplerState wrapLinear : register(s0);
static const float PI=3.14159265;
float ns(float3 p){return field.SampleLevel(wrapLinear,p/64,0);}
float octave(float3 p){
    return ns(p)*.525+ns(p*2.04)*.26+ns(p*4.12)*.129+ns(p*8.3)*.064+ns(p*16.71)*.031;
}
float density(float3 p) {
    float y=(p.y-1.95)*.855;
    float3 base=p*float3(.62,1,.7)+float3(5.13,8.17,-3.33);
    float macro=ns(base*.92);
    float body=macro*.45+ns(base*2.13)*.33+ns(base*4.37)*.22;
    float cov=.601+.201*y*y+.11*max(0.,-y)+.077*sin(p.x*.44);
    float d=body-cov;
    if(d<-.14)return 0.0;
    float3 q=base*8.5;
    float detail=.13*ns(q)+.08*ns(q*2.02)+.041*ns(q*4.05)+.022*ns(q*8.07);
    return saturate((d+detail-.144)*6.1);
}
float mountain(float3 p){
    float r=0,f=.40,w=1;
    [unroll]for(int i=0;i<8;i++) {
        float t=1-abs(ns(p)*2-1);
        t=t*t*w;
        w=saturate(t*2.6);
        r+=t*f;
        f*=.55;p=p*2.072+float3(1,3,5);
    }
    return r;
}
float4 environment(float4 coords:SV_Position,float2 uv:TEXCOORD):SV_Target {
    float a=(uv.x-.5)*PI*2;
    float el=uv.y*2.12-.48;
    float3 ray=float3(sin(a)*cos(el),sin(el),cos(a)*cos(el));
    float3 sun=normalize(float3(-.46,.305,1));
    float s=saturate(dot(ray,sun));
    float h=saturate(ray.y);
    float3 horizon=lerp(float3(.72,.74,.55),float3(2.23,1.27,.572),pow(s,9));
    float3 sky=lerp(horizon,float3(.017,.184,.297),pow(saturate(h*2.27),.32));
    sky=lerp(sky,float3(.032,.13,.31),smoothstep(.46,1,h));
    sky+=float3(1,.64,.29)*(.049*pow(s,8)+.38*pow(s,68)+2.7*pow(s,760)+70*pow(s,18600));
    // Soft high altitude streaks behind the cumulus layer.
    float cirrus=octave(ray*float3(8,24,12)+float3(7,4,6));
    sky+=float3(.185,.153,.146)*smoothstep(.45,.775,cirrus)*(.64+s);
    float T=1;
    float3 radiance=0;
    if(ray.y>.013) {
        float start=.8/ray.y,end=min(3.24/ray.y,28.);
        float stepSize=clamp((end-start)/129,.016,.161);
        float jitter=frac(52.982*frac(dot(coords.xy,float2(.06711,.005837))));
        float t=start+stepSize*(.35+jitter*.38);
        [loop]for(int j=0;j<160;j++){
            if(t>end||T<.006)break;
            float3 p=ray*t;
            float d=density(p);
            if(d>.001) {
                float shadow=density(p+.084*sun)*.56+density(p+.23*sun)*.72+density(p+.51*sun)*1.23+density(p+.96*sun)*1.61;
                float transmit=exp(-shadow*1.77);
                float3 indirect=lerp(float3(.118,.153,.187),float3(.73,.74,.75),saturate((p.y-.9)*.65-d*.25));
                float edge=.25+.48*pow(s,6)+.76*pow(s,28)+1.66*pow(s,130);
                float3 direct=float3(2.36,1.25,.58)*(.27+edge)*transmit;
                float3 col=indirect*(.78+transmit*.33)+direct;
                col=lerp(col,horizon,saturate(t*.021-.038));
                float alpha=1-exp(-d*stepSize*14);
                radiance+=col*alpha*T;
                T*=1-alpha;
            }
            t+=stepSize;
        }
    }
    sky=radiance+sky*T;
    // Successive ridgelines with a sun-facing rock face and valley haze.
    if(ray.y<.212) {
        float3 range=normalize(float3(ray.x,0,ray.z));
        [unroll]for(int k=0;k<5;k++){
            float3 p=range*(4.1+k*1.32)+float3(4.7,k*18.3,7.1);
            float ht=mountain(p);
            float top=.046-.021*k+ht*(.118-.010*k);
            if(ray.y<top) {
                float depth=top-ray.y;
                float3 f=p+float3(0,depth*17,0);
                float rid=mountain(f);
                float slope=clamp((mountain(f+sun*.013)-rid)*7,-.5,.5);
                float3 tint=lerp(float3(.143,.17,.21),float3(.11,.155,.168),k*.245);
                tint*=.63+rid*.67+slope*.74;
                tint+=float3(1.12,.72,.48)*smoothstep(.097,.176,ray.y+rid*.039)*(.5+slope);
                float haze=saturate(.62-k*.083+depth*1.14+pow(s,4)*.11);
                sky=lerp(tint,horizon*.78,haze*haze);
            }
        }
    }
    // A faint prismatic bow above the falls in the eastern valley.
    float arc=acos(clamp(dot(ray,normalize(float3(.424,-.156,1))),-1,1));
    float3 bands=(arc-float3(.596,.581,.565))*56;
    float weight=T*smoothstep(.046,.16,ray.y);
    sky+=exp(-bands*bands)*float3(.157,.121,.152)*weight;
    return float4(max(sky,.001),1);
}
