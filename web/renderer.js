import * as T from 'three'
const src=GLSL_SOURCES
const clamp=(n,a,b)=>Math.max(a,Math.min(n,b))
export function renderer(canvas,game){
    const gpu=new T.WebGLRenderer({canvas,antialias:false,preserveDrawingBuffer:true,powerPreference:'high-performance'})
    const gl=gpu.getContext()
    const ext=gl.getExtension('WEBGL_debug_renderer_info')
    const software=ext&&/swiftshader|llvmpipe/i.test(gl.getParameter(ext.UNMASKED_RENDERER_WEBGL))
    const small=software||matchMedia('(pointer: coarse)').matches||gpu.capabilities.maxTextureSize<6144
    if(!gl.getExtension('EXT_color_buffer_float')&&!gl.getExtension('EXT_color_buffer_half_float'))
        throw Error('HDR 렌더링을 지원하는 WebGL 2 그래픽 장치가 필요합니다.')
    gpu.sortObjects=false
    gpu.autoClear=false
    gpu.debug.onShaderError=(ctx,program,v,f)=>{
        throw Error([ctx.getProgramInfoLog(program),ctx.getShaderInfoLog(v),ctx.getShaderInfoLog(f)].join('\n'))
    }
    const {vertices,indices,api,field,flight,camera:cam,transforms:m,ids}=game
    const volume=new T.Data3DTexture(field,64,64,64)
    volume.format=T.RedFormat
    volume.minFilter=volume.magFilter=T.LinearFilter
    volume.wrapS=volume.wrapT=volume.wrapR=T.RepeatWrapping
    volume.needsUpdate=true
    function target(width,height,depth=false,mips=false){
        return new T.WebGLRenderTarget(width,height,{
            type:T.HalfFloatType,depthBuffer:depth,generateMipmaps:mips,
            minFilter:mips?T.LinearMipmapLinearFilter:T.LinearFilter
        })
    }
    function shadowMap(w,h){
        const depth=new T.DepthTexture(w,h)
        depth.compareFunction=T.LessEqualCompare
        depth.minFilter=depth.magFilter=T.LinearFilter
        return new T.WebGLRenderTarget(w,h,{depthTexture:depth,format:T.RedFormat})
    }
    const shadows=small?shadowMap(3072,2048):shadowMap(6144,4096)
    const local=shadowMap(1024,1024)
    const sky=software?target(768,264):small?target(2048,704):target(4096,1408)
    sky.texture.wrapS=T.RepeatWrapping
    const hdr=target(1,1,true),mirror=target(1,1,true),bloom=target(1,1,false,true)
    hdr.depthTexture=new T.DepthTexture(1,1)
    const v4=()=>new T.Vector4(),v3=()=>new T.Vector3()
    const light=new T.Vector3(-.46,.305,1).normalize()
    const x=v3().crossVectors(new T.Vector3(0,1,0),light).normalize()
    const y=v3().crossVectors(light,x)
    function axis(v,d,offset=0){
        const a=v.clone().divideScalar(d)
        return v4().set(a.x,a.y,a.z,offset-38*a.y-380*a.z)
    }
    const u={eyeTime:v4(),rightTan:v4(),upTan:v4(),frontPass:v4(),light:axis(light,1),
        mapX:axis(x,590),mapY:axis(y,272),mapZ:axis(light,-2100,.5),viewport:v4(),
        screenSun:v4(),effects:v4(),craft:v4(),params:new T.Vector2(),
        field:volume,sky:sky.texture,shadow:shadows.depthTexture,craftShadow:local.depthTexture,
        mirror:null,scene:hdr.texture,depths:hdr.depthTexture,bloom:bloom.texture}
    const uniforms=Object.fromEntries(Object.entries(u).map(([k,value])=>[k,{value}]))
    const shader=(vs,fs,opts={})=>new T.RawShaderMaterial({
        name:vs+'-'+fs,uniforms,glslVersion:T.GLSL3,vertexShader:src[vs],fragmentShader:src[fs],
        side:T.DoubleSide,...opts
    })
    const solid=shader('vertex','surface')
    const alpha=shader('vertex','surface',{transparent:true,depthWrite:false,forceSinglePass:true})
    const terrain=shader('shadow','depth',{colorWrite:false}),craft=shader('local','depth',{colorWrite:false})
    const full=new T.Mesh(new T.PlaneGeometry(2,2),shader('quad','sky',{depthWrite:false}))
    full.frustumCulled=false
    const passes={}
    for(const name of ['sky','bloom','finish','atmosphere'])
        passes[name]=shader('quad',name,{depthWrite:false,depthTest:name==='sky'})
    const camera=new T.Camera()
    function quad(pass,dest){
        gpu.setRenderTarget(dest)
        full.material=passes[pass]
        gpu.render(full,camera)
    }
    // Buffer views share one copy of the native mesh, with separate ranges per visible batch.
    const buffer=new T.InterleavedBuffer(vertices,12)
    const index=new T.BufferAttribute(indices,1)
    const scene=new T.Scene(),pool=[]
    function makeMesh(){
        const geo=new T.BufferGeometry()
        geo.setIndex(index)
        ;['position','nrm','pigment','surfaceData'].forEach((name,i)=>
            geo.setAttribute(name,new T.InterleavedBufferAttribute(buffer,3,i*3)))
        const mesh=new T.Mesh(geo,solid)
        mesh.frustumCulled=false
        mesh.matrixAutoUpdate=false
        mesh.matrixWorldAutoUpdate=false
        mesh.onBeforeRender=()=>{
            u.params.set(mesh.a,mesh.b)
            mesh.material.uniformsNeedUpdate=true
        }
        return mesh
    }
    function setBatch(obj,k,material){
        const s=m[k+15]
        obj.visible=true
        obj.geometry.setDrawRange(ids[k],ids[k+1])
        obj.material=material
        obj.a=m[k+16];obj.b=m[k+17]
        obj.matrixWorld.set(
            m[k+6]*s,m[k+9]*s,m[k+12]*s,m[k+3],
            m[k+7]*s,m[k+10]*s,m[k+13]*s,m[k+4],
            m[k+8]*s,m[k+11]*s,m[k+14]*s,m[k+5],
            0,0,0,1)
    }
    function draw(count,shadow=false){
        for(let i=0;i<count;i++){
            if(!pool[i]){
                pool[i]=makeMesh()
                scene.add(pool[i])
            }
            setBatch(pool[i],i*18,shadow?terrain:ids[i*18+2]?alpha:solid)
        }
        for(let i=count;i<pool.length;i++)pool[i].visible=false
        gpu.render(scene,camera)
    }
    const ship=makeMesh()
    // Both lighting caches are independent of the pilot and time.
    quad('atmosphere',sky)
    gpu.setRenderTarget(shadows)
    gpu.clear()
    draw(api.terrain(),true)
    let quality=small?0:2,aspect=1,scale=1
    function resize(q=quality){
        quality=q
        const ratio=Math.min(devicePixelRatio,2,Math.sqrt(8500000/(innerWidth*innerHeight)))
        const w=Math.floor(innerWidth*ratio),h=Math.floor(innerHeight*ratio)
        aspect=w/h
        if(canvas.width!==w||canvas.height!==h)gpu.setSize(w,h,false)
        scale=Math.min(q===0?.71:q===1?1:clamp(1800/h,1,2),Math.sqrt(8500000/(w*h)),gpu.capabilities.maxTextureSize/Math.max(w,h))
        const a=Math.max(4,Math.floor(w*scale)),b=Math.max(4,Math.floor(h*scale))
        const d=q===0?3:2
        hdr.setSize(a,b)
        mirror.setSize(Math.floor(a/d),Math.floor(b/d))
        bloom.setSize(Math.floor(a/4),Math.floor(b/4))
        u.viewport.set(a,b,1/a,1/b)
    }
    resize()
    function project(x,y,z){
        x-=cam[0];y-=cam[1];z-=cam[2]
        const dot=i=>x*cam[i]+y*cam[i+1]+z*cam[i+2]
        const depth=dot(9),s=1/(Math.max(.1,depth)*cam[12])
        return [dot(3)*s/aspect,dot(6)*s,depth]
    }
    function render(time,mode,orbit,pitch,zoom,dim){
        const view=reflect=>api.view(time,aspect,mode,orbit,pitch,zoom,reflect)
        const count=view(1)
        u.effects.set(flight[11],flight[10],dim,quality===2&&scale<=1?1:quality)
        u.craft.set(flight[0],flight[1],flight[2],mode===2?0:1)
        gpu.setRenderTarget(local)
        gpu.clear()
        if(mode!==2){
            for(let k=0;k<count*18;k+=18)if(ids[k]===game.ship){
                setBatch(ship,k,craft)
                gpu.render(ship,camera)
                break
            }
        }
        for(const reflect of [1,0]){
            const n=reflect?count:view(0)
            const dest=reflect?mirror:hdr
            u.eyeTime.fromArray(cam).w=time
            u.rightTan.fromArray(cam,3).w=cam[12]*aspect
            u.upTan.fromArray(cam,6).w=cam[12]
            u.frontPass.fromArray(cam,9).w=reflect
            uniforms.mirror.value=reflect?null:mirror.texture
            gpu.setRenderTarget(dest)
            gpu.clear()
            quad('sky',dest)
            draw(n)
        }
        const [a,b,d]=project(cam[0]+light.x,cam[1]+light.y,cam[2]+light.z)
        u.screenSun.set(.5+a*.5,.5+b*.5,Math.abs(a)<1.18&&Math.abs(b)<1.12?d:-1,
            clamp(10*(1-Math.max(Math.abs(a),Math.abs(b))),0,1))
        quad('bloom',bloom)
        quad('finish',null)
    }
    return {resize,render,project,get quality(){return quality}}
}
