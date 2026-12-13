// Translate only the HLSL subset used in this game's shader sources at build time.
import {readFileSync} from 'node:fs'
const read=name=>readFileSync('src/'+name+'.hlsl','utf8').replaceAll('\r','')
const scene=read('scene'),finish=read('finish'),atm=read('atmosphere')
function glsl(src){
    return src.replace(/\[(unroll|loop)\]|:SV_\w+|:TEXCOORD|static /g,'')
        .replace(/int m=int/g,'float m=floor').replaceAll('for(int ','for(float ')
        .replace(/(?<![\w.])(\d+)(?![\w.])/g,'$1.0')
        .replace(/float([234])\b/g,'vec$1').replaceAll('lerp(','mix(')
        .replaceAll('atan2(','atan(').replaceAll('frac(','fract(').replaceAll('fmod(','mod(')
        .replaceAll('ddx(','dFdx(').replaceAll('ddy(','dFdy(')
        .replace(/(\w+)\.SampleLevel\(\w+,/g,'textureLod($1,')
        .replace(/(textureLod\((?:field|depths),.*?\))/g,'$1.r')
        .replace(/vec3 (col|radiance|glow|emission)=0\.0;/g,'vec3 $1=vec3(0.);')
        .replace(/mix\(f0,1\.0?,/g,'mix(f0,vec3(1.),')
        .replace('mix(.039,c','mix(vec3(.039),c')
        .replace('mix(color,dot(color,luma)','mix(color,vec3(dot(color,luma))')
        .replace('min(4.0,env(reflected))','min(env(reflected),4.)')
        .replace('min(10.0,c)','min(c,10.)')
        .replace('pow(max(color,.00001),.471)','pow(max(color,.00001),vec3(.471))')
        .replace('>.99996;','>.99996?1.:0.;')
        .replace('mul(float2x2(-.7374,-.6755,.6755,-.7374),r)','mat2(-.7374,.6755,-.6755,-.7374)*r')
        .replace('vec2(.126,.203)','vec2(.126,-.203)')
        .replace('smoothstep(.72,.47,N.y)','(1.-smoothstep(.47,.72,N.y))')
        .replace('smoothstep(.104,.062,length(g+lightPos*.73))','(1.-smoothstep(.062,.104,length(g+lightPos*.73)))')
        .replace('smoothstep(.197,.135,length(g+lightPos*1.38))','(1.-smoothstep(.135,.197,length(g+lightPos*1.38)))')
        .replaceAll('axisX.w','params.x').replaceAll('axisY.w','params.y')
}
const precision=`
precision highp float;
precision highp int;
precision highp sampler3D;
precision highp sampler2D;
precision highp sampler2DShadow;
#define saturate(x) clamp((x),0.,1.)
#define clip(x) if((x)<0.)discard
uniform sampler3D field;
`
const common=precision+`
uniform vec4 eyeTime,rightTan,upTan,frontPass,light,mapX,mapY,mapZ,viewport,screenSun,effects,craft;
uniform vec2 params;
uniform sampler2D sky,mirror,scene,depths,bloom;
uniform sampler2DShadow shadow,craftShadow;
`+glsl(scene.slice(scene.indexOf('static const'),scene.indexOf('float4 full')))
const lightSpace=glsl(scene.slice(scene.indexOf('float3 worldToLight'),scene.indexOf('struct Attributes'))+
    scene.slice(scene.indexOf('float3 craftClip'),scene.indexOf('float4 craftVS')))
const vary='struct Vary {vec4 sv;vec3 p;vec3 n;vec3 col;vec3 data;};\n'
const in3D='in vec3 position,nrm,pigment,surfaceData;uniform mat4 modelMatrix;\n'
const quad=`precision highp float;
in vec3 position;
out vec2 coord;
void main(){coord=position.xy*.5+.5;gl_Position=vec4(position.xy,1.,1.);}`
const frag='in vec2 coord;out vec4 result;\n'
const post=common+frag+glsl(finish.slice(0,finish.indexOf('    float4 hud')))+'return vec4(color,1.);}\n'
const shaders={
    quad,
    atmosphere:precision+frag+glsl(atm.slice(atm.indexOf('static const')))+
        'void main(){result=environment(gl_FragCoord,coord);}',
    sky:common+frag+`
void main(){
    vec2 v=coord*2.-1.;
    result=vec4(env(normalize(frontPass.xyz+rightTan.xyz*(v.x*rightTan.w)+upTan.xyz*(v.y*upTan.w))),1.);
}`,
    shadow:common+in3D+lightSpace+`
void main(){
    vec3 a=worldToLight(position);
    gl_Position=vec4(a.xy,a.z*2.-1.,1.);
}`,
    local:common+in3D+lightSpace+`
void main(){
    vec3 a=craftClip((modelMatrix*vec4(position,1.)).xyz);
    gl_Position=vec4(a.xy,a.z*2.-1.,1.);
}`,
    depth:'precision highp float;out vec4 result;void main(){result=vec4(0.);}',
    vertex:common+in3D+vary+`
out vec3 P,N,C,D;
void main(){
    Vary i=Vary(vec4(0.),position,nrm,pigment,surfaceData);
    `+glsl(scene.slice(scene.indexOf('    float3 p=i.p;'),scene.indexOf('    o.p=origin')))+`
    P=(modelMatrix*vec4(p,1.)).xyz;
    N=mat3(modelMatrix)*nrm;
    C=pigment;
    D=surfaceData;
    vec3 q=P-eye;
    float d=dot(q,frontPass.xyz);
    gl_Position=vec4(dot(q,rightTan.xyz)/rightTan.w,dot(q,upTan.xyz)/upTan.w,
                     2.*(d-nearZ)*(farZ/(farZ-nearZ))-d,d);
}`,
    surface:common+lightSpace+vary+`
in vec3 P,N,C,D;
out vec4 result;
float visibility(vec3 p,vec3 n){
    vec3 a=worldToLight(p+n*.129+sun*.11);
    if(max(abs(a.x),abs(a.y))>.998)return 1.;
    a.xy=a.xy*.5+.5;
    float v=0.;
    vec2 stepUV=.92/vec2(textureSize(shadow,0));
    for(int y=-1;y<=1;y++)for(int x=-1;x<=1;x++)
        v+=texture(shadow,vec3(a.xy+vec2(x,y)*stepUV,a.z));
    vec3 b=craftClip(p+.019*sun+.009*n);
    if(max(abs(b.x),abs(b.y))<.999 && b.z>0. && craft.w>0.)
        v*=texture(craftShadow,vec3(b.xy*.5+.5,min(.999,b.z)));
    return v/9.;
}
`+glsl(scene.slice(scene.indexOf('float3 fog(')))+`
void main(){
    if(frontPass.w>.5 && P.y<-.02)discard;
    result=surfacePS(Vary(gl_FragCoord,P,N,C,D));
}`,
    bloom:post+'void main(){result=bloomPS(gl_FragCoord,coord);}',
    finish:post+'void main(){result=finishPS(gl_FragCoord,coord);}'
}
export default shaders
