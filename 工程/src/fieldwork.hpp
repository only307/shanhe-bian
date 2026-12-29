#pragma once
#include "mesh.hpp"
#include <filesystem>
#include <fstream>
namespace valley::field {
enum Assembly:u32 {Pearl, Cargo, Bike, ChildBike, Scooter, PotsA, PotsB, Tray, Dogwood, Ginkgo, TimberLamp, FloorLamp,
    Moss0,Moss1,Moss2,Stone0,Stone1,Stone2,Rock0,Rock1,Rock2,Dry0,Dry1,Sward0,Sward1,Sward2,Sward3,Sward4,Sward5,
    Buttercups, Rush,DuneGrass,Plumes,Cattail,
    Thorn,Scrub,Sorrel,Gazania,Ursinia,Blue,Transit,Apple,Lime,PearA,PearB,PearC,Lifering,TireFender,Marker,NetMan,Hurricane,Pannier,KitRoll,Count};
struct Point {V p,n;V2 uv;V c;float material,rule;};
static_assert(sizeof(Point)==52);
struct AssemblyData {V extent; vector<Point> v;vector<u32> idx;};
inline std::array<AssemblyData,Count> library;
template<size_t N>
inline void readParts(std::array<AssemblyData,N>& library,const std::filesystem::path& path){
    std::ifstream in(path,std::ios::binary);
    auto require=[&](bool b){if(!b)throw std::runtime_error("Invalid or old prop file: "+path.filename().string());};
    auto read=[&](void* p,size_t n){require(bool(in.read((char*)p,n)));};
    u32 n;read(&n,4);require(n==library.size());
    for(auto& m:library){
        u32 nv,ni;read(&nv,4);read(&ni,4);read(&m.extent,12);
        require(nv&&nv<500000&&ni&&ni<2000000&&!(ni%3));
        m.v.resize(nv);m.idx.resize(ni);
        read(m.v.data(),nv*sizeof(Point));read(m.idx.data(),ni*4);
        for(auto i:m.idx)require(i<nv);
    }
}
inline void load(const std::filesystem::path& folder){readParts(library,folder/L"fieldwork.src");}
inline V fit(u32 id,V size){
    V d=library[id].extent;
    float f=size.x>0?size.x/d.x:size.y>0?size.y/d.y:size.z>0?size.z/d.z:1;
    return {size.x>0?size.x/d.x:f,size.y>0?size.y/d.y:f,size.z>0?size.z/d.z:f};
}
inline void put(Mesh& m,u32 id,V center,V face=Z,V size={},V tint=white,V up=Y){
    auto& mdl=library[id];
    V scale=fit(id,size),inv={1/scale.x,1/scale.y,1/scale.z};
    V side=up.cross(face).unit(),front=side.cross(up).unit();
    auto local=[&](V q){return side*q.x+up*q.y+front*q.z;};
    bool tree=id==Dogwood||id==Ginkgo;
    u32 base=(u32)m.verts.size();
    for(const auto& v:mdl.v){
        float height=sat(v.p.y/mdl.extent.y);
        V p=center+local(v.p*scale);
        V n=local(v.n*inv).unit();
        V col=v.c*tint;
        u32 kind=u32(v.material);
        float ao=.632f+.368f*smooth(-.048f,.407f,height);
        float param=v.rule*.1f;
        if(kind>=170&&kind<198){
            V canopy=V{p.x-center.x,(height-.51f)*.51f,p.z-center.z}.unit();
            n=tree?(n*.36f+canopy*.68f+Y*.59f).unit():(n*.47f+up).unit();
            ao=.69f+.31f*smooth(.05f,.91f,height);
            param=height;
        }else if(id<=Scooter){
            if(kind==Glass||kind==Metal||id==Pearl&&kind!=Car)col=v.c;
            ao=.752f+.248f*smooth(-.01f,.24f,height);
        }else if(id>=Moss0&&id<=Rock2)ao=.56f+.44f*smooth(.071f,.79f,height);
        m.vert(p,n,Mat(col,kind,1,param),v.uv,ao);
    }
    if(id==Cargo)m.vehicleIndices(mdl.idx,base);
    else for(auto i:mdl.idx)m.indices.push_back(i+base);
}
// Width measured along the long axis. Partially bury each scanned object.
// Fit its base to the local triangle plane, never the mean terrain altitude.
inline void rock(Mesh& m,Rng& g,V p,V ground,float w,int group,V color){
    u32 id=Moss0+3*group+g.i(0,2);
    V up=(ground+Y*.41f).unit();
    float ratio=library[id].extent.y/library[id].extent.x;
    float h=w*ratio*g.r(.56f,1.074f);
    put(m,id,p-up*(h*g.r(.24f,.53f)),dir(g.r(0,360)),V{w,h,0},color,up);
}
}
