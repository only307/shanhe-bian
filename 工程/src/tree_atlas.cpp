// Build-time orthographic depth rasterizer for the 16 nursery specimens.
// Every atlas records sun-independent detail, curved normals and alpha.
// No screenshots, view-dependent assets or runtime model loader involved.
#include "nursery.hpp"
#include <thread>
#include <atomic>
namespace valley::nursery {
constexpr int Size=384, S=Size*3, T=1024;
struct Sample {float z=-1.9f; float reflectance=0; float tilt=0; float vertical=0;};
struct Projected {V p,n,c;V2 uv;};
inline float cross(V2 a,V2 b){return a.x*b.y-a.y*b.x;}
void render(int layer,const u32* image,u32* result){
    const int species=layer/2;
    const auto& tree=models[species];
    V f=dir((layer&1)?113.4f:21.3f),b=f.right();
    float rad=.07f;
    for(auto& v:tree.leaves.v)rad=max(rad,fabsf(v.p.dot(b)));
    spans[layer]=rad*2.12f;
    vector<Sample> buffer(S*S);
    for(auto part:{&tree.stem,&tree.leaves}){
        bool leaf=part==&tree.leaves;
        vector<Projected> verts;
        verts.reserve(part->v.size());
        for(const auto& v:part->v){
            V p=v.p;
            float u=(.5f+p.dot(b)/spans[layer])*S;
            float y=(1.02f-p.y)*(S/1.04f);
            verts.push_back({{u,y,p.dot(f)},v.n,v.c,v.uv});
        }
        for(size_t j=0;j<part->f.size();j+=3){
            auto a=verts[part->f[j]],v=verts[part->f[j+1]],w=verts[part->f[j+2]];
            V2 A{a.p.x,a.p.y},B{v.p.x,v.p.y},C{w.p.x,w.p.y};
            V2 U=B-A,W=C-A;
            float det=cross(U,W);
            if(fabsf(det)<.00001f)continue;
            int left=max(0,(int)min(A.x,min(B.x,C.x))),right=min(S-1,(int)max(A.x,max(B.x,C.x)));
            int top=max(0,(int)min(A.y,min(B.y,C.y))),bottom=min(S-1,(int)max(A.y,max(B.y,C.y)));
            for(int y=top;y<=bottom;y++)for(int x=left;x<=right;x++){
                V2 xy=V2{x+.5f,y+.5f}-A;
                float d=cross(xy,W)/det,e=cross(U,xy)/det,k=1-d-e;
                if(d<0||e<0||k<0)continue;
                float z=k*a.p.z+d*v.p.z+e*w.p.z;
                auto& px=buffer[y*S+x];
                if(z<=px.z)continue;
                V c=a.c*k+v.c*d+w.c*e;
                float refl=.172f+.31f*c.y;
                if(leaf){
                    V2 uv=a.uv*k+v.uv*d+w.uv*e;
                    u32 texel=image[(int(sat(uv.y)*(T-1)+.5f))*T+int(sat(uv.x)*(T-1)+.5f)];
                    if((texel>>24)<113)continue;
                    V tex=unpack(texel);
                    refl=.057f+.93f*sqrtf(sat(c.y))*tex.dot({.27f,.626f,.104f});
                }
                V n=(a.n*k+v.n*d+w.n*e).unit();
                if(n.dot(f)<0)n=-n;
                px={z,refl,n.dot(b),n.y};
            }
        }
    }
    // Approximate hemispherical visibility and normal cones by gathering
    // neighbouring depth layers. The input has three samples per output axis.
    vector<u32> packed(Size*Size);
    vector<float> lum(Size*Size);
    float sum=0,ct=0;
    for(int y=0;y<Size;y++)for(int x=0;x<Size;x++){
        float count=0,flat=0,px=0,py=0,z=0;
        for(int k=0;k<9;k++){
            auto s=buffer[(3*y+k/3)*S+3*x+k%3];
            if(s.z< -1.8f)continue;
            count++;flat+=s.reflectance;px+=s.tilt;py+=s.vertical;z+=s.z;
        }
        if(count==0)continue;
        flat/=count;px/=count;py/=count;z/=count;
        float u=(x+.5f)/Size-.5f,v=.5f-(y+.5f)/Size;
        float cavity=0,gradX=0,gradY=0;
        for(int j=0;j<24;j++){
            float a=2.39996f*j+.39f;
            float dx=cosf(a),dy=sinf(a),r=4.f+166.f*sq((j+.5f)/24);
            int sx=int(3*x+1+dx*r),sy=int(3*y+1+dy*r);
            if(sx<0||sy<0||sx>=S||sy>=S)continue;
            auto t=buffer[sy*S+sx];
            if(t.z< -1.8f)continue;
            float horizon=(t.z-z)*S/(r+14);
            float block=horizon/sqrtf(1+horizon*horizon);
            cavity+=max(0.f,block);
            gradX-=dx*block;gradY+=dy*block;
        }
        float brightness=(.885f+.245f*v+.12f*z/rad)*(.96f-.065f*cavity)*(.978f+.184f*py);
        float sx=std::clamp(u*1.50f+px*.288f+gradX*.088f,-1.f,1.f);
        float sy=std::clamp(v*1.52f+py*.339f+gradY*.098f,-1.f,1.f);
        int key=y*Size+x;
        lum[key]=flat*brightness;
        ct+=count;sum+=lum[key]*count;
        packed[key]=pack({.0f,.5f+.5f*sx,.5f+.5f*sy},byte(powf(count/9,.78f)));
    }
    if(ct<1||sum<.001f)throw std::runtime_error("Empty canopy render");
    for(int k=0;k<Size*Size;k++){
        auto a=packed[k];
        packed[k]=a|byte(.486f*lum[k]*ct/sum);
    }
    // A narrow colour bleed prevents borders in magnification. The shader
    // divides the premultiplied colour by coverage after mip filtering.
    for(int k=0;k<Size*Size;k++){
        float coverage=(packed[k]>>24)*(1.f/255.f);
        result[k]=pack(unpack(packed[k])*coverage,packed[k]>>24);
    }
}
void atlas(std::filesystem::path build,std::filesystem::path data){
    load(build,true);
    vector<u32> tex(16*T*T),atlas(32*Size*Size);
    std::ifstream input(data/L"leaves.bin",std::ios::binary);
    if(!input.read((char*)tex.data(),tex.size()*4))throw std::runtime_error("Missing leaf maps");
    std::atomic<int> job=0;
    vector<std::thread> threads;
    for(int j=0;j<6;j++)threads.emplace_back([&](){
        for(int k;(k=job.fetch_add(1))<32;)render(k,tex.data()+k/2*T*T,atlas.data()+k*Size*Size);
    });
    for(auto &t:threads)t.join();
    std::ofstream output(data/L"forest.bin",std::ios::binary);
    std::ofstream sizes(build/L"canopy.widths",std::ios::binary);
    if(!sizes.write((char*)spans.data(),sizeof(spans))||!output.write((char*)atlas.data(),atlas.size()*4))
        throw std::runtime_error("Cannot write forest assets");
    printf("Baked %zu tree profiles at %dx%d\n",spans.size(),Size,Size);
}
}
int wmain(int argc,wchar_t** argv){
    if(argc!=3)return 1;
    try{valley::nursery::atlas(argv[1],argv[2]);return 0;}
    catch(const std::exception& e){fprintf(stderr,"%s\n",e.what());return 2;}
}

