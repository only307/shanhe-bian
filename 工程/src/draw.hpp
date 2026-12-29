#pragma once
#include <windows.h>
#include <wrl/client.h>
#include <d3d11.h>
#include <dxgi1_4.h>
#include <wincodec.h>
#include <filesystem>
#include <fstream>
#include <sstream>
#include "core.hpp"
#include "visibility.hpp"
#include "detail_range.hpp"

namespace valley {
namespace fs=std::filesystem;
using Microsoft::WRL::ComPtr;
using Tex=ComPtr<ID3D11Texture2D>;
using View=ComPtr<ID3D11ShaderResourceView>;
using PixelShader=ComPtr<ID3D11PixelShader>;
inline void check(HRESULT hr,const char* fn){
    if(FAILED(hr)){char msg[320];sprintf_s(msg,"%s [0x%08X]",fn,(unsigned)hr);throw std::runtime_error(msg);}
}
#define DX(what) check((what),#what)
inline std::string utf8(const std::wstring& s){
    int n=WideCharToMultiByte(CP_UTF8,0,s.c_str(),-1,nullptr,0,nullptr,nullptr);
    std::string a(n,'\0');WideCharToMultiByte(CP_UTF8,0,s.c_str(),-1,a.data(),n,nullptr,nullptr);
    a.resize(n-1);return a;
}
inline fs::path exeDir(){
    wchar_t name[4096]={};
    if(!GetModuleFileNameW(nullptr,name,4095))throw std::runtime_error("Cannot determine game folder");
    return fs::path(name).parent_path();
}
struct Asset {
    std::ifstream stream;
    std::string name;
    explicit Asset(std::string n):stream(exeDir()/L"data"/n,std::ios::binary),name(n){
        if(!stream)throw std::runtime_error("Missing data/"+n);
    }
    vector<uint8_t> all(size_t size=0){
        stream.seekg(0,std::ios::end);
        size_t n=size_t(stream.tellg());
        if(n>750000000||(!n)||(size&&n!=size))throw std::runtime_error("Unexpected size: data/"+name);
        stream.seekg(0);
        vector<uint8_t> a(n);read(a.data(),n);return a;
    }
    void read(void* p,size_t n){
        if(n&&!stream.read(reinterpret_cast<char*>(p),n))throw std::runtime_error("Cannot read data/"+name);
    }
};
inline double now(){
    LARGE_INTEGER c;QueryPerformanceCounter(&c);
    static const double s=[](){LARGE_INTEGER f;QueryPerformanceFrequency(&f);return 1./(double)f.QuadPart;}();
    return (double)c.QuadPart*s;
}
inline V4 row(V v,float w=0){return {v.x,v.y,v.z,w};}
struct Params {
    V4 eye,right,up,fwd;
    V4 lastEye,lastR,lastU,lastF;
    V4 pixel,jitter,sun,mode;
    V4 areas[3],su,sv,region;
    V4 projected[3],roadWarp[3],eastWarp[3];
};
struct Buffer {
    Tex tex;
    View srv;
    ComPtr<ID3D11RenderTargetView> rtv;
    ComPtr<ID3D11DepthStencilView> dsv;
    int w=0,h=0;
};
#include "timing.hpp"
#include "reflection.hpp"
struct Renderer {
    sight::ViewRange viewRange;
    std::ofstream batchLog;
    std::string reportView;
    Timing* timing=nullptr;
    void markTime(Timing::Tick tag){if(timing)timing->mark(tag,drawcalls,triangles);}
    ComPtr<ID3D11Device> dev;
    ComPtr<ID3D11DeviceContext> ctx;
    ComPtr<IDXGISwapChain1> swap;
    ComPtr<ID3D11Buffer> vb,ib,cb,bridgeFixtures;
    ComPtr<ID3D11InputLayout> layout;
    ComPtr<ID3D11VertexShader> vs,vsFull,vsShadow,vsFixed,vsMoving,vsActor,vsWater,vsRail;
    PixelShader canopy,canopyMirror,leafCoverage,leafColor,earth,earthMirror;
    bool useMask=true;
    PixelShader railPS,movingPS,glassInner,glassOuter,contour,opaque,mirror,sky,wet,mask,bloom,blur,finalPass,taa,ao,fog,glow,detail;
    ComPtr<ID3D11RasterizerState> raster,scissored;
    ComPtr<ID3D11DepthStencilState> reversed,forward,off,readOnly,matching;
    ComPtr<ID3D11BlendState> additive,transmission;
    ComPtr<ID3D11SamplerState> repeat,clamp,linear,comp;
    View spoor,snowline,aisle,stock,foothill,slip,gilding,stubble,sward,cityDepth,office,streetDepth,underwood,deposits,bedding,rooms,districtParts,cityLight,sandfield,ergLight,cascades,forage,moorings,lamps,woodland,fieldwork,models,vapor,ripples,shallows,leaves,forest,coach,outcrop,relief,tony,skytex,surface,plant,print,lighting,water,probes,contact,footprint;
    Buffer shopRT,eastRT,eastDepth,glossyRT,glossyDepth,guardedRT,guardedDepth,deckRT,roadRT,world,motion,depth,mirrorRT,mirrorZ,bloomA,bloomB,nearAO,air,veil,post,output,history[2],shadows[3];
    vector<Batch> batches;
    vector<detail::Choices> levels;
    vector<detail::Peak> lookout,submerged;
    bool lakeCull=true;
    bool detailEnabled=true,peakEnabled=true;
    bool coalesce=true;
    Collider collider;
    Params f{};
    V light= sunDir(),su=light.right().unit(),sv=light.cross(su).unit();
    DXGI_ADAPTER_DESC desc{};
    u32 width=0,height=0,frame=0,age=0;
    bool panorama=false;
    u32 paddedW=0,paddedH=0;
    // The actual 3D viewport always stays at the selected resolution. Only the
    // swapchain changes to preserve the aspect ratio on other monitor shapes.
    void fit(int w,int h){
        if(!swap||w<1||h<1)return;
        u32 x=max(width,u32((double(height)*w/h)+.5));
        u32 y=max(height,u32((double(width)*h/w)+.5));
        if(x==paddedW&&y==paddedH)return;
        if(x>16384||y>16384)throw std::runtime_error("Unsupported display aspect ratio");
        DX(swap->ResizeBuffers(2,x,y,DXGI_FORMAT_UNKNOWN,0));
        paddedW=x;paddedH=y;
    }
    size_t drawcalls=0,triangles=0;
    bool reset=true;
    static constexpr DXGI_FORMAT rgba=DXGI_FORMAT_R8G8B8A8_UNORM,hdr=DXGI_FORMAT_R11G11B10_FLOAT;
    void device(HWND hwnd,int w,int h){
        width=w;height=h;
        D3D_FEATURE_LEVEL supported;
        const D3D_FEATURE_LEVEL levels[]={D3D_FEATURE_LEVEL_11_1,D3D_FEATURE_LEVEL_11_0};
        DX(D3D11CreateDevice(nullptr,D3D_DRIVER_TYPE_HARDWARE,nullptr,0,levels,2,D3D11_SDK_VERSION,&dev,&supported,&ctx));
        ComPtr<IDXGIDevice1> dx;DX(dev.As(&dx));
        ComPtr<IDXGIAdapter> adapter;DX(dx->GetAdapter(&adapter));DX(adapter->GetDesc(&desc));
        DX(dx->SetMaximumFrameLatency(2));
        if(hwnd){
            ComPtr<IDXGIFactory2> factory;DX(adapter->GetParent(IID_PPV_ARGS(&factory)));
            DXGI_SWAP_CHAIN_DESC1 sc={};
            sc.Width=w;sc.Height=h;sc.Format=rgba;sc.SampleDesc.Count=1;
            sc.BufferUsage=DXGI_USAGE_RENDER_TARGET_OUTPUT;sc.BufferCount=2;
            sc.Scaling=DXGI_SCALING_STRETCH;sc.SwapEffect=DXGI_SWAP_EFFECT_FLIP_DISCARD;
            sc.AlphaMode=DXGI_ALPHA_MODE_IGNORE;
            DX(factory->CreateSwapChainForHwnd(dev.Get(),hwnd,&sc,nullptr,nullptr,&swap));
            paddedW=width;paddedH=height;
            DX(factory->MakeWindowAssociation(hwnd,DXGI_MWA_NO_ALT_ENTER));
        }
    }
    void target(Buffer& b,int w,int h,DXGI_FORMAT format,bool isDepth=false,bool mipmaps=false){
        b={};b.w=w;b.h=h;
        D3D11_TEXTURE2D_DESC desc0={};
        desc0.Width=w;desc0.Height=h;desc0.ArraySize=1;desc0.MipLevels=1;desc0.SampleDesc.Count=1;
        if(mipmaps){desc0.MiscFlags=D3D11_RESOURCE_MISC_GENERATE_MIPS;desc0.MipLevels=5;}
        desc0.Format=isDepth?DXGI_FORMAT_R32_TYPELESS:format;
        desc0.BindFlags=D3D11_BIND_SHADER_RESOURCE|(isDepth?D3D11_BIND_DEPTH_STENCIL:D3D11_BIND_RENDER_TARGET);
        DX(dev->CreateTexture2D(&desc0,nullptr,&b.tex));
        if(isDepth){
            D3D11_DEPTH_STENCIL_VIEW_DESC dd={};dd.Format=DXGI_FORMAT_D32_FLOAT;dd.ViewDimension=D3D11_DSV_DIMENSION_TEXTURE2D;
            DX(dev->CreateDepthStencilView(b.tex.Get(),&dd,&b.dsv));
            D3D11_SHADER_RESOURCE_VIEW_DESC sd={};sd.Format=DXGI_FORMAT_R32_FLOAT;sd.ViewDimension=D3D11_SRV_DIMENSION_TEXTURE2D;sd.Texture2D.MipLevels=1;
            DX(dev->CreateShaderResourceView(b.tex.Get(),&sd,&b.srv));
        }else{
            DX(dev->CreateRenderTargetView(b.tex.Get(),nullptr,&b.rtv));
            DX(dev->CreateShaderResourceView(b.tex.Get(),nullptr,&b.srv));
        }
    }
    void texture(View& view,const char* file,int w,int h,int count=1,int channels=4){
        auto bytes=Asset(file).all(size_t(w)*h*channels*count);
        D3D11_TEXTURE2D_DESC d={};
        d.Width=w;d.Height=h;d.ArraySize=count;d.Format=channels==1?DXGI_FORMAT_R8_UNORM:channels==2?DXGI_FORMAT_R8G8_UNORM:rgba;d.SampleDesc.Count=1;
        d.MiscFlags=D3D11_RESOURCE_MISC_GENERATE_MIPS;d.BindFlags=D3D11_BIND_SHADER_RESOURCE|D3D11_BIND_RENDER_TARGET;
        Tex t;DX(dev->CreateTexture2D(&d,nullptr,&t));
        t->GetDesc(&d);
        for(int i=0;i<count;i++)ctx->UpdateSubresource(t.Get(),i*d.MipLevels,nullptr,bytes.data()+i*w*h*channels,w*channels,0);
        DX(dev->CreateShaderResourceView(t.Get(),nullptr,&view));ctx->GenerateMips(view.Get());
    }
    void weatherVolume(){
        D3D11_TEXTURE3D_DESC td={};
        td.Width=td.Height=td.Depth=128;td.MipLevels=1;td.Format=rgba;
        td.Usage=D3D11_USAGE_DEFAULT;td.BindFlags=D3D11_BIND_SHADER_RESOURCE|D3D11_BIND_UNORDERED_ACCESS;
        ComPtr<ID3D11Texture3D> volume;
        DX(dev->CreateTexture3D(&td,nullptr,&volume));
        ComPtr<ID3D11UnorderedAccessView> out;
        DX(dev->CreateUnorderedAccessView(volume.Get(),nullptr,&out));
        auto binary=Asset("cloudCS.cso").all();
        ComPtr<ID3D11ComputeShader> shader;
        DX(dev->CreateComputeShader(binary.data(),binary.size(),nullptr,&shader));
        ctx->CSSetShader(shader.Get(),nullptr,0);
        ctx->CSSetUnorderedAccessViews(0,1,out.GetAddressOf(),nullptr);ctx->Dispatch(32,32,32);
        ID3D11UnorderedAccessView* done=nullptr;
        ctx->CSSetUnorderedAccessViews(0,1,&done,nullptr);ctx->CSSetShader(nullptr,nullptr,0);
        DX(dev->CreateShaderResourceView(volume.Get(),nullptr,&vapor));
        ctx->PSSetShaderResources(28,1,vapor.GetAddressOf());
    }
    void resources(){
        weatherVolume();
        // The LUT ships in DX10 DDS form, 48^3 RGB9E5, no mip levels.
        {
            auto raw=Asset("tony_mc_mapface.dds").all(148+48*48*48*4);
            if(memcmp(raw.data(),"DDS ",4)||memcmp(raw.data()+84,"DX10",4)||raw[128]!=67)
                throw std::runtime_error("Wrong display transform format");
            D3D11_TEXTURE3D_DESC td={};td.Width=td.Height=td.Depth=48;td.MipLevels=1;
            td.Format=DXGI_FORMAT_R9G9B9E5_SHAREDEXP;td.Usage=D3D11_USAGE_IMMUTABLE;td.BindFlags=D3D11_BIND_SHADER_RESOURCE;
            D3D11_SUBRESOURCE_DATA lut={raw.data()+148,48*4,48*48*4};
            ComPtr<ID3D11Texture3D> volume;
            DX(dev->CreateTexture3D(&td,&lut,&volume));DX(dev->CreateShaderResourceView(volume.Get(),nullptr,&tony));
            ctx->PSSetShaderResources(19,1,tony.GetAddressOf());
        }
        {
            D3D11_TEXTURE3D_DESC spec={};
            spec.Width=VX;spec.Height=VY;spec.Depth=VZ;spec.MipLevels=1;spec.Format=rgba;
            spec.BindFlags=D3D11_BIND_SHADER_RESOURCE;spec.Usage=D3D11_USAGE_IMMUTABLE;
            auto grid=Asset("lanterns.bin").all(VX*VY*VZ*4);
            D3D11_SUBRESOURCE_DATA data={grid.data(),VX*4,VX*VY*4};
            ComPtr<ID3D11Texture3D> tex;
            DX(dev->CreateTexture3D(&spec,&data,&tex));DX(dev->CreateShaderResourceView(tex.Get(),nullptr,&lamps));
            ctx->PSSetShaderResources(32,1,lamps.GetAddressOf());
        }
        {
            constexpr int n=512;
            D3D11_TEXTURE2D_DESC d={};
            d.Width=n;d.Height=n;d.ArraySize=1;d.MipLevels=1;d.SampleDesc.Count=1;
            d.Usage=D3D11_USAGE_IMMUTABLE;d.Format=DXGI_FORMAT_R32G32B32A32_FLOAT;d.BindFlags=D3D11_BIND_SHADER_RESOURCE;
            auto grid=Asset("moorings.bin").all(n*n*sizeof(V4));
            D3D11_SUBRESOURCE_DATA data={grid.data(),n*sizeof(V4),0};
            Tex tex;DX(dev->CreateTexture2D(&d,&data,&tex));
            DX(dev->CreateShaderResourceView(tex.Get(),nullptr,&moorings));
            ctx->PSSetShaderResources(33,1,moorings.GetAddressOf());
        }
        texture(spoor,"spoor.bin",960,2880,1,2);
        ctx->PSSetShaderResources(62,1,spoor.GetAddressOf());
        texture(snowline,"snowslope.bin",1025,1025);
        ctx->PSSetShaderResources(61,1,snowline.GetAddressOf());
        texture(aisle,"storelight.bin",512,896);
        ctx->PSSetShaderResources(59,1,aisle.GetAddressOf());
        texture(stock,"stock.bin",256,256,110);
        ctx->PSSetShaderResources(58,1,stock.GetAddressOf());
        texture(foothill,"foothill.bin",1280,1280);
        ctx->PSSetShaderResources(57,1,foothill.GetAddressOf());
        texture(slip,"slip.bin",1024,1024);
        ctx->PSSetShaderResources(56,1,slip.GetAddressOf());
        texture(gilding,"gilding.bin",2048,2048);
        ctx->PSSetShaderResources(55,1,gilding.GetAddressOf());
        texture(ergLight,"ergLight.bin",960,960);
        ctx->PSSetShaderResources(38,1,ergLight.GetAddressOf());
        texture(sandfield,"sandfield.bin",960,960);
        ctx->PSSetShaderResources(34,1,sandfield.GetAddressOf());
        texture(woodland,"woodland.bin",320,320,120);
        ctx->PSSetShaderResources(31,1,woodland.GetAddressOf());
        texture(fieldwork,"fieldwork.bin",768,768,42);
        ctx->PSSetShaderResources(30,1,fieldwork.GetAddressOf());
        texture(office,"office.bin",64,128,16);
        ctx->PSSetShaderResources(49,1,office.GetAddressOf());
        texture(rooms,"rooms.bin",1024,512,8);
        ctx->PSSetShaderResources(37,1,rooms.GetAddressOf());
        texture(districtParts,"district.bin",512,512,41);
        ctx->PSSetShaderResources(36,1,districtParts.GetAddressOf());
        texture(models,"models.bin",768,768,27);
        ctx->PSSetShaderResources(29,1,models.GetAddressOf());
        texture(ripples,"ripples.bin",320,320,64);
        texture(shallows,"shallows.bin",2048,2048);
        ctx->PSSetShaderResources(25,1,ripples.GetAddressOf());
        ctx->PSSetShaderResources(26,1,shallows.GetAddressOf());
        texture(leaves,"leaves.bin",1024,1024,16);
        texture(forest,"forest.bin",384,384,32);
        texture(coach,"coach.bin",1024,1024,9);
        ctx->PSSetShaderResources(22,1,leaves.GetAddressOf());
        ctx->PSSetShaderResources(23,1,forest.GetAddressOf());
        ctx->PSSetShaderResources(24,1,coach.GetAddressOf());
        texture(underwood,"underwood.bin",4096,3072,1,1);
        ctx->PSSetShaderResources(47,1,underwood.GetAddressOf());
        texture(outcrop,"outcrop.bin",2048,2048,7,1);
        ctx->PSSetShaderResources(21,1,outcrop.GetAddressOf());
        texture(relief,"geology.bin",1024,1024,7);
        ctx->PSSetShaderResources(20,1,relief.GetAddressOf());
        texture(skytex,"sky.bin",8192,2048);
        texture(surface,"surface.bin",1024,1024,57);
        texture(deposits,"deposits.bin",1024,512);
        ctx->PSSetShaderResources(44,1,deposits.GetAddressOf());
        texture(stubble,"stubble.bin",2048,2048,1,2);
        ctx->PSSetShaderResources(54,1,stubble.GetAddressOf());
        texture(sward,"sward.bin",2560,2560);
        ctx->PSSetShaderResources(53,1,sward.GetAddressOf());
        texture(forage,"forage.bin",1024,1024);
        ctx->PSSetShaderResources(40,1,forage.GetAddressOf());
        texture(bedding,"bedding.bin",768,512,3);
        ctx->PSSetShaderResources(41,1,bedding.GetAddressOf());
        texture(cascades,"cascades.bin",1024,1024);
        ctx->PSSetShaderResources(39,1,cascades.GetAddressOf());
        texture(plant,"plant.bin",512,512,9);
        texture(print,"signs.bin",3072,4608);
        texture(water,"water.bin",512,512);
        D3D11_TEXTURE3D_DESC d={};d.Width=LX;d.Height=LY;d.Depth=LZ;d.MipLevels=1;d.Format=rgba;
        d.BindFlags=D3D11_BIND_SHADER_RESOURCE;d.Usage=D3D11_USAGE_IMMUTABLE;
        auto bytes=Asset("lights.bin").all(LX*LY*LZ*4);
        D3D11_SUBRESOURCE_DATA sd={bytes.data(),LX*4,LX*LY*4};
        ComPtr<ID3D11Texture3D> t;
        DX(dev->CreateTexture3D(&d,&sd,&t));DX(dev->CreateShaderResourceView(t.Get(),nullptr,&lighting));
        {
            D3D11_TEXTURE2D_DESC info={};info.Width=512;info.Height=2432;info.MipLevels=1;info.ArraySize=1;
            info.Format=DXGI_FORMAT_R8_UNORM;info.SampleDesc.Count=1;info.BindFlags=D3D11_BIND_SHADER_RESOURCE;
            info.Usage=D3D11_USAGE_IMMUTABLE;
            auto pixels=Asset("contact.bin").all(512*2432);D3D11_SUBRESOURCE_DATA input={pixels.data(),512,0};
            Tex result;DX(dev->CreateTexture2D(&info,&input,&result));
            DX(dev->CreateShaderResourceView(result.Get(),nullptr,&contact));ctx->PSSetShaderResources(17,1,contact.GetAddressOf());
            info.Width=info.Height=3072;
            auto map=Asset("ground.bin").all(3072*3072);
            D3D11_SUBRESOURCE_DATA data={map.data(),3072,0};
            result.Reset();
            DX(dev->CreateTexture2D(&info,&data,&result));
            DX(dev->CreateShaderResourceView(result.Get(),nullptr,&footprint));ctx->PSSetShaderResources(18,1,footprint.GetAddressOf());
        }
        int w=width,h=height;
        target(world,w,h,hdr);
        target(motion,w,h,DXGI_FORMAT_R16G16_FLOAT);
        target(depth,w,h,rgba,true);
        target(mirrorRT,w/2,h/2,hdr);
        target(mirrorZ,w/2,h/2,rgba,true);
        int gw=int(w*.5f*LookingGlass::extent+.5f),gh=int(h*.5f*LookingGlass::extent+.5f);
        target(guardedRT,gw,gh,hdr);
        target(eastRT,gw,gh,hdr);target(eastDepth,gw,gh,rgba,true);
        target(glossyRT,gw,gh,hdr);
        target(glossyDepth,gw,gh,rgba,true);
        target(guardedDepth,gw,gh,rgba,true);
        target(shopRT,w/2,h/2,hdr);
        target(roadRT,w/2,h/2,hdr);
        target(deckRT,w/2,h/2,DXGI_FORMAT_R16G16B16A16_FLOAT,false,true);
        target(bloomA,w/4,h/4,hdr);
        target(bloomB,w/4,h/4,hdr);
        target(nearAO,w/2,h/2,DXGI_FORMAT_R8_UNORM);
        target(air,w/4,h/4,DXGI_FORMAT_R16G16B16A16_FLOAT);
        target(veil,w/4,h/4,DXGI_FORMAT_R16G16B16A16_FLOAT);
        target(post,w,h,hdr);
        for(auto& b:history)target(b,w,h,DXGI_FORMAT_R16G16B16A16_FLOAT);
        target(output,w,h,rgba);
        target(shadows[0],4096,2048,rgba,true);
        target(shadows[1],2048,2048,rgba,true);
        target(shadows[2],4096,4096,rgba,true);
    }
    void geometry(){
        Asset file("valley.bin");
        Header h;file.read(&h,sizeof(h));
        if(h.version!=fileVersion||h.nv>16000000||h.ni>48000000||h.nb>50000||h.nboxes>100000)
            throw std::runtime_error("World version mismatch");
        auto load=[&](ComPtr<ID3D11Buffer>& b,u32 size,u32 flags){
            D3D11_BUFFER_DESC d={};d.BindFlags=flags;d.Usage=D3D11_USAGE_IMMUTABLE;d.ByteWidth=size;
            vector<u8> data(size);file.read(data.data(),size);
            D3D11_SUBRESOURCE_DATA init{data.data(),0,0};DX(dev->CreateBuffer(&d,&init,&b));
        };
        load(vb,h.nv*sizeof(Vertex),D3D11_BIND_VERTEX_BUFFER);
        {
            Asset ranges("levels.bin");
            detail::File hd; ranges.read(&hd,sizeof(hd));
            if(hd.version!=detail::Version||hd.vertices!=h.nv||hd.base!=h.ni||hd.batches!=h.nb||hd.count>60000000||hd.levels!=detail::N)
                throw std::runtime_error("Detail range mismatch");
            levels.resize(h.nb);ranges.read(levels.data(),sizeof(detail::Choices)*h.nb);
            Asset crest("lookout.bin");
            detail::PeakFile table;crest.read(&table,sizeof(table));
            if(table.version!=detail::PeakVersion||table.base!=h.ni+hd.count||table.batches!=h.nb||table.count>60000000)
                throw std::runtime_error("Lookout range mismatch");
            lookout.resize(h.nb);crest.read(lookout.data(),sizeof(detail::Peak)*h.nb);
            Asset bed("lakeview.bin");
            detail::PeakFile lakeTable;bed.read(&lakeTable,sizeof(lakeTable));
            if(lakeTable.version!=detail::LakeVersion||lakeTable.base!=table.base+table.count||
                lakeTable.batches!=h.nb||lakeTable.count>60000000)
                throw std::runtime_error("Lake sightlines mismatch");
            submerged.resize(h.nb);bed.read(submerged.data(),sizeof(detail::Peak)*h.nb);
            vector<u32> all(lakeTable.base+lakeTable.count);
            file.read(all.data(),h.ni*4);ranges.read(all.data()+h.ni,hd.count*4);
            crest.read(all.data()+table.base,table.count*4);
            bed.read(all.data()+lakeTable.base,lakeTable.count*4);
            Asset fragments("portions.bin");
            detail::PortionInfo inf;fragments.read(&inf,sizeof(inf));
            if(inf.version!=detail::PortionVersion||inf.indices!=all.size()||
               inf.stride!=detail::PortionIndices||inf.records!=(all.size()+inf.stride-1)/inf.stride)
                throw std::runtime_error("Portion index mismatch");
            pieces.resize(inf.records);
            fragments.read(pieces.data(),sizeof(detail::Portion)*pieces.size());
            D3D11_BUFFER_DESC d={};d.BindFlags=D3D11_BIND_INDEX_BUFFER;d.Usage=D3D11_USAGE_IMMUTABLE;d.ByteWidth=UINT(all.size()*4);
            D3D11_SUBRESOURCE_DATA init{all.data(),0,0};DX(dev->CreateBuffer(&d,&init,&ib));
        }
        batches.resize(h.nb);file.read(batches.data(),sizeof(Batch)*h.nb);
        Asset visibility("sight.bin");
        sight::Header meta;
        visibility.read(&meta,sizeof(meta));
        if(meta.version!=sight::Version||meta.arcs!=sight::Bearings||meta.batches!=h.nb||meta.count>8192)
            throw std::runtime_error("Visibility grid version mismatch");
        viewRange.cells.resize(meta.count);
        for(auto& cell:viewRange.cells){
            visibility.read(&cell.lo,sizeof(V));visibility.read(&cell.hi,sizeof(V));
            visibility.read(cell.arcs.data(),sizeof(cell.arcs));
            cell.open.resize((h.nb+7)/8);visibility.read(cell.open.data(),cell.open.size());
        }
        collider.blocks.resize(h.nboxes);file.read(collider.blocks.data(),sizeof(ActiveBox)*h.nboxes);
        D3D11_BUFFER_DESC d={};d.BindFlags=D3D11_BIND_CONSTANT_BUFFER;d.ByteWidth=sizeof(Params);
        d.Usage=D3D11_USAGE_DYNAMIC;d.CPUAccessFlags=D3D11_CPU_ACCESS_WRITE;
        DX(dev->CreateBuffer(&d,nullptr,&cb));
    }

    void pipeline(){
        auto a=Asset("worldVS.cso").all();
        DX(dev->CreateVertexShader(a.data(),a.size(),nullptr,&vs));
        D3D11_INPUT_ELEMENT_DESC il[]={
           {"POSITION",0,DXGI_FORMAT_R32G32B32_FLOAT,0,0,D3D11_INPUT_PER_VERTEX_DATA,0},
           {"NORMAL",0,rgba,0,12,D3D11_INPUT_PER_VERTEX_DATA,0},
           {"COLOR",0,rgba,0,16,D3D11_INPUT_PER_VERTEX_DATA,0},
           {"TEXCOORD",0,DXGI_FORMAT_R32G32_FLOAT,0,20,D3D11_INPUT_PER_VERTEX_DATA,0},
           {"COLOR",1,rgba,0,28,D3D11_INPUT_PER_VERTEX_DATA,0}};
        DX(dev->CreateInputLayout(il,5,a.data(),a.size(),&layout));
        a=Asset("railVS.cso").all();DX(dev->CreateVertexShader(a.data(),a.size(),nullptr,&vsRail));
        a=Asset("waterVS.cso").all();DX(dev->CreateVertexShader(a.data(),a.size(),nullptr,&vsWater));
        a=Asset("actorVS.cso").all();DX(dev->CreateVertexShader(a.data(),a.size(),nullptr,&vsActor));
        a=Asset("movingVS.cso").all();DX(dev->CreateVertexShader(a.data(),a.size(),nullptr,&vsMoving));
        a=Asset("fixedVS.cso").all();DX(dev->CreateVertexShader(a.data(),a.size(),nullptr,&vsFixed));
        a=Asset("shadowVS.cso").all();DX(dev->CreateVertexShader(a.data(),a.size(),nullptr,&vsShadow));
        a=Asset("fullVS.cso").all();DX(dev->CreateVertexShader(a.data(),a.size(),nullptr,&vsFull));
        auto ps=[&](PixelShader& dest,const char* name){
            auto data=Asset(std::string(name)+".cso").all();DX(dev->CreatePixelShader(data.data(),data.size(),nullptr,&dest));
        };
        ps(railPS,"railPS");
        ps(leafCoverage,"leafCoveragePS");ps(leafColor,"leafColorPS");ps(earth,"earthPS");ps(earthMirror,"earthMirrorPS");ps(canopy,"canopyPS");ps(canopyMirror,"canopyMirrorPS");
        ps(contour,"rangePS");ps(opaque,"worldPS");ps(mirror,"mirrorPS");ps(sky,"skyPS");ps(wet,"waterPS");ps(mask,"clipPS");
        ps(glassInner,"glassInnerPS");ps(glassOuter,"glassOuterPS");
        ps(movingPS,"movingPS");ps(bloom,"bloomPS");ps(blur,"blurPS");ps(finalPass,"finishPS");ps(taa,"taaPS");ps(ao,"aoPS");ps(fog,"fogPS");ps(glow,"glowPS");ps(detail,"detailPS");
        D3D11_RASTERIZER_DESC rs={};
        rs.CullMode=D3D11_CULL_NONE;rs.FillMode=D3D11_FILL_SOLID;rs.DepthClipEnable=TRUE;
        DX(dev->CreateRasterizerState(&rs,&raster));ctx->RSSetState(raster.Get());
        rs.ScissorEnable=TRUE;
        DX(dev->CreateRasterizerState(&rs,&scissored));
        D3D11_DEPTH_STENCIL_DESC d={};
        d.DepthEnable=TRUE;d.DepthWriteMask=D3D11_DEPTH_WRITE_MASK_ALL;
        d.DepthFunc=D3D11_COMPARISON_GREATER_EQUAL;
        DX(dev->CreateDepthStencilState(&d,&reversed));
        d.DepthFunc=D3D11_COMPARISON_LESS;
        DX(dev->CreateDepthStencilState(&d,&forward));
        d.DepthFunc=D3D11_COMPARISON_GREATER_EQUAL;d.DepthWriteMask=D3D11_DEPTH_WRITE_MASK_ZERO;
        DX(dev->CreateDepthStencilState(&d,&readOnly));
        d.DepthFunc=D3D11_COMPARISON_EQUAL;DX(dev->CreateDepthStencilState(&d,&matching));
        d.DepthEnable=FALSE;DX(dev->CreateDepthStencilState(&d,&off));
        D3D11_BLEND_DESC blend={};
        auto& t=blend.RenderTarget[0];
        t.BlendEnable=TRUE;t.SrcBlend=D3D11_BLEND_ONE;t.DestBlend=D3D11_BLEND_INV_SRC_ALPHA;t.BlendOp=D3D11_BLEND_OP_ADD;
        t.SrcBlendAlpha=D3D11_BLEND_ONE;t.DestBlendAlpha=D3D11_BLEND_ZERO;t.BlendOpAlpha=D3D11_BLEND_OP_ADD;
        t.RenderTargetWriteMask=D3D11_COLOR_WRITE_ENABLE_ALL;DX(dev->CreateBlendState(&blend,&additive));
        t.DestBlend=D3D11_BLEND_SRC1_COLOR;DX(dev->CreateBlendState(&blend,&transmission));
        D3D11_SAMPLER_DESC s={};
        s.AddressU=s.AddressV=s.AddressW=D3D11_TEXTURE_ADDRESS_WRAP;
        s.Filter=D3D11_FILTER_ANISOTROPIC;s.MaxAnisotropy=4;s.MaxLOD=D3D11_FLOAT32_MAX;s.ComparisonFunc=D3D11_COMPARISON_ALWAYS;
        DX(dev->CreateSamplerState(&s,&repeat));
        s.Filter=D3D11_FILTER_MIN_MAG_MIP_LINEAR;
        DX(dev->CreateSamplerState(&s,&linear));
        s.AddressU=s.AddressV=s.AddressW=D3D11_TEXTURE_ADDRESS_CLAMP;
        DX(dev->CreateSamplerState(&s,&clamp));
        s.Filter=D3D11_FILTER_COMPARISON_MIN_MAG_LINEAR_MIP_POINT;s.ComparisonFunc=D3D11_COMPARISON_LESS_EQUAL;
        DX(dev->CreateSamplerState(&s,&comp));
        ID3D11SamplerState* samples[]={repeat.Get(),clamp.Get(),linear.Get(),comp.Get()};
        ctx->PSSetSamplers(0,4,samples);
        ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
        ctx->IASetInputLayout(layout.Get());
        UINT stride=sizeof(Vertex),off0=0;
        ctx->IASetVertexBuffers(0,1,vb.GetAddressOf(),&stride,&off0);
        ctx->IASetIndexBuffer(ib.Get(),DXGI_FORMAT_R32_UINT,0);
        ctx->VSSetConstantBuffers(0,1,cb.GetAddressOf());ctx->PSSetConstantBuffers(0,1,cb.GetAddressOf());
        {
            // Two closest pairs per longitudinal metre, including the flared landing.
            // Pre-sorting here avoids per-pixel loops over all 32 lights.
            V4 lanes[192][2]{};
            for(int i=0;i<192;i++){
                float d0=1e9f,d1=1e9f;
                for(int k=0;k<=80;k++)if(hasLamp(k)){
                    V4 at=bridgeLight(k);
                    float d=fabsf(i-176+.5f-at.z);
                    if(d<d0){
                        lanes[i][1]=lanes[i][0];d1=d0;d0=d;lanes[i][0]=at;
                    }else if(d<d1){lanes[i][1]=at;d1=d;}
                }
            }
            D3D11_BUFFER_DESC bd{};
            bd.ByteWidth=sizeof(lanes);bd.Usage=D3D11_USAGE_IMMUTABLE;bd.BindFlags=D3D11_BIND_CONSTANT_BUFFER;
            D3D11_SUBRESOURCE_DATA src{lanes,0,0};
            DX(dev->CreateBuffer(&bd,&src,&bridgeFixtures));
            ctx->PSSetConstantBuffers(1,1,bridgeFixtures.GetAddressOf());
        }
        ID3D11ShaderResourceView* views[]={skytex.Get(),surface.Get(),plant.Get(),print.Get(),lighting.Get(),water.Get()};
        ctx->PSSetShaderResources(3,6,views);
    }
    void upload(){
        D3D11_MAPPED_SUBRESOURCE data={};DX(ctx->Map(cb.Get(),0,D3D11_MAP_WRITE_DISCARD,0,&data));
        memcpy(data.pData,&f,sizeof(f));ctx->Unmap(cb.Get(),0);
    }
    void bind(Buffer* color,Buffer* z,ID3D11DepthStencilState* state){
        Buffer& b=color?*color:*z;
        ID3D11RenderTargetView* view=color?color->rtv.Get():nullptr;
        ctx->OMSetRenderTargets(color?1:0,&view,z?z->dsv.Get():nullptr);
        ctx->OMSetDepthStencilState(state,0);
        D3D11_VIEWPORT vp={0,0,(float)b.w,(float)b.h,0,1};
        ctx->RSSetViewports(1,&vp);
    }
    void slot(int s,const Buffer* b){
        ID3D11ShaderResourceView* v=b?b->srv.Get():nullptr;
        ctx->PSSetShaderResources(s,1,&v);
    }
    void rect(PixelShader& p){
        ctx->VSSetShader(vsFull.Get(),nullptr,0);ctx->PSSetShader(p.Get(),nullptr,0);ctx->Draw(3,0);
    }
    V4 region(V c,float w,float h){return {c.dot(su),c.dot(sv),w*.5f,h*.5f};}
    static float radius(V half,V axis){return fabsf(axis.x)*half.x+fabsf(axis.y)*half.y+fabsf(axis.z)*half.z;}
    void shadowMaps(){
        f.sun=row(light);f.su=row(su);f.sv=row(sv);
        f.areas[0]=region({-1,10,-218},216,108);
        f.areas[1]=region({0,64,-42},658,345);
        f.areas[2]=region({0,278,0},5150,2030);
        for(int k=0;k<3;k++){
            auto a=f.region=f.areas[k];
            upload();
            bind(nullptr,&shadows[k],forward.Get());
            ctx->ClearDepthStencilView(shadows[k].dsv.Get(),D3D11_CLEAR_DEPTH,1,0);
            ctx->VSSetShader(vsShadow.Get(),nullptr,0);
            for(int leaf=0;leaf<2;leaf++){
                ctx->PSSetShader(leaf?mask.Get():nullptr,nullptr,0);
                for(auto& b:batches){
                    if((b.flags&NoCast)||((b.flags&Leaves)!=0)!=leaf)continue;
                    if(fabsf(b.center.dot(su)-a.x)>radius(b.half,su)+a.z||
                       fabsf(b.center.dot(sv)-a.y)>radius(b.half,sv)+a.w)continue;
                    if(k==0&&(b.center.x-b.half.x>135||b.center.x+b.half.x< -128))continue;
                    if(k==1&&fabsf(b.center.x)-b.half.x>562)continue;
                    if(k==2&&b.flags&Small)continue;
                    ctx->DrawIndexed(b.count,b.start,0);
                }
            }
        }
        ctx->OMSetRenderTargets(0,nullptr,nullptr);
        for(int k=0;k<3;k++)slot(9+k,&shadows[k]);
    }
    void bakeProbes(){
        // Capture nearby buildings, wires and incandescent signs in six static radiance probes.
        // They have no role in rendering distant scenery.
        constexpr int S=512;
        Buffer rt,z;target(rt,S,S,hdr);target(z,S,S,hdr,true);
        D3D11_TEXTURE2D_DESC d={};d.Width=d.Height=S;d.ArraySize=36;d.SampleDesc.Count=1;d.Format=hdr;
        d.MiscFlags=D3D11_RESOURCE_MISC_GENERATE_MIPS|D3D11_RESOURCE_MISC_TEXTURECUBE;
        d.BindFlags=D3D11_BIND_SHADER_RESOURCE|D3D11_BIND_RENDER_TARGET;
        Tex array;DX(dev->CreateTexture2D(&d,nullptr,&array));array->GetDesc(&d);
        D3D11_SHADER_RESOURCE_VIEW_DESC dv={};
        dv.Format=hdr;dv.ViewDimension=D3D11_SRV_DIMENSION_TEXTURECUBEARRAY;dv.TextureCubeArray.MipLevels=d.MipLevels;
        dv.TextureCubeArray.NumCubes=6;
        DX(dev->CreateShaderResourceView(array.Get(),&dv,&probes));
        // Keep the real reversed-Z depth of all six faces for local parallax.
        // A missing surface stores zero, which also makes sky rays invariant.
        D3D11_TEXTURE2D_DESC dz=d;
        dz.MipLevels=1;
        dz.Format=DXGI_FORMAT_R32_TYPELESS;
        dz.BindFlags=D3D11_BIND_SHADER_RESOURCE;
        dz.MiscFlags=D3D11_RESOURCE_MISC_TEXTURECUBE;
        Tex reliefArray;DX(dev->CreateTexture2D(&dz,nullptr,&reliefArray));
        dv.Format=DXGI_FORMAT_R32_FLOAT;
        dv.TextureCubeArray.MipLevels=1;
        DX(dev->CreateShaderResourceView(reliefArray.Get(),&dv,&streetDepth));
        constexpr float locations[]={-245.78f,-231.741f,-216.487f,-201.536f,-188.028f,-220.71f};
        for(int i=0;i<6;i++)for(int k=0;k<6;k++){
            V center{i==5?-10.31f:-7.25f,Harbour+1.42f,locations[i]};
            Camera c{center,k==0?90.f:k==1?-90.f:k==5?180.f:0.f,k==2?90.f:k==3?-90.f:0.f,90};
            camera(c,0,false,false);f.right.w=1;f.up.w=1;f.mode.x=2;
            f.pixel={1.f/S,1.f/S,S,S};upload();
            bind(&rt,&z,reversed.Get());ctx->ClearDepthStencilView(z.dsv.Get(),D3D11_CLEAR_DEPTH,0,0);
            rect(sky);collect(c,false,false);
            list.erase(std::remove_if(list.begin(),list.end(),[&](Draw item){
                const auto& batch=batches[item.i];
                return i<5&&(batch.flags&Vehicle)&&fabsf(batch.center.x-center.x)<1.43f
                       &&fabsf(batch.center.z-center.z)<2.85f;
            }),list.end());
            renderList(mirror);
            ctx->OMSetRenderTargets(0,nullptr,nullptr);
            ctx->CopySubresourceRegion(array.Get(),(i*6+k)*d.MipLevels,0,0,0,rt.tex.Get(),0,nullptr);
            ctx->CopySubresourceRegion(reliefArray.Get(),i*6+k,0,0,0,z.tex.Get(),0,nullptr);
        }
        ctx->GenerateMips(probes.Get());ctx->PSSetShaderResources(15,1,probes.GetAddressOf());
        ctx->PSSetShaderResources(48,1,streetDepth.GetAddressOf());
    }
    void restrictPixels(const sight::Window& area,const Buffer& b){
        const sight::Rect& e=area.envelope;
        D3D11_RECT bounds={max(0L,(long)(e.left*b.w)-3),max(0L,(long)(e.top*b.h)-3),
                       min((long)b.w,(long)(e.right*b.w)+4),min((long)b.h,(long)(e.bottom*b.h)+4)};
        ctx->RSSetScissorRects(1,&bounds);ctx->RSSetState(scissored.Get());
    }
    // Damp cedar reflects only the local handrail and the nearby paper lamps.
    // The vertices are mirrored across the grade at their own station, so the
    // reflection also follows the two curved easements and the landing.
    void varnish(Camera c,float t){
        camera(c,t,false,false);
        bind(&deckRT,&mirrorZ,reversed.Get());
        const float clear[4]={};
        ctx->ClearRenderTargetView(deckRT.rtv.Get(),clear);
        ctx->ClearDepthStencilView(mirrorZ.dsv.Get(),D3D11_CLEAR_DEPTH,0,0);
        ctx->VSSetShader(vsRail.Get(),nullptr,0);ctx->PSSetShader(railPS.Get(),nullptr,0);
        for(auto& b:batches)if(b.flags&BridgeRail){
            if(fabsf(b.center.z-c.eye.z)>b.half.z+39.f)continue;
            ctx->DrawIndexed(b.count,b.start,0);
            ++drawcalls;triangles+=b.count/3;
        }
        ctx->OMSetRenderTargets(0,nullptr,nullptr);
        ctx->GenerateMips(deckRT.srv.Get());slot(45,&deckRT);
    }
    // The shop window is vertical. Its virtual observer reflects X and
    // heading while retaining pitch, and therefore flips horizontal screen
    // coordinates. Fit the scissor and batch planes to the eight panes.
    sight::Window windowView;
    void shopMirror(Camera c,float t){
        if(fabsf(c.eye.z+220.71f)>29.8f||c.eye.x<=-11.799f)return;
        c.eye.x=-23.598f-c.eye.x;
        c.yaw=-c.yaw;
        windowView.clear();
        sight::Projector project(c,float(width)/height);
        for(int j=0;j<8;j++){
            V p=V{-11.799f,4.422f,-226.796f+1.5215f*j}-c.eye;
            V a=Z*1.522f,b=Y*3.018f;
            windowView.include(project.quad(p,p+a,p+a+b,p+b),.009f,.016f);
        }
        if(!windowView.envelope.valid())return;
        f.jitter.x=-f.jitter.x;
        camera(c,t,false,false);f.mode.x=4;upload();
        bind(&shopRT,&mirrorZ,reversed.Get());
        restrictPixels(windowView,shopRT);
        ctx->ClearDepthStencilView(mirrorZ.dsv.Get(),D3D11_CLEAR_DEPTH,0,0);
        collect(c,true,false,true);
        renderList(mirror);rect(sky);
        ctx->RSSetState(raster.Get());
        ctx->OMSetRenderTargets(0,nullptr,nullptr);
        slot(60,&shopRT);
        f.jitter.x=-f.jitter.x;
    }
    void streetMirror(Camera c,float t){
        const float y=c.eye.y;c.eye.y-=2*Harbour;
        camera(c,t,true,false);f.mode.x=3;f.sun.w=y;upload();
        Buffer& color=useMargin?glossyRT:roadRT;
        Buffer& layer=useMargin?glossyDepth:mirrorZ;
        bind(&color,&layer,reversed.Get());
        restrictPixels(viewRange.street,color);
        ctx->ClearDepthStencilView(layer.dsv.Get(),D3D11_CLEAR_DEPTH,0,0);
        collect(c,true,false);renderList(mirror);rect(sky);
        ctx->RSSetState(raster.Get());
    }
    #include "probes.inl"
    void init(HWND hwnd,int w,int h,bool profile=false){
        device(hwnd,w,h);geometry();resources();pipeline();shadowMaps();bakeProbes();
        if(profile)sync();
        double start=now();
        if(profile)usageBefore=videoUsage();
        cityReflections();
        if(profile){sync();probeTime=now()-start;usageAfter=videoUsage();}
    }
    static V reflect(V v,bool mirrored){return mirrored?V{v.x,-v.y,v.z}:v;}
    void camera(const Camera& c,float time,bool mir,bool lock){
        V r=reflect(c.right(),mir),u=reflect(c.up(),mir),front=reflect(c.front(),mir);
        float half=tanf(c.fov*Rad*.5f),aspect=float(width)/height;
        f.eye=row(reflect(c.eye,mir),time);f.right=row(r,aspect*half);f.up=row(u,half);f.fwd=row(front,panorama?1.f:0.f);
        f.pixel={1.f/width,1.f/height,(float)width,(float)height};
        f.sun=row(light,5.875f+(c.eye.y-5.875f)*(69.7f/(Summit-Harbour)));
        f.mode={float(mir),float(reset||lock),float(frame%1024),float(age)};
        upload();
    }
    struct Draw {u32 i;float key;u32 start,count;};
    vector<Draw> list;
    bool refineRanges=true;
    vector<detail::Portion> pieces;
    vector<Draw> trimmed;
    void shorten(const Camera& c,V pos,V x,V y,V z,float h,float v,bool mirrorPass,bool shop){
        // Match the actual screen-space scissor (including its filter apron).
        // Slightly dilate the four planes for pixel rounding and AA jitter.
        float xmin=0,ymin=0,xmax=1,ymax=1,cut=-1e6f;
        if(mirrorPass){
            bool road=!shop&&f.mode.x>2.5f;
            const auto& w=shop?windowView:(road?viewRange.street:viewRange.river);
            xmin=w.envelope.left;ymin=w.envelope.top;xmax=w.envelope.right;ymax=w.envelope.bottom;
            cut=shop?-11.798f:road?4.263f:-.061f;
        }
        float dx=mirrorPass?14.f/width:1.6f/width,dy=mirrorPass?14.f/height:1.6f/height;
        V planes[]={z,z*((1-2*xmin+dx)*h)+x,z*((2*xmax-1+dx)*h)-x,
                      z*((1-2*ymin+dy)*v)-y,z*((2*ymax-1+dy)*v)+y};
        auto visible=[&](const detail::Portion& w){
            if(mirrorPass&&(shop?w.center.x+w.extent.x:w.center.y+w.extent.y)<cut)return false;
            V d=w.center-pos;
            for(V p:planes)if(d.dot(p)<-radius(w.extent,p)-.017f)return false;
            return true;
        };
        trimmed.clear();
        constexpr u32 S=detail::PortionIndices,Gap=3*S;
        for(auto item:list){
            auto speed=batches[item.i].flags;
            if(item.count<S*3||speed&(Flying|Soaring|Falling|Windscreen|Glow|Traffic)){
                trimmed.push_back(item);continue;
            }
            // Keep the previous sort and sharing decisions. Elide only
            // certified empty heads/tails or long runs of invisible pieces.
            u32 stop=item.start+item.count,from=stop,last=stop;
            for(u32 a=item.start;a<stop;){
                u32 k=a/S,b=min(stop,(k+1)*S);
                if(visible(pieces[k])){
                    if(from==stop)from=a;
                    else if(a-last>=Gap){
                        trimmed.push_back({item.i,item.key,from,last-from});from=a;
                    }
                    last=b;
                }
                a=b;
            }
            if(from!=stop)trimmed.push_back({item.i,item.key,from,last-from});
        }
        list.swap(trimmed);
    }

    void collect(const Camera& c,bool mirrorPass,bool flares,bool shop=false){
        bool flip=mirrorPass&&!shop;
        V x=reflect(c.right(),flip),y=reflect(c.up(),flip),z=reflect(c.front(),flip);
        V pos=reflect(c.eye,flip);
        float v=tanf(.5f*c.fov*Rad),h=v*width/height;
        std::array<V,5> planes={z,z*h+x,z*h-x,z*v+y,z*v-y};
        list.clear();
        // Distant batches become eligible before they can be seen through the
        // valley's air layer (the reveal begins at Sun.w=52 in scenery.hlsl).
        float density=flip&&useMargin?v/LookingGlass::extent:v;
        detail::Screen error(density,height,mirrorPass);
        float limit=361.f+97.f*smooth(5.8f,55.f,f.sun.w)+5635*smooth(41,51.8f,f.sun.w);
        if(shop)limit=135.f;
        bool lookoutView=peakEnabled&&viewRange.selected&&!mirrorPass&&detail::Lookout::inside(c.eye);
        bool lakeView=lakeCull&&flip&&viewRange.selected&&detailEnabled&&viewRange.compact&&f.mode.x==1.f&&detail::LakeSeat::inside(c.eye);
        bool join=coalesce&&viewRange.selected&&!flares&&!batchLog.is_open();
        for(u32 k=0;k<batches.size();k++){
            auto& b=batches[k];
            if(((b.flags&Glow)!=0)!=flares)continue;
            if(mirrorPass&&(b.flags&Unreflected))continue;
            if(shop&&(b.center.x+b.half.x<-11.799f||b.center.y+b.half.y<-.1f))continue;
            if(flip&&b.center.y+b.half.y<(viewRange.compact&&f.mode.x>2.5f?4.256f:0.f))continue;
            if(!mirrorPass&&viewRange.selected&&!(viewRange.selected->open[k/8]&(1u<<(k%8))))continue;
            V q=b.center-pos,ext=b.half;
            // Each bridge lane moves on one axis. An axis-aligned bound
            // expanded equally in every direction reaches behind the camera
            // even when the entire crossing is out of view. Enclose the
            // path, not this frame's discrete traffic positions.
            if((b.flags&Traffic)&&viewRange.compact&&viewRange.selected){
                bool arch=b.center.x>0;
                V axis=arch?X:V{-.92050485f,0,.39073113f};
                float halfRun=arch?115.65f:137.5f;
                V middle=q+axis*(halfRun-(arch?171.f:177.f));
                float rise=arch?2.7f:.17f;
                V shell=ext-V{194,9,85}+V{.24f,arch?2.95f:5.38f,.24f};
                middle.y+=rise;
                bool seen=true;
                for(auto n:planes)
                    if(middle.dot(n)<-radius(shell,n)-halfRun*fabsf(n.dot(axis))-.26f){seen=false;break;}
                if(!seen)continue;
            }
            bool vis=true;
            for(auto a:planes)if(q.dot(a)< -radius(ext,a)-.15f){vis=false;break;}
            if(!vis)continue;
            V mind={max(0.f,fabsf(q.x)-ext.x),max(0.f,fabsf(q.y)-ext.y),max(0.f,fabsf(q.z)-ext.z)};
            float d2=mind.dot(mind);
            if(d2>limit*limit)continue;
            if(mirrorPass&&(viewRange.selected||shop)){
                auto& area=shop?windowView:(f.mode.x>2.5f?viewRange.street:viewRange.river);
                if(!area.overlaps(q,ext,x,y,z,h,v))continue;
            }
            int level=detailEnabled&&viewRange.selected?error.select(d2):-1;
            if(b.flags&(Survey|Terrain))
                level=mirrorPass&&detailEnabled&&viewRange.selected&&viewRange.compact?0:-1;
            detail::Span span=level<0?detail::Span{b.start,b.count}:levels[k][level];
            if(lookoutView)span=lookout[k][level+1];
            if(lakeView)span=submerged[k][level+1];
            if(!span.count)continue;
            float key=d2+((b.flags&Leaves)?45000.f:0);
            if(join&&!list.empty()&&!(b.flags&(Flying|Falling))){
                auto& last=list.back();
                constexpr u32 shader=Leaves|Flying|Falling|Terrain|Survey|FixedMesh|Windscreen;
                if(last.start+last.count==span.first&&((batches[last.i].flags^b.flags)&shader)==0){
                    bool similar=(b.flags&(Survey|Terrain))||(!mirrorPass&&(b.flags&Leaves))||max(key,last.key)<min(key,last.key)*3+120;
                    if(similar){
                        last.count+=span.count;last.key=min(last.key,key);continue;
                    }
                }
            }
            list.push_back({k,key,span.first,span.count});
        }
        std::sort(list.begin(),list.end(),[](Draw a,Draw b){return a.key<b.key;});
        if(refineRanges&&!flares&&viewRange.selected&&!batchLog.is_open())
            shorten(c,pos,x,y,z,h,v,mirrorPass,shop);
        if(batchLog.is_open()){
            const char* stage=flares?"glow":shop?"window":mirrorPass?(f.mode.x>2.5f?"street":"river"):"main";
            batchLog<<reportView<<','<<stage;
            for(const auto& a:list)batchLog<<','<<a.i;
            batchLog<<'\n';
        }
    }
    void renderList(PixelShader& ps,bool deferMotion=false){
        ctx->VSSetShader(vs.Get(),nullptr,0);ctx->PSSetShader(ps.Get(),nullptr,0);
        bool reflection=ps.Get()==mirror.Get();
        auto* active=ps.Get();
        auto* deform=vs.Get();
        for(auto item:list){
            auto& b=batches[item.i];
            if(deferMotion&&(b.flags&(Flying|Falling|Leaves|Windscreen)))continue;
            auto* vertex=(b.flags&(Flying|Falling))?vsActor.Get():((b.flags&FixedMesh)?vsFixed.Get():vs.Get());
            if(vertex!=deform){ctx->VSSetShader(vertex,nullptr,0);deform=vertex;}
            auto* next=ps.Get();
            if(b.flags&Survey)next=contour.Get();
            else if(b.flags&Terrain)next=reflection?earthMirror.Get():earth.Get();
            else if(b.flags&Leaves)next=reflection?canopyMirror.Get():canopy.Get();
            if(active!=next){ctx->PSSetShader(next,nullptr,0);active=next;}
            ctx->DrawIndexed(item.count,item.start,0);
            ++drawcalls;triangles+=item.count/3;
        }
    }
    void drawTrees(PixelShader& pass){
        ctx->VSSetShader(vs.Get(),nullptr,0);
        ctx->PSSetShader(pass.Get(),nullptr,0);
        for(auto& item:list){
            if(!(batches[item.i].flags&Leaves))continue;
            ctx->DrawIndexed(item.count,item.start,0);
            ++drawcalls;triangles+=item.count/3;
        }
    }
    void objects(){
        // Write exact, opaque water and building depths before evaluating
        // expensive surface shading. Neither sky nor surveyed terrain can
        // reveal more pixels by being drawn in this prepass.
        ctx->OMSetRenderTargets(0,nullptr,depth.dsv.Get());
        ctx->PSSetShader(nullptr,nullptr,0);
        if(viewRange.river.envelope.valid()){
            restrictPixels(viewRange.river,world);
            ctx->VSSetShader(vsWater.Get(),nullptr,0);ctx->Draw(3,0);
            ctx->RSSetState(raster.Get());
        }
        ID3D11VertexShader* active=nullptr;
        for(auto& item:list){
            u32 flags=batches[item.i].flags;
            if(flags&(Leaves|Flying|Falling|Terrain|Survey|Windscreen))continue;
            auto* next=flags&FixedMesh?vsFixed.Get():vs.Get();
            if(active!=next){ctx->VSSetShader(next,nullptr,0);active=next;}
            ctx->DrawIndexed(item.count,item.start,0);
            ++drawcalls;triangles+=item.count/3;
        }
        markTime(Timing::Objects);
        if(useMask)drawTrees(leafCoverage);
        markTime(Timing::Masks);
        bind(&world,&depth,reversed.Get());
        renderList(opaque,true);
        markTime(Timing::Crowns);
        if(useMask){
            ctx->OMSetDepthStencilState(matching.Get(),0);
            drawTrees(leafColor);
            ctx->OMSetDepthStencilState(reversed.Get(),0);
        }else drawTrees(canopy);
    }
    void movingObjects(){
        // Only the few mobile meshes need a second render target. The
        // landscape has already filled the depth buffer, including water.
        const float zero[]={0,0,0,0};
        ctx->ClearRenderTargetView(motion.rtv.Get(),zero);
        ID3D11RenderTargetView* rt[]={world.rtv.Get(),motion.rtv.Get()};
        ctx->OMSetRenderTargets(2,rt,depth.dsv.Get());
        ctx->VSSetShader(vsMoving.Get(),nullptr,0);
        ctx->PSSetShader(movingPS.Get(),nullptr,0);
        for(auto i:list){
            auto& b=batches[i.i];
            if(!(b.flags&(Flying|Falling)))continue;
            ctx->DrawIndexed(i.count,i.start,0);
            ++drawcalls;triangles+=i.count/3;
        }
        ctx->OMSetRenderTargets(1,rt,depth.dsv.Get());
    }
    void panes(){
        // One destination HDR target. SRC1_COLOR modulates the background
        // independently per channel. Sort cars, then back and front glass.
        bool used=false;
        for(auto it=list.rbegin();it!=list.rend();++it){
            if(!(batches[it->i].flags&Windscreen))continue;
            if(!used){
                ctx->VSSetShader(vsFixed.Get(),nullptr,0);
                ctx->OMSetBlendState(transmission.Get(),nullptr,~0u);
                used=true;
            }
            for(int layer=0;layer<2;++layer){
                ctx->PSSetShader(layer?glassOuter.Get():glassInner.Get(),nullptr,0);
                ctx->OMSetDepthStencilState(layer?reversed.Get():readOnly.Get(),0);
                ctx->DrawIndexed(it->count,it->start,0);
                ++drawcalls;triangles+=it->count/3;
            }
        }
        if(used)ctx->OMSetBlendState(nullptr,nullptr,~0u);
    }
    static constexpr float sequenceX[]={0,-.25f,.25f,-.375f,.125f,-.125f,.375f,-.4375f};
    static constexpr float sequenceY[]={-.16667f,.16667f,-.38889f,-.05556f,.27778f,-.27778f,.05556f,.38889f};
    bool reuseMirror=true;
    bool useMargin=false;
    LookingGlass previousLake,previousRoad;
    // The road and the river can share no depth target while either map
    // may be reused. Normally the two fresh renders fall on opposite frames.
    template<bool Road> void planePass(const Camera& c,float t){
        auto& old=Road?previousRoad:previousLake;
        auto& window=Road?viewRange.street:viewRange.river;
        auto& projector=Road?f.roadWarp:f.projected;
        auto refresh=[&](const Camera& lens){
            if constexpr(Road)streetMirror(lens,t);
            else landscape(lens,t,true);
        };
        projector[2]={0,0,1,0};useMargin=false;
        if(!window.envelope.valid())return;
        bool stable=reuseMirror&&viewRange.enabled&&!panorama&&!reset&&age>0&&
            c.eye.x==f.lastEye.x&&c.eye.z==f.lastEye.z&&c.eye.y==f.lastEye.y;
        if(!stable){
            refresh(c);
            return;
        }
        if(old.number+1==frame&&old.time<=t&&t-old.time<=.036f&&((frame&1)==(Road?0u:1u))){
            old.map(c,f.jitter,float(width)/height);
            if(old.contains(window)){
                useMargin=true;
                for(int i=0;i<3;i++)projector[i]=old.matrix[i];
                return;
            }
        }
        float tangent=tanf(c.fov*.5f*Rad);
        V4 jitter=f.jitter;
        auto aperture=window;
        useMargin=true;
        old.cam=c;old.cam.fov=2*atanf(tangent*LookingGlass::extent)/Rad;
        old.number=frame;old.time=t;
        // Both secondary surfaces see a full eight-sample sequence at half
        // rate. The main image continues to use all phases every eight frames.
        u32 phase=((frame>>1)+(Road?3:0))&7;
        f.jitter.x=sequenceX[phase]*2/(width*LookingGlass::extent);
        f.jitter.y=sequenceY[phase]*2/(height*LookingGlass::extent);
        old.phase=f.jitter;
        old.captured=window=LookingGlass::extended(aperture);
        refresh(old.cam);
        f.jitter=jitter;
        window=aperture;
        old.map(c,jitter,float(width)/height);
        for(int i=0;i<3;i++)projector[i]=old.matrix[i];
    }
    bool halfRivers=true,writingEast=false,joinedRivers=false;
    LookingGlass arms[2];
    static sight::Window split(sight::Window a,int side){
        constexpr int N=sight::Window::Columns;
        sight::Window result;result.clear();
        for(int j=side?N/2-1:0;j<(side?N:N/2+1);j++)if(a.lo[j]<=a.hi[j]){
            result.envelope.include(float(j)/N,a.lo[j]);
            result.envelope.include(float(j+1)/N,a.hi[j]);
            result.lo[j]=a.lo[j];result.hi[j]=a.hi[j];
        }
        return result;
    }
    void waterViews(const Camera& c,float t,bool street){
        joinedRivers=writingEast=false;
        bool rotate=halfRivers&&reuseMirror&&viewRange.enabled&&!panorama&&!street&&
            !reset&&age>0&&c.eye.y>17&&c.eye.x==f.lastEye.x&&c.eye.z==f.lastEye.z&&c.eye.y==f.lastEye.y;
        auto& window=viewRange.river;
        if(!rotate||!window.envelope.valid()){planePass<false>(c,t);return;}
        auto complete=window;
        int side=frame&1;
        auto& fresh=arms[side];
        auto& other=arms[side^1];
        if(other.number+1==frame&&other.time<=t&&t-other.time<=.036f){
            // Both halves include an entire overlapping column. Water rays on
            // either side of the join carry their own projective transform.
            other.map(c,f.jitter,float(width)/height);
            joinedRivers=other.contains(split(complete,side^1));
        }
        V4 jitter=f.jitter;
        writingEast=side!=0;useMargin=true;
        fresh.cam=c;
        fresh.cam.fov=2*atanf(tanf(c.fov*.5f*Rad)*LookingGlass::extent)/Rad;
        fresh.number=frame;fresh.time=t;
        u32 phase=((frame>>1)+4*side)&7;
        f.jitter.x=sequenceX[phase]*2/(width*LookingGlass::extent);
        f.jitter.y=sequenceY[phase]*2/(height*LookingGlass::extent);
        fresh.phase=f.jitter;
        fresh.captured=window=LookingGlass::extended(joinedRivers?split(complete,side):complete);
        if(window.envelope.valid())landscape(fresh.cam,t,true);
        f.jitter=jitter;
        window=complete;
        fresh.map(c,jitter,float(width)/height);
        for(int j=0;j<3;j++){
            f.projected[j]=joinedRivers?arms[0].matrix[j]:fresh.matrix[j];
            f.eastWarp[j]=arms[1].matrix[j];
        }
        if(joinedRivers)f.projected[2].w=2;
    }
    Buffer& lakeColor(){return useMargin?(writingEast&&!joinedRivers?eastRT:guardedRT):mirrorRT;}
    Buffer& lakeDepth(){return useMargin?(writingEast&&!joinedRivers?eastDepth:guardedDepth):mirrorZ;}
    void landscape(Camera c,float t,bool mir){
        Buffer& z=mir?(useMargin?(writingEast?eastDepth:guardedDepth):mirrorZ):depth;
        Buffer& scene=mir?(useMargin?(writingEast?eastRT:guardedRT):mirrorRT):world;
        camera(c,t,mir,false);
        bind(&scene,&z,reversed.Get());
        if(mir)restrictPixels(viewRange.river,scene);
        ctx->ClearDepthStencilView(z.dsv.Get(),D3D11_CLEAR_DEPTH,0,0);
        collect(c,mir,false);
        if(mir)renderList(mirror);else objects();
        // Reverse-Z sky is evaluated only where no closer surface was drawn.
        rect(sky);
        if(mir)ctx->RSSetState(raster.Get());
        if(!mir){
            markTime(Timing::Solids);
            if(viewRange.river.envelope.valid()){
                restrictPixels(viewRange.river,world);
                slot(2,&lakeColor());slot(27,&lakeDepth());
                if(joinedRivers){slot(51,&eastRT);slot(52,&eastDepth);}
                ctx->VSSetShader(vsWater.Get(),nullptr,0);ctx->PSSetShader(wet.Get(),nullptr,0);ctx->Draw(3,0);
                slot(2,nullptr);slot(27,nullptr);
                if(joinedRivers){slot(51,nullptr);slot(52,nullptr);}
                ctx->RSSetState(raster.Get());
            }
            movingObjects();
            panes();
            markTime(Timing::Water);
            collect(c,false,true);
            ctx->OMSetDepthStencilState(readOnly.Get(),0);
            ctx->OMSetBlendState(additive.Get(),nullptr,~0u);renderList(glow);
            ctx->OMSetBlendState(nullptr,nullptr,~0u);
        }
    }
    void screen(Buffer& tgt,Buffer& src,PixelShader& ps){
        bind(&tgt,nullptr,off.Get());slot(0,&src);rect(ps);slot(0,nullptr);
    }
    Buffer& render(const Camera& c,float t){
        drawcalls=0;triangles=0;
        if(reset)age=0;
        markTime(Timing::Start);
        f.jitter={sequenceX[frame&7]*2/width,sequenceY[frame&7]*2/height,f.jitter.x,f.jitter.y};
        viewRange.prepare(c,float(width)/height);
        shopMirror(c,t);
        bool needRoad=c.eye.z< -131&&viewRange.street.envelope.valid();
        if(needRoad){
            planePass<true>(c,t);ctx->OMSetRenderTargets(0,nullptr,nullptr);
            slot(16,useMargin?&glossyRT:&roadRT);
        }
        if(c.eye.z>-202.f&&c.eye.z<-1.6f)varnish(c,t);
        markTime(Timing::Pavement);
        waterViews(c,t,needRoad);
        markTime(Timing::River);
        landscape(c,t,false);slot(16,nullptr);slot(45,nullptr);slot(60,nullptr);
        markTime(Timing::Glows);
        bind(&nearAO,nullptr,off.Get());slot(1,&depth);rect(ao);
        if(f.sun.w>13){
            bind(&air,nullptr,off.Get());
            ID3D11RenderTargetView* media[]={air.rtv.Get(),veil.rtv.Get()};
            ctx->OMSetRenderTargets(2,media,nullptr);
            rect(fog);
        }
        markTime(Timing::Volume);
        screen(bloomA,world,bloom);
        f.region={6.1f/width,0,0,0};upload();screen(bloomB,bloomA,blur);
        f.region={0,6.1f/height,0,0};upload();screen(bloomA,bloomB,blur);
        markTime(Timing::Hdr);
        slot(46,&veil);slot(43,&air);slot(12,&bloomA);slot(13,&nearAO);screen(post,world,finalPass);
        slot(46,nullptr);slot(43,nullptr);slot(12,nullptr);slot(13,nullptr);
        markTime(Timing::Finish);
        Buffer& resolved=history[frame%2];
        slot(42,&motion);slot(14,&history[(frame+1)%2]);
        screen(resolved,post,taa);
        slot(14,nullptr);slot(42,nullptr);
        markTime(Timing::Temporal);
        screen(output,resolved,detail);
        markTime(Timing::Output);
        slot(1,nullptr);ctx->OMSetRenderTargets(0,nullptr,nullptr);
        f.lastEye=f.eye;f.lastR=f.right;f.lastU=f.up;f.lastF=f.fwd;
        reset=false;frame++;if(age<128)++age;
        if(swap){
            Tex bb;DX(swap->GetBuffer(0,IID_PPV_ARGS(&bb)));
            if(paddedW==width&&paddedH==height)ctx->CopyResource(bb.Get(),output.tex.Get());
            else{
                ComPtr<ID3D11RenderTargetView> padding;
                DX(dev->CreateRenderTargetView(bb.Get(),nullptr,&padding));
                const float black[]={0,0,0,1};
                ctx->ClearRenderTargetView(padding.Get(),black);
                ctx->CopySubresourceRegion(bb.Get(),0,(paddedW-width)/2,(paddedH-height)/2,0,output.tex.Get(),0,nullptr);
            }
        }
        return output;
    }
    void present(int interval=1){
        if(swap){DX(swap->Present(interval,0));}else ctx->Flush();
    }
    Tex staging(){
        Tex t;D3D11_TEXTURE2D_DESC desc0={};
        desc0.Width=width;desc0.Height=height;desc0.MipLevels=desc0.ArraySize=desc0.SampleDesc.Count=1;
        desc0.Format=rgba;desc0.Usage=D3D11_USAGE_STAGING;desc0.CPUAccessFlags=D3D11_CPU_ACCESS_READ;
        DX(dev->CreateTexture2D(&desc0,nullptr,&t));return t;
    }
    void copyFrame(Tex& t,vector<u8>& pixels){
        pixels.resize(width*height*4);
        D3D11_MAPPED_SUBRESOURCE src;DX(ctx->Map(t.Get(),0,D3D11_MAP_READ,0,&src));
        for(u32 y=0;y<height;y++)memcpy(pixels.data()+width*4*y,(u8*)src.pData+src.RowPitch*y,width*4);
        ctx->Unmap(t.Get(),0);
    }
    void snapshot(Buffer& source,const fs::path &name){
        auto read=staging();
        ctx->CopyResource(read.Get(),source.tex.Get());
        vector<u8> pixels;copyFrame(read,pixels);
        savePng(pixels,name,width,height);
    }
    static void savePng(vector<u8>& pixels,const fs::path& name,u32 width,u32 height){
        ComPtr<IWICImagingFactory> factory;
        DX(CoCreateInstance(CLSID_WICImagingFactory,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&factory)));
        ComPtr<IWICStream> file;DX(factory->CreateStream(&file));
        DX(file->InitializeFromFilename(name.c_str(),GENERIC_WRITE));
        ComPtr<IWICBitmapEncoder> w;DX(factory->CreateEncoder(GUID_ContainerFormatPng,nullptr,&w));
        DX(w->Initialize(file.Get(),WICBitmapEncoderNoCache));
        ComPtr<IWICBitmapFrameEncode> frameW;DX(w->CreateNewFrame(&frameW,nullptr));
        DX(frameW->Initialize(nullptr));DX(frameW->SetSize(width,height));
        for(size_t i=0;i<pixels.size();i+=4)std::swap(pixels[i],pixels[i+2]);
        WICPixelFormatGUID fmt=GUID_WICPixelFormat32bppBGRA;
        DX(frameW->SetPixelFormat(&fmt));
        if(fmt!=GUID_WICPixelFormat32bppBGRA)throw std::runtime_error("WIC RGBA format");
        DX(frameW->WritePixels(height,width*4,(UINT)pixels.size(),pixels.data()));DX(frameW->Commit());DX(w->Commit());
    }
    void sync(){
        D3D11_QUERY_DESC q{D3D11_QUERY_EVENT,0};ComPtr<ID3D11Query> e;DX(dev->CreateQuery(&q,&e));
        ctx->End(e.Get());ctx->Flush();
        while(ctx->GetData(e.Get(),nullptr,0,0)==S_FALSE)Sleep(1);
    }
};
}
