// Reproject six native 96 degree game renders, all at a single world time.
// Use a shared direction field in every output, including the eight corners.
// The guard band in the input removes screen-dependent post effect seams.
#include <windows.h>
#include <wincodec.h>
#include <wrl/client.h>
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <numbers>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>
#include <sstream>
using Microsoft::WRL::ComPtr;
using std::wstring;
namespace fs=std::filesystem;
constexpr float pi=std::numbers::pi_v<float>;
struct Bgr {unsigned char b,g,r;};
struct V {
    float x=0,y=0,z=0;
    V operator+(V a)const{return {x+a.x,y+a.y,z+a.z};}
    V operator-(V a)const{return {x-a.x,y-a.y,z-a.z};}
    V operator*(float k)const{return {k*x,k*y,k*z};}
    float dot(V a)const{return x*a.x+y*a.y+z*a.z;}
    float max()const{return std::max({fabsf(x),fabsf(y),fabsf(z)});}
    float mean()const{return (x+y+z)/3;}
    Bgr rgb()const{
        auto q=[](float s){return (unsigned char)std::clamp(int(s+.5f),0,255);};
        return {q(x),q(y),q(z)};
    }
};
struct Image {
    UINT w=0,h=0;
    std::vector<Bgr> p;
    Image()=default;
    Image(UINT x,UINT y):w(x),h(y),p((size_t)x*y){}
    V pixel(int x,int y)const{
        Bgr b=p[size_t(y)*w+x];return {float(b.b),float(b.g),float(b.r)};
    }
    // Separable cardinal cubic, clamped to a two-pixel guard.
    V sample(float u,float v)const{
        float x=std::clamp((u+1)*.5f*w-.5f,1.f,w-2.001f);
        float y=std::clamp((v+1)*.5f*h-.5f,1.f,h-2.001f);
        int i=int(x),j=int(y);
        auto mix=[](V a,V b,V c,V d,float f){
            V q=(c-a)*.5f,r=(a*2-b*5+c*4-d)*.5f,s=(b*3-a-c*3+d)*.5f;
            return b+(q+(r+s*f)*f)*f;
        };
        auto row=[&](int k){
            return mix(pixel(i-1,k),pixel(i,k),pixel(i+1,k),pixel(i+2,k),x-i);
        };
        return mix(row(j-1),row(j),row(j+1),row(j+2),y-j);
    }
};
inline void check(HRESULT hr){
    if(FAILED(hr)){std::fprintf(stderr,"WIC error 0x%08lX\n",hr);throw std::runtime_error("WIC failure");}
}
struct Codec {
    ComPtr<IWICImagingFactory> wic;
    Codec(){
        check(CoCreateInstance(CLSID_WICImagingFactory,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&wic)));
    }
    Image read(const fs::path& file)const{
        ComPtr<IWICBitmapDecoder> d;ComPtr<IWICBitmapFrameDecode> fr;
        check(wic->CreateDecoderFromFilename(file.c_str(),nullptr,GENERIC_READ,WICDecodeMetadataCacheOnDemand,&d));
        check(d->GetFrame(0,&fr));
        UINT w,h;check(fr->GetSize(&w,&h));
        if(w!=h||w<640||w>8192)throw std::runtime_error("Square capture required");
        Image out(w,h);
        ComPtr<IWICFormatConverter> cv;check(wic->CreateFormatConverter(&cv));
        check(cv->Initialize(fr.Get(),GUID_WICPixelFormat24bppBGR,WICBitmapDitherTypeNone,nullptr,0,WICBitmapPaletteTypeCustom));
        check(cv->CopyPixels(nullptr,w*3,w*h*3,reinterpret_cast<BYTE*>(out.p.data())));
        return out;
    }
    void jpeg(const fs::path& path,const Image& pic,float quality,bool pano=false)const{
        ComPtr<IStream> stream;check(CreateStreamOnHGlobal(nullptr,TRUE,&stream));
        ComPtr<IWICBitmapEncoder> enc;check(wic->CreateEncoder(GUID_ContainerFormatJpeg,nullptr,&enc));
        check(enc->Initialize(stream.Get(),WICBitmapEncoderNoCache));
        ComPtr<IWICBitmapFrameEncode> frame;ComPtr<IPropertyBag2> props;
        check(enc->CreateNewFrame(&frame,&props));
        PROPBAG2 keys[2]={};
        wchar_t name[]=L"ImageQuality",color[]=L"JpegYCrCbSubsampling";
        keys[0].pstrName=name;keys[1].pstrName=color;
        VARIANT options[2]={};options[0].vt=VT_R4;options[0].fltVal=quality;
        options[1].vt=VT_UI1;options[1].bVal=WICJpegYCrCbSubsampling444;
        check(props->Write(2,keys,options));
        check(frame->Initialize(props.Get()));
        check(frame->SetSize(pic.w,pic.h));
        auto fmt=GUID_WICPixelFormat24bppBGR;
        check(frame->SetPixelFormat(&fmt));
        if(fmt!=GUID_WICPixelFormat24bppBGR)throw std::runtime_error("No JPEG encoder for BGR");
        check(frame->WritePixels(pic.h,pic.w*3,pic.w*pic.h*3,(BYTE*)pic.p.data()));
        check(frame->Commit());check(enc->Commit());
        STATSTG st={};check(stream->Stat(&st,STATFLAG_NONAME));
        HGLOBAL h;check(GetHGlobalFromStream(stream.Get(),&h));
        std::ofstream f(path,std::ios::binary);
        const char* bytes=static_cast<const char*>(GlobalLock(h));
        if(!bytes||st.cbSize.QuadPart<4)throw std::runtime_error("Missing JPEG");
        f.write(bytes,2);
        if(pano){
            std::ostringstream xml;
            xml<<"http://ns.adobe.com/xap/1.0/"<<char(0)
                <<R"(<x:xmpmeta xmlns:x="adobe:ns:meta/"><rdf:RDF xmlns:rdf="http://www.w3.org/1999/02/22-rdf-syntax-ns#">)"
                <<R"(<rdf:Description rdf:about="" xmlns:GPano="http://ns.google.com/photos/1.0/panorama/" )"
                <<R"(GPano:ProjectionType="equirectangular" GPano:UsePanoramaViewer="True" GPano:InitialHorizontalFOVDegrees="84" )"
                <<"GPano:FullPanoWidthPixels=\""<<pic.w<<"\" GPano:FullPanoHeightPixels=\""<<pic.h<<"\" "
                <<"GPano:CroppedAreaImageWidthPixels=\""<<pic.w<<"\" GPano:CroppedAreaImageHeightPixels=\""<<pic.h<<"\" "
                <<R"(GPano:CroppedAreaLeftPixels="0" GPano:CroppedAreaTopPixels="0"/></rdf:RDF></x:xmpmeta>)";
            auto x=xml.str();size_t n=x.size()+2;
            f.put(char(255)).put(char(225)).put(char(n/256)).put(char(n%256));f<<x;
        }
        f.write(bytes+2,(std::streamsize)st.cbSize.QuadPart-2);
        GlobalUnlock(h);
        if(!f)throw std::runtime_error("Could not write JPEG");
    }
};
struct Side {const char* key;V front,right,down;};
constexpr Side sides[]={
    {"Front",{0,0,1},{1,0,0},{0,-1,0}},
    {"Right",{1,0,0},{0,0,-1},{0,-1,0}},
    {"Back",{0,0,-1},{-1,0,0},{0,-1,0}},
    {"Left",{-1,0,0},{0,0,1},{0,-1,0}},
    {"Up",{0,1,0},{1,0,0},{0,0,1}},
    {"Down",{0,-1,0},{1,0,0},{0,0,-1}},
};
struct Sphere {
    static constexpr float k=.900404044f; // 1 / tan(48 degrees)
    Image src[6];
    V sample(V d)const{
        float best=d.max(),sum=0;
        V c{};
        for(int i=0;i<6;i++){
            float z=d.dot(sides[i].front);
            if(z<best*.924f)continue;
            float q=k/z,u=d.dot(sides[i].right)*q,v=d.dot(sides[i].down)*q;
            float w=std::clamp((z/best-.924f)/.076f,0.f,1.f);w=w*w*(3-2*w);
            c=c+src[i].sample(u,v)*w;sum+=w;
        }
        return c*(1/std::max(1e-5f,sum));
    }
    static V ray(int face,float x,float y){
        if(face<6)return sides[face].front+sides[face].right*x+sides[face].down*y;
        float a=x*pi,b=-y*pi*.5f;
        return {sinf(a)*cosf(b),sinf(b),cosf(a)*cosf(b)};
    }
    Image project(int face,int w,int h,int workers)const{
        Image target(w,h);
        std::atomic_int next{0};
        auto thread=[&](){
            for(;;){
                int j=next.fetch_add(1);if(j>=h)break;
                float y=2*(j+.5f)/h-1;
                for(int i=0;i<w;i++){
                    float x=2*(i+.5f)/w-1;auto d=ray(face,x,y);
                    V c=sample(d);
                    target.p[size_t(j)*w+i]=c.rgb();
                }
            }
        };
        std::vector<std::thread> pool;
        for(int k=0;k<workers;k++)pool.emplace_back(thread);
        for(auto& t:pool)t.join();
        return target;
    }
    void verify(std::ofstream& f,int w)const{
        // Trace the very same physical line from the two contributing faces.
        // Also compare a one-pixel step over the final edge to parallel steps
        // just inside it. High natural contrast must not be reported as a seam.
        f<<"face1,face2,sourceMAE,edgeMAE,withinMAE,delta\n";
        for(int a=0;a<6;a++)for(int b=a+1;b<6;b++){
            auto& x=sides[a];auto& y=sides[b];if(x.front.dot(y.front)!=0)continue;
            V tangent=x.down.dot(y.front)!=0?x.right:x.down;
            double raw=0,edge=0,inside=0;
            for(int i=0;i<w;i++){
                V ray=x.front+y.front+tangent*(2.f*(i+.5f)/w-1);
                auto tap=[&](int j){return src[j].sample(k*ray.dot(sides[j].right),k*ray.dot(sides[j].down));};
                auto mean=[](V color){return (fabsf(color.x)+fabsf(color.y)+fabsf(color.z))/3;};
                raw+=mean(tap(a)-tap(b));
                V l=sample(ray-x.front*(1.f/w)),r=sample(ray-y.front*(1.f/w));
                edge+=mean(l-r);
                inside+=.5*(mean(l-sample(ray-x.front*(3.f/w)))+mean(r-sample(ray-y.front*(3.f/w))));
            }
            f<<x.key<<','<<y.key<<','<<raw/w<<','<<edge/w<<','<<inside/w<<','<<(edge-inside)/w<<'\n';
        }
    }
};
int wmain(int argc,wchar_t** argv){
    if(argc<3)return 2;
    if(FAILED(CoInitializeEx(nullptr,COINIT_MULTITHREADED)))return 3;
    int result=0;
    try{
        Codec codec;Sphere sphere;
        fs::path in=argv[1],out=argv[2];fs::create_directories(out);
        int n=0;
        for(auto& face:sides){
            sphere.src[n]=codec.read(in/(std::string("pn")+face.key+".png"));
            if(sphere.src[n].w!=sphere.src[0].w)throw std::runtime_error("Inconsistent cube sizes");
            n++;
        }
        int size=std::max(512,int(sphere.src[0].w*Sphere::k/8+.5f)*8);
        int flat=(argc>3?std::clamp(_wtoi(argv[3]),0,16384):0)/16*16;
        int workers=argc>4?std::clamp(_wtoi(argv[4]),1,12):6;
        std::ofstream f(out/L"edges.csv");sphere.verify(f,size);
        std::printf("Cube %d px, equirectangular %d px\n",size,flat);
        for(int face=0;face<6;face++){
            auto img=sphere.project(face,size,size,workers);
            codec.jpeg(out/(std::string(sides[face].key)+".jpg"),img,.957f);
        }
        if(flat>0)codec.jpeg(out/L"sphere.jpg",sphere.project(6,flat,flat/2,workers),.956f,true);
    }catch(const std::exception& e){std::fprintf(stderr,"%s\n",e.what());result=4;}
    CoUninitialize();return result;
}
