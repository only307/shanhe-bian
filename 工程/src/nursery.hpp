#pragma once
#include "mesh.hpp"
#include <filesystem>
#include <fstream>
namespace valley::nursery {
struct SourceVertex { V p,n; V2 uv; V c; float id; };
static_assert(sizeof(SourceVertex)==48);
struct Part {vector<SourceVertex> v; vector<u32> f;};
struct Model{Part stem,leaves;};
inline std::array<Model,18> models;
inline std::array<float,32> spans{};
inline bool ready=false;
inline std::array<Model,6> sprays;
template<size_t N>
inline void readLibrary(std::array<Model,N>& data,const std::filesystem::path& path){
    std::ifstream in(path,std::ios::binary);
    auto read=[&](void* p,size_t size){
        if(size&&!in.read((char*)p,size))throw std::runtime_error("Rebuild nursery.src with tools/nursery.py");
    };
    u32 count;read(&count,4);
    if(count!=data.size())throw std::runtime_error("Bad model count");
    for(auto &m:data){
        u32 sizes[4];read(sizes,sizeof(sizes));
        int j=0;
        for(auto p:{&m.stem,&m.leaves}){
            if(sizes[j]>400000||sizes[j+1]>1400000||sizes[j+1]%3)throw std::runtime_error("Bad glTF counts");
            p->v.resize(sizes[j]);p->f.resize(sizes[j+1]);j+=2;
            read(p->v.data(),p->v.size()*sizeof(SourceVertex));read(p->f.data(),p->f.size()*4);
            for(u32 i:p->f)if(i>=p->v.size())throw std::runtime_error("Bad nursery index");
        }
    }
}
inline void load(std::filesystem::path folder,bool treeBake=false){
    readLibrary(models,folder/L"nursery.src");
    if(!treeBake){
        readLibrary(sprays,folder/L"branches.src");
        std::ifstream s(folder/L"canopy.widths",std::ios::binary);
        if(!s.read((char*)spans.data(),sizeof(spans)))throw std::runtime_error("Tree atlas not baked");
        ready=true;
    }
}
inline void grow(Mesh& m,int species,V base,float height,float angle,V tint=white,float girth=1,float lift=0){
    auto& plant=models[species];
    V f=dir(angle),side=f.right();
    auto vec=[&](V q){return side*q.x+Y*q.y+f*q.z;};
    for(auto part:{&plant.stem,&plant.leaves}){
        const bool leafy=(part==&plant.leaves);
        m.batch(leafy?Leaves:0);
        const u32 start=(u32)m.verts.size();
        for(auto& src:part->v){
            V p=src.p*V{girth,1,girth};
            p.y+=lift*smooth(0,.045f,p.y)*(1-p.y);
            V local=base+vec(p)*height;
            V n=vec(src.n).unit();
            float ao=.49f+.51f*smooth(-.04f,.8f,p.y);
            if(leafy){
                V outside=vec(V{p.x,(p.y-.52f)*.53f,p.z}).unit();
                n=(n*.29f+outside*.80f+Y*.33f).unit();
                m.vert(local,n,Mat(src.c*tint,u32(100+species),1,sat(p.y)),src.uv,ao);
            }else{
                m.vert(local,n,Mat(src.c*1.13f,Bark),src.uv,ao);
            }
        }
        for(auto j:part->f)m.indices.push_back(start+j);
    }
    m.batch();
}
// Tree profiles are expressed in a local tangent frame aimed at the ridge
// rather than facing the camera. They stay still through turns and reflections.
inline void crown(Mesh& m,int species,V p,float h,V color,float width,float yaw,int variant,
                  float lean=.0f,float slant=0){
    int layer=species*2+(variant&1);
    V n=dir(yaw),r=n.right(),up=(Y+r*lean+n*slant).unit();
    float stretch=h*width*spans[layer];
    m.card(p+up*(.466f*h),r*stretch,up*(1.039f*h),n,Mat(color,60+layer,1,1),.61f,1.f);
}
inline void van(Mesh& m,V p,V facing,bool ivory){
    auto& model=models[ivory?17:16];
    V right=facing.right();
    auto vec=[&](V v){return right*v.x+Y*v.y+facing*v.z;};
    m.batch(Vehicle);
    u32 base=(u32)m.verts.size();
    for(auto& v:model.stem.v){
        V local=vec(v.p);
        m.vert(p+local,vec(v.n),Mat(v.c,(u32)v.id,1,.81f),v.uv,.69f+.31f*smooth(-.04f,.70f,local.y));
    }
    m.vehicleIndices(model.stem.f,base);
    m.batch();
    // Reuse the generously sized original parking collision footprint.
    m.block(p.x-.972f,p.x+.972f,p.z-2.05f,p.z+2.05f);
}
}

