#pragma once
#include "city.hpp"
#include <filesystem>
#include <fstream>
// Polyfork, Contemporary Shanghai, free mesh editions under CC BY 4.0.
// Per-asset URLs and modifications are in raw/data/waitan/NOTICE.txt.
namespace valley::waitan {
enum Part {Customs,Deco,Bank,Globes,Stores,Villa,Gateway,Cruise,Corner,Shikumen,Flats,Count};
struct Point {V position,normal,tone;V2 uv;float material,token;};
struct Model {V size;vector<Point> points;vector<u32> indices;};
static_assert(sizeof(Point)==52);
inline std::array<Model,Count> kit;
inline void load(const std::filesystem::path& build){
    std::ifstream stream(build/L"waitan.src",std::ios::binary);
    auto get=[&](void* dst,size_t n){
        if(!stream.read((char*)dst,n))throw std::runtime_error("Riverfront source read failed");
    };
    const char* keys[]={"Customs","Deco","Bank","Globes","Stores","Villa","Gateway","Cruise","Corner","Shikumen","Flats"};
    u32 n=0;get(&n,4);
    if(n!=Count)throw std::runtime_error("Unexpected riverfront kit");
    for(u32 k=0;k<n;k++){
        auto& model=kit[k];u32 nv,ni;char name[13]={};
        get(name,12);get(&nv,4);get(&ni,4);get(&model.size,12);
        if(strcmp(name,keys[k])||nv>200000||ni>600000||ni%3)throw std::runtime_error("Bad Bund asset");
        model.points.resize(nv);model.indices.resize(ni);
        get(model.points.data(),nv*sizeof(Point));get(model.indices.data(),ni*4);
        for(auto i:model.indices)if(i>=nv)throw std::runtime_error("Bad Bund index");
    }
}
inline void attach(Mesh& m,Part part,V origin,V f,V target,V tint,float flood){
    auto& model=kit[part];
    V sc={target.x/model.size.x,target.y/model.size.y,target.z/model.size.z};
    auto orient=[&](V p){return f.right()*p.x+Y*p.y-f*p.z;};
    u32 start=(u32)m.verts.size();
    float seed=fract((origin.x+origin.z*1.734f)*.0276f);
    for(auto& v:model.points){
        auto& n=v.normal;
        V normal=orient(V{n.x/sc.x,n.y/sc.y,n.z/sc.z}).unit();
        u32 mat=(u32)v.material;
        V c=v.tone*tint;
        float k=mat==242?fract(v.token+seed):flood;
        V2 uv=v.uv;
        if(mat==242)c=part==Cruise?rgb(0x466472):mix(v.tone,rgb(0x42556e),.63f);
        if(mat==240||mat==241||mat==243||mat==244){
            if(normal.y>.66f){
                c=c*.814f;
                if(part==Gateway||part==Shikumen)c=c*V{.856f,.914f,1.f};
            }
        }
        m.vert(origin+orient(v.position*sc),normal,Mat(c,mat,1,k),uv,.982f);
    }
    for(size_t k=0;k<model.indices.size();k+=3)
        m.id3(start+model.indices[k],start+model.indices[k+2],start+model.indices[k+1]);
}

#include "promenade.inl"
inline void riverside(Mesh& m,const World& w){
    promenade(m,w);
    V f=dir(City),s=f.right();
    auto q=[&](float u,float d,float y=0){return s*u+f*d+Y*y;};
    struct Footprint {float u,d,w,l;};
    vector<Footprint> placed;
    auto house=[&](Part part,float u,float d,V size,u32 tone,float flood){
        V p=q(u,d);
        for(auto& pad:placed)
            if(fabsf(pad.u-u)<.5f*(pad.w+size.x)+.66f&&fabsf(pad.d-d)<.5f*(pad.l+size.z)+.66f)
                throw std::runtime_error("Riverfront foundations intersect");
        if(!w.plinth(m,p,f,size.x,size.z,4.86f,.74f))throw std::runtime_error("Riverfront placement off bank");
        placed.push_back({u,d,size.x,size.z});
        attach(m,part,p,f,size,rgb(tone),flood);
        for(float a:{-.345f,.345f}){
            m.warm(p-f*(size.z*.51f)+s*(a*size.x)+Y*2.87f,flood*3.33f,9.11f);
            if(flood>.77f)m.warm(p-f*(size.z*.502f)+s*(a*size.x)+Y*size.y*.44f,2.571f,10.76f);
        }
        // The lanterns belong to the promenade. Keep the masonry and clock
        // legible in silhouette without outlining the whole skyline in light.
        if(part==Customs){
            for(float a:{-.424f,-.213f,.213f,.424f})
                m.warm(p-f*(size.z*.46f)+s*(size.x*a)+Y*7.94f,3.74f,8.16f);
            m.warm(p-f*(size.z*.39f)+Y*size.y*.655f,2.08f,7.13f);
        }
    };
    m.batch(Downtown);
    house(Gateway,-135,421,{17.6f,12.1f,16.22f},0xffe8db,.341f);
    house(Deco,-112.9f,422,{20.5f,29.73f,20.6f},0xf0e4d4,.546f);
    house(Villa,-89,419,{15.2f,12.14f,15.6f},0xf5e6df,.39f);
    house(Flats,-130,452,{24.2f,19.78f,16.73f},0xefe4d9,.24f);
    house(Corner,-105,453,{18.3f,21.57f,16.8f},0xe8d3bb,.38f);
    house(Stores,-87.32f,451,{14.6f,24.64f,16.71f},0xe5d7d6,.29f);
    m.batch(Downtown);
    house(Shikumen,-55.2f,416.5f,{19.8f,11.36f,12.4f},0xffe0cb,.471f);
    house(Gateway,-36.3f,417.5f,{15.76f,13.4f,14.71f},0xfff4e3,.628f);
    house(Corner,-15.4f,419,{20.56f,19.69f,21.73f},0xf5eadd,.543f);
    house(Shikumen,-55.73f,431,{18.53f,10.67f,10.8f},0xe1d0c4,.181f);
    house(Globes,-35,455,{53.21f,22.31f,20.4f},0xf6efe4,.668f);
    m.batch(Downtown);
    house(Customs,29.13f,420.84f,{38.14f,45.97f,22.64f},0xfff4e1,.981f);
    house(Bank,60.7f,420.9f,{20.34f,31.42f,18.54f},0xe6d9c7,.874f);
    house(Stores,18.8f,450.84f,{17.3f,19.73f,15.81f},0xf1dcc1,.411f);
    house(Deco,43.1f,452.8f,{21.6f,34.75f,17.52f},0xb2bccc,.445f);
    house(Villa,64.1f,452,{15.54f,13.63f,15.82f},0xf3e2cb,.383f);
    house(Gateway,93.1f,444.8f,{14.84f,12.84f,14.66f},0xf6f0e3,.383f);
    house(Shikumen,96.5f,460.1f,{17.98f,10.97f,9.5f},0xe8e0d9,.356f);
    m.batch();
    // Free water, well beyond the bridge pylons. Verify hull clearance
    // against the terrain throughout the waterline footprint.
    V bearing=f*.864f+s*.5034878f;
    V boat=q(120.36f,391.67f,-.963f);
    for(int x=-8;x<=8;x++)for(int z=-2;z<=2;z++){
        if(w.height(boat+bearing*(1.875f*x)+bearing.right()*(2.f*z))> -1.24f)
            throw std::runtime_error("Huangpu cruiser bank clearance");
    }
    size_t start=m.verts.size();
    attach(m,Cruise,boat,-bearing.right(),{28.97f,8.03f,7.45f},rgb(0xefe5d5),.443f);
    for(float j:{-1.f,1.f}){
        V offset=bearing.right()*(3.682f*j);
        V a=boat-bearing*11.5f+Y*2.87f+offset;
        m.tube(a,a+bearing*20,.071f,lamp(0xffbb81,1.17f),5,false);
    }
    m.floating(start,boat.top(.06f),bearing,14.78f);
    m.batch();
    printf("Waitan: %zu foundations and the Huangpu cruiser\n",placed.size());
}
}
