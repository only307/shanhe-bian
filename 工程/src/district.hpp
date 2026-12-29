#pragma once
#include "fieldwork.hpp"
namespace valley::district {
enum Part : u32 { Tank,Fans,Access,Drum,Yagi,FireEscape,Flight,Generator,HeatPump,Laundry,Cylinder,
    Square,Hood,Coach,Chochin,Sudare,Board,Cart,Milk,Storage,Motorbike,Count };
inline std::array<field::AssemblyData,Count> library;
inline void load(const std::filesystem::path& dir){field::readParts(library,dir/L"district.src");}
inline void set(Mesh& m,Part id,V p,V face,V size={},V tint=white){
    const auto& src=library[id];V d=src.extent;
    float k=size.x>0?size.x/d.x:size.y>0?size.y/d.y:size.z>0?size.z/d.z:1.f;
    V s={size.x>0?size.x/d.x:k,size.y>0?size.y/d.y:k,size.z>0?size.z/d.z:k};
    V inv={1/s.x,1/s.y,1/s.z};
    V x=Y.cross(face).unit(),y=face.cross(x).unit();
    auto local=[&](V v){return x*v.x+y*v.y+face*v.z;};
    u32 start=(u32)m.verts.size();
    for(auto& v:src.v){
        float h=v.p.y/d.y;
        float ao=.683f+.317f*smooth(-.07f,.24f,h);
        m.vert(p+local(v.p*s),local(v.n*inv).unit(),Mat(v.c*tint,(u32)v.material,1,v.rule/255.f),v.uv,ao);
    }
    for(auto j:src.idx)m.indices.push_back(j+start);
}
}
