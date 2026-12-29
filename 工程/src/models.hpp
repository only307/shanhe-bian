#pragma once
#include "mesh.hpp"
#include <filesystem>
#include <fstream>
namespace valley::catalog {
enum Model : u32 {Palace, Hermitage, Sheep, Suffolk, Bay, Appaloosa, Bactrian, Yak, Yurt, Sampan,
            Pavilion, Courtyard, Hall, Junk, Commuter, Angler, Lobster, Steamer, Cutter, Hawk, Parasol, WalkerMan, WalkerWoman, Barrow,
            Herdsman, Chestnut, Sheepdog, Count};
struct Item{
    struct Pt {V pos,n; V2 uv;};
    V dimensions;
    vector<Pt> points;
    vector<u32> indices;
};
inline std::array<Item,Count> items;
inline void load(std::filesystem::path dir){
    std::ifstream in(dir/L"models.src",std::ios::binary);
    auto read=[&](void* p,size_t sz){
        if(!in.read((char*)p,sz))throw std::runtime_error("Cannot read models.src");
    };
    u32 size;read(&size,4);
    if(size!=Count)throw std::runtime_error("Model manifest mismatch");
    for(auto& m:items){
        u32 nv,ni;read(&nv,4);read(&ni,4);read(&m.dimensions,sizeof(V));
        if(!nv||nv>500000||!ni||ni%3||ni>2000000)throw std::runtime_error("Bad GLB dimensions");
        m.points.resize(nv);m.indices.resize(ni);
        read(m.points.data(),nv*32);read(m.indices.data(),ni*4);
        for(u32 i:m.indices)if(i>=nv)throw std::runtime_error("Bad GLB index");
    }
}
// base is the centre of the footprint. Model units are fitted to 'size'
// in metres. A zero dimension preserves the aspect of the specified axis.
inline void place(Mesh& m,Model id,V base,V face,V size,V tint=white,float openness=1){
    auto& item=items[id];
    V d=item.dimensions;
    float f=size.x>0?size.x/d.x:size.y>0?size.y/d.y:size.z/d.z;
    V scale={size.x>0?size.x/d.x:f,size.y>0?size.y/d.y:f,size.z>0?size.z/d.z:f};
    V right=Y.cross(face).unit(),up=face.cross(right).unit();
    auto transform=[&](V v){return right*v.x+up*v.y+face*v.z;};
    u32 first=(u32)m.verts.size();
    V reciprocal={1/scale.x,1/scale.y,1/scale.z};
    for(auto& v:item.points){
        float height=sat(v.pos.y/d.y);
        V p=base+transform(v.pos*scale);
        V n=transform(v.n*reciprocal).unit();
        float ao=(.55f+.45f*smooth(-.01f,.43f,height))*(.88f+.12f*n.y);
        ao=std::clamp(ao*openness,.15f,1.f);
        if(id>=Parasol){
            float code=(32*(id-Parasol)+roundf(height*31.f))/255.f;
            m.vert(p,n,Mat(tint,253,1,code),v.uv,ao);
        }else m.vert(p,n,Mat(tint,130+id,1,height),v.uv,ao);
    }
    for(auto k:item.indices)m.indices.push_back(first+k);
}
}

