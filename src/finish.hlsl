float depthAt(float2 uv){
    float d=depths.SampleLevel(linearTex,uv,0);
    return nearZ/(1-d*(1-nearZ/farZ));
}
float3 tex(float2 uv){return scene.SampleLevel(linearTex,uv,0).rgb;}
float4 bloomPS(float4 sv:SV_Position,float2 uv:TEXCOORD):SV_Target{
    float3 col=0;
    [unroll]for(int y=-1;y<=1;y++)[unroll]for(int x=-1;x<=1;x++){
        float3 c=tex(uv+float2(x,y)*1.57*viewport.zw);
        col+=min(10,c)*smoothstep(.57,1.87,dot(c,luma));
    }
    return float4(col/9,1);
}
float occlusion(float2 uv,float z,float2 pixel){
    float occ=0;
    float rad=clamp(328./(z+.5),2.8,28);
    float phi=hash(pixel)*6.28318;
    float2 r=float2(cos(phi),sin(phi));
    [unroll]for(int k=0;k<9;k++){
        float2 d=r*(rad*(.27+k*.101))*viewport.zw;
        float a=z-depthAt(uv+d);
        float b=z-depthAt(uv-d);
        float w=.041+z*.026;
        float oa=saturate(a/w*6-.085)*saturate(1-a/(w*6));
        float ob=saturate(b/w*6-.085)*saturate(1-b/(w*6));
        occ+=max(oa,ob)*saturate(.4+(a+b)*3/w);
        r=mul(float2x2(-.7374,-.6755,.6755,-.7374),r);
    }
    return 1-.41*occ/9;
}
float3 aa(float2 uv) {
    float2 d=viewport.zw;
    float3 c=tex(uv);
    float3 l=tex(uv-float2(d.x,0)),r=tex(uv+float2(d.x,0));
    float3 u=tex(uv-float2(0,d.y)),b=tex(uv+float2(0,d.y));
    float2 edge=float2(dot(u-b,luma),dot(r-l,luma));
    float e=max(abs(edge.x),abs(edge.y));
    float2 stepUV=edge*d*.63/max(.02,e);
    float3 smoothColor=(tex(uv+stepUV)+tex(uv-stepUV))*.5;
    return lerp(c,smoothColor,saturate(e*2.7)*.83);
}
float4 finishPS(float4 sv:SV_Position,float2 uv:TEXCOORD):SV_Target {
    float2 radial=(uv-.5)*float2(viewport.x/viewport.y,1);
    float vignette=dot(radial,radial);
    float z=depthAt(uv);
    float3 color=aa(uv);
    if(effects.w>1.5){
        float2 o=viewport.zw*.53;
        float3 resolved=(tex(uv+o)+tex(uv-o)+tex(uv+float2(o.x,-o.y))+tex(uv+float2(-o.x,o.y)))*.25;
        color=lerp(color,resolved,.72);
    }
    if(z<690&&effects.w>.5)color*=occlusion(uv,z,sv.xy);
    float3 glow=0;
    float2 v=viewport.zw*6.6;
    [unroll]for(int k=0;k<5;k++){
        float w=1./(1+k*.53);
        float2 off=v*exp2(k)*.51;
        glow+=w*(bloom.SampleLevel(linearTex,uv+off,k).rgb+bloom.SampleLevel(linearTex,uv-off,k).rgb+
           bloom.SampleLevel(linearTex,uv+float2(off.x,-off.y),k).rgb+bloom.SampleLevel(linearTex,uv+float2(-off.x,off.y),k).rgb)*.25;
    }
    color+=glow*.082;
    if(screenSun.z>0) {
        float2 toSun=screenSun.xy-uv;
        float2 off=toSun*float2(viewport.x/viewport.y,1);
        float sunDist=length(off);
        float shaft=0;
        float j=hash(sv.xy);
        [unroll]for(int k=0;k<19;k++){
            float2 pos=uv+toSun*((k+j)*.045);
            float open=depths.SampleLevel(linearTex,pos,0)>.99996;
            shaft+=open*saturate(dot(tex(pos),luma)*.72);
        }
        float3 tint=float3(1,.601,.213);
        color+=shaft/19*tint*exp(-sunDist*2.77)*.17;
        float2 g=radial-off*.0;
        float2 lightPos=g+off;
        color+=screenSun.w*(float3(.032,.015,.006)*smoothstep(.104,.062,length(g+lightPos*.73))+
              float3(.009,.024,.017)*smoothstep(.197,.135,length(g+lightPos*1.38)));
    }
    color*=.96-.28*vignette;
    color=lerp(color,dot(color,luma),.018);
    color*=float3(1.026,1.008,.96);
    color=lerp(color,color*float3(1.22,.53,.22),effects.x*.44*vignette);
    color+=effects.y*amber*.039;
    color*=.68;
    color=saturate((color*(2.51*color+.03))/(color*(2.43*color+.59)+.14));
    color=pow(max(color,.00001),.471);
    color=lerp(float3(.031,.049,.058),float3(1,.992,.959),color);
    color+=(hash(sv.xy+frac(time)*42)-.5)*.016;
    color=lerp(color,float3(.022,.076,.084),effects.z);
    float4 hud=ui.SampleLevel(linearTex,uv,0);
    return float4(color*(1-hud.a)+hud.rgb,1.);
}
