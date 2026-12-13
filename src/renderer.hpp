#pragma once
#include <windows.h>
#include <objidl.h>
#include <gdiplus.h>
#include <shlwapi.h>
#include <d3d11.h>
#include <d3dcompiler.h>
#include <wrl/client.h>
#include <cstdio>
#include <string>
#include <stdexcept>
#include "city.hpp"
#include "actors.hpp"

using Microsoft::WRL::ComPtr;
using std::string;
void check(HRESULT hr,const char* what){
    if(FAILED(hr)){char str[260];snprintf(str,sizeof str,"%s (0x%08lx)",what,(unsigned long)hr);throw std::runtime_error(str);}
}
struct Bytes {
    void* p;DWORD count;
    Bytes(int id){
        auto r=FindResourceW(nullptr,MAKEINTRESOURCEW(id),RT_RCDATA);
        if(!r)throw std::runtime_error("Missing resource");
        p=LockResource(LoadResource(nullptr,r));count=SizeofResource(nullptr,r);
    }
};
using Buffer=ComPtr<ID3D11Buffer>;
using SRV=ComPtr<ID3D11ShaderResourceView>;
struct Target {
    UINT w,h;ComPtr<ID3D11Texture2D> tex;SRV srv;
    ComPtr<ID3D11RenderTargetView> rtv;
    ComPtr<ID3D11DepthStencilView> dsv;
};
struct Batch {
    Buffer mesh,lights;UINT count=0,bulbs=0;
};
struct Frame {
    V eye;float time; V f;float scale;V r;float aspect;V up;float mirror;
    float w,h,title,blur;V hero;float pad;
    V modelX;float glance;V modelY;float lean;V modelZ;float phase;
};
struct Renderer {
    ComPtr<ID3D11Device> dev;
    ComPtr<ID3D11DeviceContext> ctx;
    ComPtr<IDXGISwapChain> swap;
    using VS=ComPtr<ID3D11VertexShader>;
    using PS=ComPtr<ID3D11PixelShader>;
    VS vsSolid,vsFull,vsGlow,vsShadow;
    PS psSolid,psSky,psGlow,psBright,psBlur,psFinish;
    ComPtr<ID3D11InputLayout> surfaceLayout,glowLayout;
    ComPtr<ID3D11RasterizerState> raster;
    ComPtr<ID3D11DepthStencilState> opaque,transparent,off;
    ComPtr<ID3D11BlendState> alpha;
    ComPtr<ID3D11SamplerState> linear,point;
    Target hdr,zbuf,refl,rz,bloom[2],screen,ui,sun;
    SRV photos[8];
    unsigned streetSeed=714311; // Stable captures, fresh layout per game launch.
    Buffer uniform;
    Batch blocks[28],live,flakes;
    Batch towers[65],avenue[95];
    Batch carriage;
    vector<Sprite> lanterns;
    bool visible=false;
    Mesh actors;
    vector<Sprite> particles;
    int width=0,height=0;
    bool warp=false;
    Frame frame;
    void device(HWND win,int w,int h,bool cpu=false){
        DXGI_SWAP_CHAIN_DESC sc{};
        sc.BufferDesc.Width=w;sc.BufferDesc.Height=h;sc.BufferDesc.Format=DXGI_FORMAT_B8G8R8A8_UNORM;
        sc.SampleDesc.Count=1;sc.BufferUsage=DXGI_USAGE_RENDER_TARGET_OUTPUT;
        sc.BufferCount=2;sc.OutputWindow=win;sc.Windowed=TRUE;sc.SwapEffect=DXGI_SWAP_EFFECT_DISCARD;
        auto create=[&](D3D_DRIVER_TYPE t){
            D3D_FEATURE_LEVEL level=D3D_FEATURE_LEVEL_11_0;
            return D3D11CreateDeviceAndSwapChain(nullptr,t,nullptr,0,&level,1,D3D11_SDK_VERSION,
                  win?&sc:nullptr,win?swap.ReleaseAndGetAddressOf():nullptr,dev.ReleaseAndGetAddressOf(),nullptr,ctx.ReleaseAndGetAddressOf());
        };
        if(cpu || FAILED(create(D3D_DRIVER_TYPE_HARDWARE))){
            warp=true;check(create(D3D_DRIVER_TYPE_WARP),"Direct3D 11 device");
        }
        if(swap){
            ComPtr<IDXGIFactory> factory;
            if(SUCCEEDED(swap->GetParent(IID_PPV_ARGS(&factory))))factory->MakeWindowAssociation(win,DXGI_MWA_NO_ALT_ENTER);
        }
        width=w;height=h;
    }
    ComPtr<ID3DBlob> shader(const char* name,const char* type){
        Bytes file(110);ComPtr<ID3DBlob> blob,err;
        if(FAILED(D3DCompile(file.p,file.count,"night.hlsl",nullptr,nullptr,name,type,
                D3DCOMPILE_OPTIMIZATION_LEVEL3|D3DCOMPILE_ENABLE_STRICTNESS,0,&blob,&err)))
            throw std::runtime_error(string(name)+" "+(err?(char*)err->GetBufferPointer():"shader error"));
        return blob;
    }
    void shaders(){
        D3D11_INPUT_ELEMENT_DESC vert[]={
            {"POSITION",0,DXGI_FORMAT_R32G32B32_FLOAT,0,0,D3D11_INPUT_PER_VERTEX_DATA,0},
            {"NORMAL",0,DXGI_FORMAT_R32G32B32_FLOAT,0,12,D3D11_INPUT_PER_VERTEX_DATA,0},
            {"COLOR",0,DXGI_FORMAT_R32G32B32_FLOAT,0,24,D3D11_INPUT_PER_VERTEX_DATA,0},
            {"TEXCOORD",0,DXGI_FORMAT_R32G32B32_FLOAT,0,36,D3D11_INPUT_PER_VERTEX_DATA,0}};
        D3D11_INPUT_ELEMENT_DESC glow[]={
            {"POSITION",0,DXGI_FORMAT_R32G32B32_FLOAT,0,0,D3D11_INPUT_PER_INSTANCE_DATA,1},
            {"RADIUS",0,DXGI_FORMAT_R32_FLOAT,0,12,D3D11_INPUT_PER_INSTANCE_DATA,1},
            {"COLOR",0,DXGI_FORMAT_R32G32B32_FLOAT,0,16,D3D11_INPUT_PER_INSTANCE_DATA,1},
            {"KIND",0,DXGI_FORMAT_R32_FLOAT,0,28,D3D11_INPUT_PER_INSTANCE_DATA,1}};
        auto vs=[&](const char* name,VS& v,ID3D11InputLayout** layout,D3D11_INPUT_ELEMENT_DESC* desc){
            auto b=shader(name,"vs_5_0");
            check(dev->CreateVertexShader(b->GetBufferPointer(),b->GetBufferSize(),nullptr,&v),name);
            if(layout)check(dev->CreateInputLayout(desc,4,b->GetBufferPointer(),b->GetBufferSize(),layout),name);
        };
        vs("vsFull",vsFull,nullptr,nullptr);vs("vsSolid",vsSolid,&surfaceLayout,vert);vs("vsGlow",vsGlow,&glowLayout,glow);
        vs("vsShadow",vsShadow,nullptr,nullptr);
        auto ps=[&](const char* name,PS& v){
            auto b=shader(name,"ps_5_0");
            check(dev->CreatePixelShader(b->GetBufferPointer(),b->GetBufferSize(),nullptr,&v),name);
        };
        ps("psSky",psSky);ps("psSolid",psSolid);ps("psGlow",psGlow);ps("psBright",psBright);ps("psBlur",psBlur);ps("psFinish",psFinish);
    }
    Target target(int w,int h,int type=0){
        Target t{};t.w=w;t.h=h;
        D3D11_TEXTURE2D_DESC d{};d.Width=w;d.Height=h;d.MipLevels=d.ArraySize=d.SampleDesc.Count=1;
        d.Format=type==1?DXGI_FORMAT_R32_TYPELESS:(type>=2?DXGI_FORMAT_B8G8R8A8_UNORM:DXGI_FORMAT_R16G16B16A16_FLOAT);
        d.BindFlags=D3D11_BIND_SHADER_RESOURCE|(type==1?D3D11_BIND_DEPTH_STENCIL:D3D11_BIND_RENDER_TARGET);
        if(type==2 && swap)check(swap->GetBuffer(0,IID_PPV_ARGS(&t.tex)),"swap surface");
        else check(dev->CreateTexture2D(&d,nullptr,&t.tex),"create target");
        if(type==1){
            D3D11_DEPTH_STENCIL_VIEW_DESC z{};z.Format=DXGI_FORMAT_D32_FLOAT;z.ViewDimension=D3D11_DSV_DIMENSION_TEXTURE2D;
            check(dev->CreateDepthStencilView(t.tex.Get(),&z,&t.dsv),"depth view");
        }else check(dev->CreateRenderTargetView(t.tex.Get(),nullptr,&t.rtv),"target view");
        if(type!=2){
            D3D11_SHADER_RESOURCE_VIEW_DESC s{};s.Format=type==1?DXGI_FORMAT_R32_FLOAT:d.Format;
            s.ViewDimension=D3D11_SRV_DIMENSION_TEXTURE2D;s.Texture2D.MipLevels=1;
            check(dev->CreateShaderResourceView(t.tex.Get(),&s,&t.srv),"target srv");
        }
        return t;
    }
    SRV photo(int id){
        Bytes jpg(id);ComPtr<IStream> stream;stream.Attach(SHCreateMemStream((BYTE*)jpg.p,jpg.count));
        Gdiplus::Bitmap b(stream.Get());UINT w=b.GetWidth(),h=b.GetHeight();
        Gdiplus::Rect rect(0,0,w,h);Gdiplus::BitmapData data;
        if(b.LockBits(&rect,Gdiplus::ImageLockModeRead,PixelFormat32bppARGB,&data)!=Gdiplus::Ok)throw std::runtime_error("JPEG decode failed");
        D3D11_TEXTURE2D_DESC d{};d.Width=w;d.Height=h;d.ArraySize=d.SampleDesc.Count=1;d.Format=DXGI_FORMAT_B8G8R8A8_UNORM;
        d.BindFlags=D3D11_BIND_SHADER_RESOURCE|D3D11_BIND_RENDER_TARGET;d.MiscFlags=D3D11_RESOURCE_MISC_GENERATE_MIPS;
        ComPtr<ID3D11Texture2D> tex;check(dev->CreateTexture2D(&d,nullptr,&tex),"photo texture");
        ctx->UpdateSubresource(tex.Get(),0,nullptr,data.Scan0,data.Stride,0);b.UnlockBits(&data);
        SRV s;check(dev->CreateShaderResourceView(tex.Get(),nullptr,&s),"photo view");ctx->GenerateMips(s.Get());return s;
    }
    void upload(Buffer& b,UINT bytes,const void* ptr,bool dynamic=false,bool constant=false){
        if(bytes==0)return;
        D3D11_BUFFER_DESC d{};if(b)b->GetDesc(&d);
        if(d.ByteWidth<bytes){
            d.ByteWidth=dynamic?bytes*2:bytes;
            d.Usage=dynamic?D3D11_USAGE_DYNAMIC:(constant?D3D11_USAGE_DEFAULT:D3D11_USAGE_IMMUTABLE);
            d.BindFlags=constant?D3D11_BIND_CONSTANT_BUFFER:D3D11_BIND_VERTEX_BUFFER;
            d.CPUAccessFlags=dynamic?D3D11_CPU_ACCESS_WRITE:0;
            D3D11_SUBRESOURCE_DATA sd{ptr};
            check(dev->CreateBuffer(&d,dynamic?nullptr:&sd,b.ReleaseAndGetAddressOf()),"vertex data");
        }
        if(dynamic){
            D3D11_MAPPED_SUBRESOURCE map{};
            check(ctx->Map(b.Get(),0,D3D11_MAP_WRITE_DISCARD,0,&map),"stream geometry");
            memcpy(map.pData,ptr,bytes);ctx->Unmap(b.Get(),0);
        }
    }
    void batch(Batch& b,Mesh& m,bool dynamic=false){
        b.count=UINT(m.vertices.size());b.bulbs=UINT(m.sprites.size());
        upload(b.mesh,b.count*sizeof(Vertex),m.vertices.data(),dynamic);
        upload(b.lights,b.bulbs*sizeof(Sprite),m.sprites.data(),dynamic);
    }
    void setup(){
        int w=width,h=height;
        shaders();
        hdr=target(w,h);zbuf=target(w,h,1);screen=target(w,h,2);ui=target(w,h,3);
        refl=target(w/2,h/2);rz=target(w/2,h/2,1);sun=target(2048,2048,1);
        for(auto& b:bloom)b=target(w/4,h/4);
        if(swap){LARGE_INTEGER stamp;QueryPerformanceCounter(&stamp);streetSeed=stamp.LowPart;}
        for(int i=0;i<8;i++)photos[i]=photo(101+i);
        D3D11_RASTERIZER_DESC r{};r.CullMode=D3D11_CULL_NONE;r.FillMode=D3D11_FILL_SOLID;r.DepthClipEnable=true;
        check(dev->CreateRasterizerState(&r,&raster),"raster");ctx->RSSetState(raster.Get());
        D3D11_DEPTH_STENCIL_DESC z{};z.DepthEnable=true;z.DepthFunc=D3D11_COMPARISON_LESS_EQUAL;
        z.DepthWriteMask=D3D11_DEPTH_WRITE_MASK_ALL;check(dev->CreateDepthStencilState(&z,&opaque),"depth");
        z.DepthWriteMask=D3D11_DEPTH_WRITE_MASK_ZERO;check(dev->CreateDepthStencilState(&z,&transparent),"read depth");
        z.DepthEnable=false;check(dev->CreateDepthStencilState(&z,&off),"no depth");
        D3D11_BLEND_DESC a{};auto& b=a.RenderTarget[0];b.BlendEnable=true;b.RenderTargetWriteMask=15;
        b.SrcBlend=b.SrcBlendAlpha=D3D11_BLEND_ONE;b.DestBlend=b.DestBlendAlpha=D3D11_BLEND_INV_SRC_ALPHA;
        b.BlendOp=b.BlendOpAlpha=D3D11_BLEND_OP_ADD;
        check(dev->CreateBlendState(&a,&alpha),"blend");
        D3D11_SAMPLER_DESC s{};s.AddressU=s.AddressV=s.AddressW=D3D11_TEXTURE_ADDRESS_CLAMP;
        s.Filter=D3D11_FILTER_MIN_MAG_MIP_LINEAR;s.MaxLOD=12;s.ComparisonFunc=D3D11_COMPARISON_NEVER;s.MaxAnisotropy=1;
        check(dev->CreateSamplerState(&s,&linear),"linear");s.Filter=D3D11_FILTER_MIN_MAG_MIP_POINT;
        check(dev->CreateSamplerState(&s,&point),"point");
        ctx->PSSetSamplers(0,1,linear.GetAddressOf());ctx->PSSetSamplers(1,1,point.GetAddressOf());
        upload(uniform,sizeof(Frame),&frame,false,true);
        ctx->VSSetConstantBuffers(0,1,uniform.GetAddressOf());ctx->PSSetConstantBuffers(0,1,uniform.GetAddressOf());
        for(int i=0;i<8;i++)ctx->PSSetShaderResources(i<6?i:i+6,1,photos[i].GetAddressOf());
        auto model=Actors::sleigh();
        batch(carriage,model);
        lanterns=std::move(model.sprites);
    }
    void bind(int slot,Target* t=nullptr){
        ID3D11ShaderResourceView* v=t?t->srv.Get():nullptr;ctx->PSSetShaderResources(slot,1,&v);
    }
    void begin(Target& t,Target* z=nullptr){
        D3D11_VIEWPORT vp{0,0,float(t.w),float(t.h),0,1};ctx->RSSetViewports(1,&vp);
        ctx->OMSetRenderTargets(1,t.rtv.GetAddressOf(),z?z->dsv.Get():nullptr);
        if(z)ctx->ClearDepthStencilView(z->dsv.Get(),D3D11_CLEAR_DEPTH,1,0);
        ctx->UpdateSubresource(uniform.Get(),0,nullptr,&frame,0,0);
    }
    void full(PS& ps){
        ctx->IASetInputLayout(nullptr);ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
        ctx->VSSetShader(vsFull.Get(),nullptr,0);ctx->PSSetShader(ps.Get(),nullptr,0);
        ctx->OMSetDepthStencilState(off.Get(),0);ctx->OMSetBlendState(nullptr,nullptr,~0u);ctx->Draw(3,0);
    }
    void draw(Batch& b,bool light){
        UINT count=light?b.bulbs:b.count;if(!count)return;
        UINT stride=light?sizeof(Sprite):sizeof(Vertex),offset=0;
        ctx->IASetVertexBuffers(0,1,(light?b.lights:b.mesh).GetAddressOf(),&stride,&offset);
        if(light)ctx->DrawInstanced(4,count,0,0);else ctx->Draw(count,0);
    }
    struct Wake { V p; float t,bank; bool enabled; };
    vector<Wake> wake;
    void rainbow(const Flight& s,Mesh& m,bool hidden){
        constexpr float life=.48f;
        const V colors[]={{1.8,.018,.041},{1.7,.35,.01},{1.4,1.1,.005},
            {.018,1.24,.123},{.007,.69,1.6},{.064,.04,1.78},{.89,.019,1.58}};
        V p=s.p+V{-.036f*s.v.x,.14f,-1.34f};
        if(!wake.empty() && (s.time<wake.back().t || length(p-wake.back().p)>9))wake.clear();
        while(wake.size()>1 && s.time-wake[1].t>life)wake.erase(wake.begin());
        if(wake.empty() || wake.back().t<s.time)
            wake.push_back({p,s.time,-s.v.x*.026f,s.boost!=0 && s.v.z>1});
        if(hidden)return;
        for(size_t i=1;i<wake.size();++i){
            auto a=wake[i-1],b=wake[i];
            if(!b.enabled)continue;
            int steps=clamp(int(ceilf(length(b.p-a.p)/.072f)),1,100);
            for(int j=0;j<steps;j++){
                float t=(j+.5f)/steps,age=(s.time-a.t-(b.t-a.t)*t)/life;
                float fade=max(0.f,1-age);
                float angle=a.bank+(b.bank-a.bank)*t;
                V side={cosf(angle),sinf(angle),0};
                for(int k=0;k<7;k++){
                    V q=lerp(a.p,b.p,t)+side*((k-3)*(.193f+.068f*age));
                    m.glow(q,.235f,colors[k]*(fade*fade*.79f),8);
                }
            }
        }
    }
    void stage(const Flight& s,const Camera& cam,bool title,bool first,float time){
        frame={cam.eye,time,cam.forward,cam.scale,cam.right,cam.aspect,cam.up,0,float(width),float(height),float(title),0,s.p,0};
        particles.resize(title?1680:10400);
        night_snow(particles.data(),particles.size(),cam.eye,time);
        flakes.bulbs=(UINT)particles.size();upload(flakes.lights,flakes.bulbs*sizeof(Sprite),particles.data(),true);
        if(title)return;
        auto& m=actors;m.vertices.clear();m.sprites.clear();
        visible=!first;
        if(visible){
            float yaw=s.v.x*.026f,roll=-s.v.x*.026f,lean=-s.v.y*.019f;
            auto rotate=[&](V p){
                V v={p.x,p.y*cosf(lean)-p.z*sinf(lean),p.z*cosf(lean)+p.y*sinf(lean)};
                V q={v.x*cosf(roll)-v.y*sinf(roll),v.y*cosf(roll)+v.x*sinf(roll),v.z};
                return V{q.x*cosf(yaw)+q.z*sinf(yaw),q.y,q.z*cosf(yaw)-q.x*sinf(yaw)};
            };
            frame.modelX=rotate(X);frame.modelY=rotate(Y);frame.modelZ=rotate(Z);
            frame.glance=.148f*sinf(time*.91f)+s.v.x*.029f;
            frame.lean=.036f*sinf(time*1.36f)-s.v.y*.012f;
            V offset=s.p+Y*(.054f*sinf(time*2.11f));
            frame.hero=offset;
            for(auto a:lanterns){a.p=offset+Y+rotate(a.p-Y);m.sprites.push_back(a);}
            m.shadow({s.p.x,.021f,s.p.z},2.12f,2.76f,.75f*max(0.f,1-s.p.y*.14f));
            Random r{742};
            for(int j=0;j<132 && !s.boost;j++){
                float t=fmodf(time*.91f+r.f(),1.f);
                V v={float(j%2?1:-1)*(.58f+r.f()*t*.54f)-s.v.x*.23f*t,
                    .13f+r.between(-.4f,.47f)*t-s.v.y*.23f*t,-.94f-t*max(2.f,s.v.z*.48f)};
                m.glow(offset+v,r.between(.03f,.117f),bulb*(1-t)*.71f);
            }
        }
        rainbow(s,m,first);
        Actors::people(m,cam.eye,time);
        // Continue the avenue lights beyond the high-detail blocks.
        int start=int(floorf(cam.eye.z/14));
        for(int j=start-23;j<=start+23;j++){
            if(abs(start-j)<7)continue;
            float z=j*14.f+2;
            for(int d:{-1,1}){
                m.glow({d*7.f,4.2f,z},1.92f,{2.4f,.95f,.285f},7);
                m.glow({d*9.f,2.2f,z+5},4.21f,{1.16f,.46f,.103f},7);
                m.glow({d*12.f,13.f+3.5f*(j%3),z},1.08f,{1.16f,.46f,.103f},7);
                for(int level=0;level<4;level++){
                    float light=.58f+.47f*sinf(level*10.f+j*13.f+d);
                    m.glow({d*11.23f,6.f+level*3.3f,z-4.24f},.95f,{light,.48f*light,.14f*light},7);
                }
            }
            for(int k=0;k<=24;k++){
                float u=k/24.f;
                m.glow({u*22-11,9-2*sinf(u*pi),z},.634f,{1.04f,.42f,.12f},7);
            }
        }
        if(!s.free){
            if(s.gift>0){
                auto arc=[&](float u){return lerp(s.launch,s.target,u)+Y*(3.2f*sinf(pi*u));};
                Actors::present(m,arc(1-s.gift),{.57,.53,.55},s.delivered,time*4.2f);
                for(int j=0;j<38;j++)m.glow(arc(max(0.f,1-s.gift-.008f*j)),.17f,bulb*.48f);
            }
            V dest=s.target+X*(s.target.x>0?-.45f:.45f);
            for(int j=0;j<38;j++){
                float a=j*tau/38+time*.75f;
                m.glow(dest+V{.28f*cosf(a),.85f*sinf(a),.86f*cosf(a)},.136f,s.inRange?V{1,4,2}:bulb);
            }
        }
        batch(live,m,true);
    }
    void pass(const Camera& cam,bool reflected,bool title){
        float f=reflected?-1.f:1.f;
        frame.eye.y=cam.eye.y*f;frame.f.y=cam.forward.y*f;frame.up.y=cam.up.y*f;frame.r.y=cam.right.y*f;
        frame.mirror=float(reflected);
        begin(reflected?refl:hdr,reflected?&rz:&zbuf);
        if(!reflected)bind(6,&refl);
        full(psSky);
        int i0=(int)floorf(cam.eye.z/28);
        for(bool light:{false,true}){
            ctx->IASetInputLayout(light?glowLayout.Get():surfaceLayout.Get());
            ctx->IASetPrimitiveTopology(light?D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP:D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
            ctx->VSSetShader(light?vsGlow.Get():vsSolid.Get(),nullptr,0);
            ctx->PSSetShader(light?psGlow.Get():psSolid.Get(),nullptr,0);
            ctx->OMSetDepthStencilState(light?transparent.Get():opaque.Get(),0);
            ctx->OMSetBlendState(light?alpha.Get():nullptr,nullptr,~0u);
            if(!title){
                int radius=reflected?3:6;
                for(int j=max(-2,i0-radius);j<=min(25,i0+radius);++j){
                    if((cam.forward.z>.71f && j<i0-1)||(cam.forward.z<-.71f && j>i0+1)) continue;
                    auto& b=blocks[j+2];
                    if(!b.mesh){Mesh m;City::block(m,j,streetSeed);batch(b,m);}
                    draw(b,light);
                }
                if(visible&&!light)draw(carriage,false);
                draw(live,light);
                if(!reflected){
                    // Submit the near blocks first so their depth rejects distant surfaces.
                    for(int d=0;d<=34;d++)for(int sign:{1,-1}){
                        if(!d && sign<0)continue;
                        int j=i0+sign*d;
                        if(j< -36||j>58)continue;
                        if(d<=radius && j>=-2 && j<=25)continue;
                        if(!light && (d<3 || cam.forward.z*sign>-.81f)){
                            auto& b=avenue[j+36];
                            if(!b.mesh){Mesh m;City::avenueLOD(m,j);batch(b,m);}
                            draw(b,false);
                        }
                    }
                    int row=int(roundf(cam.eye.z/42));
                    for(int d=0;d<=23;d++)for(int sign:{1,-1}){
                        int j=row+sign*d;
                        if((!d && sign<0)||j< -24||j>40)continue;
                        if(d>2 && cam.forward.z*sign<-.85f)continue;
                        auto& b=towers[j+24];
                        if(!b.mesh){Mesh m;City::skyline(m,j);batch(b,m);}
                        draw(b,light);
                    }
                }
            }
            if(light&&!reflected)draw(flakes,true);
        }
    }
    void render(const Flight& s,const Camera& cam,bool title,bool first,float t){
        stage(s,cam,title,first,t);
        for(int i=6;i<=11;i++)bind(i);
        if(!title){
            D3D11_VIEWPORT vp{0,0,2048,2048,0,1};ctx->RSSetViewports(1,&vp);
            ctx->OMSetRenderTargets(0,nullptr,sun.dsv.Get());ctx->ClearDepthStencilView(sun.dsv.Get(),D3D11_CLEAR_DEPTH,1,0);
            ctx->OMSetDepthStencilState(opaque.Get(),0);ctx->OMSetBlendState(nullptr,nullptr,~0u);
            ctx->IASetInputLayout(surfaceLayout.Get());ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
            ctx->VSSetShader(vsShadow.Get(),nullptr,0);ctx->PSSetShader(nullptr,nullptr,0);
            ctx->UpdateSubresource(uniform.Get(),0,nullptr,&frame,0,0);
            int start=int(floorf(s.p.z/28));
            for(int j=start-1;j<=start+1;j++){
                auto& b=blocks[j+2];if(!b.mesh){Mesh m;City::block(m,j,streetSeed);batch(b,m);}
                draw(b,false);
            }
            if(visible)draw(carriage,false);
            draw(live,false);
            ctx->OMSetRenderTargets(0,nullptr,nullptr);bind(11,&sun);
        }
        if(!title && cam.eye.y<26)pass(cam,true,false);
        else {const float clear[]={.15f,.135f,.118f,1};ctx->ClearRenderTargetView(refl.rtv.Get(),clear);}
        pass(cam,false,title);
        begin(bloom[0]);bind(7,&hdr);bind(8,&zbuf);full(psBright);
        for(int k=0;k<4;k++){
            frame.blur=(k%2?-1.f:1.f)*(k<2?4.f:9.f);
            bind(9);begin(bloom[1-k%2]);bind(9,&bloom[k%2]);full(psBlur);
        }
        begin(screen);bind(9,&bloom[0]);bind(10,&ui);full(psFinish);
        ctx->OMSetRenderTargets(0,nullptr,nullptr);
    }
    ComPtr<ID3D11Texture2D> readback;
    void capture(const wchar_t* name){
        D3D11_TEXTURE2D_DESC d{};screen.tex->GetDesc(&d);d.Usage=D3D11_USAGE_STAGING;
        d.BindFlags=0;d.MiscFlags=0;d.CPUAccessFlags=D3D11_CPU_ACCESS_READ;
        auto& t=readback;if(!t)check(dev->CreateTexture2D(&d,nullptr,&t),"capture");
        ctx->CopyResource(t.Get(),screen.tex.Get());D3D11_MAPPED_SUBRESOURCE map{};
        check(ctx->Map(t.Get(),0,D3D11_MAP_READ,0,&map),"readback");
        if(!name){
            for(int row=0;row<height;row++){
                if(fwrite((BYTE*)map.pData+row*map.RowPitch,4,width,stdout)!=(size_t)width)
                    throw std::runtime_error("Preview stream closed");
            }
            ctx->Unmap(t.Get(),0);return;
        }
        CLSID png={0x557cf406,0x1a04,0x11d3,{0x9a,0x73,0,0,0xf8,0x1e,0xf3,0x2e}};
        Gdiplus::Bitmap pic(width,height,map.RowPitch,PixelFormat32bppARGB,(BYTE*)map.pData);
        auto result=pic.Save(name,&png,nullptr);ctx->Unmap(t.Get(),0);
        if(result!=Gdiplus::Ok)throw std::runtime_error("PNG write failed");
    }
};
