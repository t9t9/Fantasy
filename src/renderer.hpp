#pragma once
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <d3d11.h>
#include <wrl/client.h>
#include "world.hpp"
#include "effects.hpp"
using Microsoft::WRL::ComPtr;

inline void verify(HRESULT hr,const char *name){
    if(FAILED(hr)){
        char msg[256];snprintf(msg,256,"%s (HRESULT %08lx)",name,(unsigned long)hr);
        throw std::runtime_error(msg);
    }
}
#define DX(x) verify((x),#x)
struct Texture {
    ComPtr<ID3D11Texture2D> tex;
    ComPtr<ID3D11RenderTargetView> target;
    ComPtr<ID3D11DepthStencilView> depth;
    ComPtr<ID3D11ShaderResourceView> srv;
};
struct Vec4 {V p;float w;};
struct Frame {
    Vec4 eye,right,up,front,sun,lx,ly,lz;
    float viewport[4],sunPos[4],effects[4];
    Vec4 craft;
};
struct Instance {Vec4 p,x,y,z;};
struct Renderer {
    ComPtr<ID3D11Device> gpu;
    ComPtr<ID3D11DeviceContext> ctx;
    ComPtr<IDXGISwapChain> swap;
    ComPtr<ID3D11InputLayout> layout;
    ComPtr<ID3D11VertexShader> surface,fullscreen,shadowPass,craftPass;
    ComPtr<ID3D11PixelShader> scenePS,skyPS,bloomPS,postPS,bakePS;
    ComPtr<ID3D11Buffer> vertices,indices,frame,object;
    ComPtr<ID3D11ShaderResourceView> noise;
    ComPtr<ID3D11SamplerState> repeat,clamp,shadowFilter;
    ComPtr<ID3D11RasterizerState> noCull;
    ComPtr<ID3D11DepthStencilState> noWrite,depthWrite,disabled;
    ComPtr<ID3D11BlendState> alpha;
    Texture back,sky,shadow,localShadow,mirror,mirrorZ,hdr,depth,bloom,hud;
    int W=0,H=0,rw=0,rh=0,quality=2;
    World w;
    Frame globals{};
    static constexpr DXGI_FORMAT rgba=DXGI_FORMAT_R16G16B16A16_FLOAT;
    Texture texture(int width,int height,DXGI_FORMAT fmt=rgba,bool z=false,bool mip=false,bool render=true){
        Texture t;
        D3D11_TEXTURE2D_DESC d{};
        d.Width=width;d.Height=height;d.MipLevels=mip?0:1;d.ArraySize=1;d.Format=z?DXGI_FORMAT_R32_TYPELESS:fmt;
        d.SampleDesc.Count=1;d.BindFlags=D3D11_BIND_SHADER_RESOURCE|(z?D3D11_BIND_DEPTH_STENCIL:render?D3D11_BIND_RENDER_TARGET:0);
        d.MiscFlags=mip?D3D11_RESOURCE_MISC_GENERATE_MIPS:0;
        DX(gpu->CreateTexture2D(&d,nullptr,&t.tex));
        D3D11_SHADER_RESOURCE_VIEW_DESC v{};
        v.ViewDimension=D3D11_SRV_DIMENSION_TEXTURE2D;v.Texture2D.MipLevels=UINT(-1);
        v.Format=z?DXGI_FORMAT_R32_FLOAT:fmt;
        DX(gpu->CreateShaderResourceView(t.tex.Get(),&v,&t.srv));
        if(z){
            D3D11_DEPTH_STENCIL_VIEW_DESC ds{};
            ds.ViewDimension=D3D11_DSV_DIMENSION_TEXTURE2D;ds.Format=DXGI_FORMAT_D32_FLOAT;
            DX(gpu->CreateDepthStencilView(t.tex.Get(),&ds,&t.depth));
        }else if(render)DX(gpu->CreateRenderTargetView(t.tex.Get(),nullptr,&t.target));
        return t;
    }
    void buffer(ComPtr<ID3D11Buffer>& b,UINT type,int bytes,const void* data=nullptr){
        D3D11_BUFFER_DESC d{};d.ByteWidth=bytes;d.BindFlags=type;
        d.Usage=data?D3D11_USAGE_IMMUTABLE:D3D11_USAGE_DYNAMIC;
        d.CPUAccessFlags=data?0:D3D11_CPU_ACCESS_WRITE;
        D3D11_SUBRESOURCE_DATA info{};info.pSysMem=data;
        DX(gpu->CreateBuffer(&d,data?&info:nullptr,&b));
    }
    template<class T> void update(ID3D11Buffer* b,const T& data) {
        D3D11_MAPPED_SUBRESOURCE m{};
        DX(ctx->Map(b,0,D3D11_MAP_WRITE_DISCARD,0,&m));
        memcpy(m.pData,&data,sizeof(T));ctx->Unmap(b,0);
    }
    void size(int width,int height,int q){
        if(W==width&&H==height&&quality==q)return;
        ctx->OMSetRenderTargets(0,nullptr,nullptr);
        clearInputs();
        W=width;H=height;quality=q;
        float scale=q==0?.71f:q==1?1.f:std::clamp(1800.f/height,1.f,2.f);
        rw=std::max(1,int(W*scale));rh=std::max(1,int(H*scale));
        back={};hdr={};depth={};bloom={};mirror={};mirrorZ={};hud={};
        if(swap) {
            DX(swap->ResizeBuffers(0,W,H,DXGI_FORMAT_UNKNOWN,0));
            DX(swap->GetBuffer(0,IID_PPV_ARGS(&back.tex)));
            DX(gpu->CreateRenderTargetView(back.tex.Get(),nullptr,&back.target));
        } else back=texture(W,H,DXGI_FORMAT_B8G8R8A8_UNORM);
        hdr=texture(rw,rh);depth=texture(rw,rh,rgba,true);
        int d=q==0?3:2;
        mirror=texture(rw/d,rh/d);mirrorZ=texture(rw/d,rh/d,rgba,true);
        bloom=texture(rw/4,rh/4,rgba,false,true);
        hud=texture(W,H,DXGI_FORMAT_B8G8R8A8_UNORM,false,false,false);
    }
    void init(HWND window,int width,int height,int q=2){
        DXGI_SWAP_CHAIN_DESC sd{};
        sd.BufferDesc.Width=width;sd.BufferDesc.Height=height;
        sd.BufferDesc.Format=DXGI_FORMAT_B8G8R8A8_UNORM;
        sd.SampleDesc.Count=1;sd.BufferUsage=DXGI_USAGE_RENDER_TARGET_OUTPUT;
        sd.BufferCount=2;sd.OutputWindow=window;sd.Windowed=true;sd.SwapEffect=DXGI_SWAP_EFFECT_FLIP_DISCARD;
        D3D_FEATURE_LEVEL level=D3D_FEATURE_LEVEL_11_0;
        DX(D3D11CreateDeviceAndSwapChain(nullptr,D3D_DRIVER_TYPE_HARDWARE,nullptr,D3D11_CREATE_DEVICE_BGRA_SUPPORT,&level,1,
            D3D11_SDK_VERSION,window?&sd:nullptr,window?swap.GetAddressOf():nullptr,&gpu,nullptr,&ctx));
        if(swap){
            ComPtr<IDXGIFactory> factory;
            DX(swap->GetParent(IID_PPV_ARGS(&factory)));
            factory->MakeWindowAssociation(window,DXGI_MWA_NO_ALT_ENTER);
        }
        size(width,height,q);
        DX(gpu->CreateVertexShader(surfaceVSCode,sizeof(surfaceVSCode),nullptr,&surface));
        DX(gpu->CreateVertexShader(fullCode,sizeof(fullCode),nullptr,&fullscreen));
        DX(gpu->CreateVertexShader(craftVSCode,sizeof(craftVSCode),nullptr,&craftPass));
        localShadow=texture(1024,1024,rgba,true);
        DX(gpu->CreateVertexShader(shadowVSCode,sizeof(shadowVSCode),nullptr,&shadowPass));
        DX(gpu->CreatePixelShader(surfacePSCode,sizeof(surfacePSCode),nullptr,&scenePS));
        DX(gpu->CreatePixelShader(skyPSCode,sizeof(skyPSCode),nullptr,&skyPS));
        DX(gpu->CreatePixelShader(environmentCode,sizeof(environmentCode),nullptr,&bakePS));
        DX(gpu->CreatePixelShader(bloomPSCode,sizeof(bloomPSCode),nullptr,&bloomPS));
        DX(gpu->CreatePixelShader(finishPSCode,sizeof(finishPSCode),nullptr,&postPS));
        D3D11_INPUT_ELEMENT_DESC input[]={
            {"POSITION",0,DXGI_FORMAT_R32G32B32_FLOAT,0,0,D3D11_INPUT_PER_VERTEX_DATA,0},
            {"NORMAL",0,DXGI_FORMAT_R32G32B32_FLOAT,0,12,D3D11_INPUT_PER_VERTEX_DATA,0},
            {"COLOR",0,DXGI_FORMAT_R32G32B32_FLOAT,0,24,D3D11_INPUT_PER_VERTEX_DATA,0},
            {"TEXCOORD",0,DXGI_FORMAT_R32G32B32_FLOAT,0,36,D3D11_INPUT_PER_VERTEX_DATA,0}};
        DX(gpu->CreateInputLayout(input,4,surfaceVSCode,sizeof(surfaceVSCode),&layout));
        D3D11_RASTERIZER_DESC rs{};
        rs.FillMode=D3D11_FILL_SOLID;rs.CullMode=D3D11_CULL_NONE;rs.DepthClipEnable=TRUE;
        DX(gpu->CreateRasterizerState(&rs,&noCull));
        ctx->RSSetState(noCull.Get());
        D3D11_DEPTH_STENCIL_DESC ds{};
        ds.DepthEnable=1;ds.DepthFunc=D3D11_COMPARISON_LESS_EQUAL;ds.DepthWriteMask=D3D11_DEPTH_WRITE_MASK_ALL;
        DX(gpu->CreateDepthStencilState(&ds,&depthWrite));
        ds.DepthWriteMask=D3D11_DEPTH_WRITE_MASK_ZERO;
        DX(gpu->CreateDepthStencilState(&ds,&noWrite));
        ds.DepthEnable=0;DX(gpu->CreateDepthStencilState(&ds,&disabled));
        D3D11_BLEND_DESC blend{};
        blend.RenderTarget[0]={TRUE,D3D11_BLEND_SRC_ALPHA,D3D11_BLEND_INV_SRC_ALPHA,D3D11_BLEND_OP_ADD,D3D11_BLEND_ONE,
            D3D11_BLEND_INV_SRC_ALPHA,D3D11_BLEND_OP_ADD,D3D11_COLOR_WRITE_ENABLE_ALL};
        DX(gpu->CreateBlendState(&blend,&alpha));
        D3D11_SAMPLER_DESC s{};s.Filter=D3D11_FILTER_MIN_MAG_MIP_LINEAR;
        s.AddressU=s.AddressV=s.AddressW=D3D11_TEXTURE_ADDRESS_WRAP;s.MaxLOD=D3D11_FLOAT32_MAX;
        s.ComparisonFunc=D3D11_COMPARISON_NEVER;
        DX(gpu->CreateSamplerState(&s,&repeat));
        s.AddressU=s.AddressV=s.AddressW=D3D11_TEXTURE_ADDRESS_CLAMP;
        DX(gpu->CreateSamplerState(&s,&clamp));
        s.Filter=D3D11_FILTER_COMPARISON_MIN_MAG_LINEAR_MIP_POINT;s.ComparisonFunc=D3D11_COMPARISON_LESS_EQUAL;
        DX(gpu->CreateSamplerState(&s,&shadowFilter));
        ID3D11SamplerState* samplers[]={repeat.Get(),clamp.Get(),shadowFilter.Get()};
        ctx->PSSetSamplers(0,3,samplers);
        std::vector<uint8_t> random(64*64*64);postal_volume(random.data(),UINT(random.size()));
        D3D11_TEXTURE3D_DESC n{};n.Width=n.Height=n.Depth=64;n.MipLevels=1;n.Format=DXGI_FORMAT_R8_UNORM;
        n.BindFlags=D3D11_BIND_SHADER_RESOURCE;n.Usage=D3D11_USAGE_IMMUTABLE;
        D3D11_SUBRESOURCE_DATA data{random.data(),64,4096};
        ComPtr<ID3D11Texture3D> volume;
        DX(gpu->CreateTexture3D(&n,&data,&volume));
        DX(gpu->CreateShaderResourceView(volume.Get(),nullptr,&noise));
        ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
        sky=texture(4096,1408);
        target(&sky,nullptr,4096,1408);
        ctx->PSSetShaderResources(0,1,noise.GetAddressOf());
        quad(bakePS.Get());
        ctx->Flush();
        w.make();
        buffer(vertices,D3D11_BIND_VERTEX_BUFFER,int(w.v.size()*sizeof(Vertex)),w.v.data());
        buffer(indices,D3D11_BIND_INDEX_BUFFER,int(w.idx.size()*4),w.idx.data());
        w.v.clear();w.v.shrink_to_fit();w.idx.clear();w.idx.shrink_to_fit();
        buffer(frame,D3D11_BIND_CONSTANT_BUFFER,sizeof(Frame));
        buffer(object,D3D11_BIND_CONSTANT_BUFFER,sizeof(Instance));
        ID3D11Buffer* buffers[]={frame.Get(),object.Get()};
        ctx->VSSetConstantBuffers(0,2,buffers);
        ctx->PSSetConstantBuffers(0,2,buffers);
        UINT stride=sizeof(Vertex),offset=0;
        ctx->IASetVertexBuffers(0,1,vertices.GetAddressOf(),&stride,&offset);
        ctx->IASetIndexBuffer(indices.Get(),DXGI_FORMAT_R32_UINT,0);
        // Static geometry is baked into an orthographic shadow map once.
        shadow=texture(6144,4096,rgba,true);
        V center{0,38,380},x=norm(cross(Y,sunDir())),y=cross(sunDir(),x);
        x=x/590;y=y/272;V z=-sunDir()/2100;
        globals.lx={x,-dot(center,x)};globals.ly={y,-dot(center,y)};globals.lz={z,.5f-dot(center,z)};
        update(frame.Get(),globals);
        target(nullptr,&shadow,6144,4096);
        geometry();ctx->VSSetShader(shadowPass.Get(),nullptr,0);ctx->PSSetShader(nullptr,nullptr,0);
        for(auto& r:w.land)draw(r);
        ctx->OMSetRenderTargets(0,nullptr,nullptr);
    }
    void target(Texture* t,Texture* z,int width,int height){
        D3D11_VIEWPORT vp{0,0,float(width),float(height),0,1};ctx->RSSetViewports(1,&vp);
        ctx->OMSetRenderTargets(t?1:0,t?t->target.GetAddressOf():nullptr,z?z->depth.Get():nullptr);
        if(z)ctx->ClearDepthStencilView(z->depth.Get(),D3D11_CLEAR_DEPTH,1,0);
    }
    void geometry(){
        ctx->OMSetDepthStencilState(depthWrite.Get(),0);
        ctx->IASetInputLayout(layout.Get());
        ctx->VSSetShader(surface.Get(),nullptr,0);ctx->PSSetShader(scenePS.Get(),nullptr,0);
    }
    void quad(ID3D11PixelShader* ps,bool depthTest=false){
        ctx->OMSetDepthStencilState(depthTest?noWrite.Get():disabled.Get(),0);
        ctx->IASetInputLayout(nullptr);
        ctx->VSSetShader(fullscreen.Get(),nullptr,0);ctx->PSSetShader(ps,nullptr,0);
        ctx->Draw(3,0);
    }
    void clearInputs(){
        ID3D11ShaderResourceView* none[9]={};ctx->PSSetShaderResources(0,9,none);
    }
    void model(V p={},Basis b={},float s=1,float val=0,float val2=0){
        Instance i{{p,s},{b.x,val},{b.y,val2},{b.z,0}};
        update(object.Get(),i);
    }
    void draw(const Range& r){ctx->DrawIndexed(r.count,r.first,0);}
    void view(Camera cam,const Flight& f,float t,bool reflect,bool hideShip) {
        int divisor=reflect?(quality==0?3:2):1;
        if(reflect){
            cam.p.y=-cam.p.y;
            cam.frame.x.y*=-1;cam.frame.y.y*=-1;cam.frame.z.y*=-1;
        }
        target(reflect?&mirror:&hdr,reflect?&mirrorZ:&depth,rw/divisor,rh/divisor);
        globals.eye={cam.p,t};globals.right={cam.frame.x,cam.tanFov*cam.aspect};
        globals.up={cam.frame.y,cam.tanFov};globals.front={cam.frame.z,reflect?1.f:0.f};
        globals.sun={sunDir(),0};
        V sv=cam.project(cam.p+sunDir());
        globals.sunPos[0]=.5f+sv.x*.5f;globals.sunPos[1]=.5f-sv.y*.5f;
        globals.sunPos[2]=(fabsf(sv.x)<1.18f&&fabsf(sv.y)<1.12f)?sv.z:-1;
        globals.sunPos[3]=sat(10*(1-std::max(fabsf(sv.x),fabsf(sv.y))));
        globals.viewport[0]=float(rw);globals.viewport[1]=float(rh);
        globals.viewport[2]=1.f/rw;globals.viewport[3]=1.f/rh;
        update(frame.Get(),globals);
        ID3D11ShaderResourceView* inputs[]={noise.Get(),sky.srv.Get(),shadow.srv.Get(),reflect?nullptr:mirror.srv.Get()};
        ctx->PSSetShaderResources(0,4,inputs);
        ctx->PSSetShaderResources(8,1,localShadow.srv.GetAddressOf());
        geometry();
        model();
        for(auto& r:w.land)if(cam.visible(r.center,r.radius))draw(r);
        if(!reflect)draw(w.sea);
        for(auto [pos,yaw]:w.wheels){
            if(!cam.visible(pos,5))continue;
            model(pos,rotation(yaw,0,t*.59f));draw(w.paddle);
        }
        for(auto p:w.mills) {
            if(!cam.visible(p,8))continue;
            model(p,rotation(0,0,t*.61f+p.z));draw(w.mill);
        }
        for(unsigned j=0;j<w.balloons.size();j++){
            V p=w.balloons[j]+V{3*sinf(j+t*.07f),1.29f*sinf(t*.48f+j),0};
            if(!cam.visible(p,15))continue;
            model(p,rotation(t*.06f,0,.045f*sinf(t*.54f+j)),2.95f+.7f*(j%6),float(j%2));
            draw(w.airship);
        }
        for(int j=0;j<6;j++) {
            V p=V{j*47.f-90,35+j*6.f,118+j*84.f}+dir(t*.094f+j)*51;
            if(cam.visible(p,47)){model(p,rotation(-t*.094f,0,0));draw(w.birds);}
        }
        if(!f.free)for(unsigned i=f.next;i<std::min(f.next+2,12u);i++){
            Gate g=postal_gate(i);
            model(g.p,rotation(g.yaw,0,t*.108f),g.r,i==f.next?7.f+1.8f*sinf(t*2.61f):.36f);
            draw(w.gate);
        }
        if(!hideShip){
            auto b=rotation(f.yaw,.018f*sinf(t*.82f)+f.vy*.015f,f.bank+.024f*sinf(t*1.23f));
            V ship=f.p+Y*.17f*sinf(t*1.46f);
            model(ship,b);draw(w.ship);
            for(float side:{-1.f,1.f}){
                Basis rot=rotation(0,0,f.propeller*side);
                model(ship+b.apply({side*2.43f,-.94f,-2.24f}),{b.apply(rot.x),b.apply(rot.y),b.z});
                draw(w.prop);
            }
        }
        quad(skyPS.Get(),true);
        geometry();
        ctx->OMSetBlendState(alpha.Get(),nullptr,0xffffffff);
        ctx->OMSetDepthStencilState(noWrite.Get(),0);
        model();for(auto &r:w.transparent)draw(r);
        if(!reflect){
            model(f.p,rotation(t*.013f));draw(w.glitter);
            for(auto& water:w.streams) {
                V spray=water.p+water.d*water.w*2.26f-Y*water.h;
                if(!cam.visible(spray,10)||(spray-cam.p).length()>350)continue;
                for(int i=0;i<6;i++){
                    float u=fmodf(100+t*.45f+i*.166666f,1.f);
                    V p=spray+Y*(u*5+1)+V{sinf(i*2.7f+u),0,cosf(i*2.7f+u)}*water.w*(.57f+u);
                    model(p,cam.frame,(1.76f+u)*water.w,.569f*(1-u),u);draw(w.cloud);
                }
            }
            for(auto p:w.vents){
                if(!cam.visible(p,19)||(p-cam.p).length()>420)continue;
                for(int i=0;i<7;i++){
                    float u=fmodf(t*.213f+p.x*.5f+i/7.f+500,1.f);
                    V a=p+V{u*u*8,1+u*11,sinf(u*2.4f)};
                    model(a,cam.frame,.78f+u*3.9f,.77f*(1-u),u);draw(w.cloud);
                }
            }
        }
        ctx->OMSetBlendState(nullptr,nullptr,0xffffffff);
        clearInputs();
    }
    void render(Camera cam,const Flight& f,float t,float dim,bool hideShip=false){
        globals.effects[0]=f.impact;globals.effects[1]=f.flash;globals.effects[2]=dim;globals.effects[3]=quality==2&&rw==W?1.f:float(quality);
        globals.craft={f.p,hideShip?0.f:1.f};
        globals.sun={sunDir(),0};
        update(frame.Get(),globals);
        target(nullptr,&localShadow,1024,1024);
        if(!hideShip){
            geometry();ctx->VSSetShader(craftPass.Get(),nullptr,0);ctx->PSSetShader(nullptr,nullptr,0);
            auto b=rotation(f.yaw,.018f*sinf(t*.82f)+f.vy*.015f,f.bank+.024f*sinf(t*1.23f));
            model(f.p+Y*.17f*sinf(t*1.46f),b);draw(w.ship);
        }
        view(cam,f,t,true,hideShip);
        view(cam,f,t,false,hideShip);
        target(&bloom,nullptr,rw/4,rh/4);
        ctx->PSSetShaderResources(4,1,hdr.srv.GetAddressOf());quad(bloomPS.Get());
        target(&back,nullptr,W,H);
        ctx->GenerateMips(bloom.srv.Get());
        ID3D11ShaderResourceView* post[]={depth.srv.Get(),bloom.srv.Get(),hud.srv.Get()};
        ctx->PSSetShaderResources(5,3,post);quad(postPS.Get());
        clearInputs();
    }
    std::vector<unsigned char> readback(){
        D3D11_TEXTURE2D_DESC d{};back.tex->GetDesc(&d);
        d.BindFlags=0;d.MiscFlags=0;d.Usage=D3D11_USAGE_STAGING;d.CPUAccessFlags=D3D11_CPU_ACCESS_READ;
        ComPtr<ID3D11Texture2D> cpu;
        DX(gpu->CreateTexture2D(&d,nullptr,&cpu));
        ctx->CopyResource(cpu.Get(),back.tex.Get());
        D3D11_MAPPED_SUBRESOURCE map{};
        DX(ctx->Map(cpu.Get(),0,D3D11_MAP_READ,0,&map));
        std::vector<unsigned char> pixels(W*H*4);
        for(int j=0;j<H;j++)memcpy(pixels.data()+W*4*j,(char*)map.pData+j*map.RowPitch,W*4);
        ctx->Unmap(cpu.Get(),0);
        return pixels;
    }
};
