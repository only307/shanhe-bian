#pragma once
#include "fieldwork.hpp"
namespace valley::pantry {
enum Product:u32{
    Cola,Ale,Barley,Tea,Soda,Coffee,Orange,Berry,Matcha,Milk,Tomato,Mandarin,
    Noodles,Curry,Pasta,Tuna,Jam,Yogurt,Ketchup,Mayo,Oil,Sauce,Soy,Vinegar,
    Rice,Grilled,Bun,Croissant,Melon,Loaf,Bakery,Chiller,Espresso,Grinder,Count
};
inline std::array<field::AssemblyData,Count> library;
inline void load(const std::filesystem::path& dir){field::readParts(library,dir/L"stock.src");}
inline Mat label(int slot,V tint=white){return Mat(tint,Stock,1,slot/255.f);}
inline V extent(u32 id){return library[id].extent;}
inline size_t count=0;
// Authored forms nearest the glass. Keep true UVs and smooth curved normals.
inline void put(Mesh& m,u32 id,V p,V face,float scale=1,V tint=white,float slope=0){
    V side=-face.right();
    V down=(face-Y*slope).unit(),up=(Y+face*slope).unit();
    auto toWorld=[&](V v){return side*v.x+up*v.y+down*v.z;};
    u32 start=(u32)m.verts.size();
    auto& obj=library[id];
    for(const auto& v:obj.v){
        float h=v.p.y/obj.extent.y;
        float ao=.724f+.276f*smooth(-.03f,.23f,h);
        m.vert(p+toWorld(v.p*scale),toWorld(v.n).unit(),label(int(v.rule),tint*v.c),v.uv,ao);
    }
    for(auto i:obj.idx)m.indices.push_back(i+start);
    count++;
}
// Short, solid proxy profiles farther back. Wrap the object's own captured
// packaging round a shaped neck or folded carton. No camera-facing surfaces.
inline void farProduct(Mesh& m,u32 id,V p,V face,float scale,V tint){
    V span=extent(id)*scale;
    V side=-face.right();
    Mat mat=label(80+id,tint);
    bool box=(id>=Coffee&&id<=Milk)||id==Curry||id==Pasta;
    bool neck=id==Tea||id==Soda||id==Ale||id==Barley||id==Oil||id==Soy||id==Vinegar||id==Sauce;
    int n=box?4:8;
    auto ring=[&](float height,float width,float deep){
        u32 offset=(u32)m.verts.size();
        for(int j=0;j<n;j++){
            float a=(j+.5f)*Tau/n;
            float sx=sinf(a),sz=cosf(a);
            if(box){sx=std::copysign(1.f,sx);sz=std::copysign(1.f,sz);}
            float x=sx*width,z=sz*deep;
            V pos=p+side*(.5f*span.x*x)+Y*(height*span.y)+face*(.5f*span.z*z);
            V norm=side*(box?.52f*sx:sx)+face*sz+Y*(height<.84f?.071f:neck?.45f:.13f);
            m.vert(pos,norm.unit(),mat,{.5f+.488f*x,.99f-height*.98f},.745f+.255f*smooth(0,.3f,height));
        }
        return offset;
    };
    auto stitch=[&](u32 a,u32 b){
        for(int i=0;i<n;i++){int j=(i+1)%n;m.id4(a+i,a+j,b+j,b+i);}
    };
    bool tapered=id==Noodles||id==Yogurt;
    u32 a=ring(0,tapered?.767f:1,tapered?.767f:1);
    if(neck||id==Milk||id==Matcha){
        u32 b=ring(.692f,1,1);stitch(a,b);a=b;
        if(neck){b=ring(.853f,.451f,.451f);stitch(a,b);a=b;}
    }
    u32 last=ring(1,neck?.44f:1,neck?.44f:id==Milk?.17f:1);
    stitch(a,last);
    for(int i=1;i<n-1;i++)m.id3(last,last+i,last+i+1);
    count++;
}
inline void tag(Mesh& m,u32 id,V p,V face,float w=.089f){
    u32 j=id%12;
    float u=(j%2)*.5f,v=(j/2)/6.f;
    m.panel(p,-face.right()*w,-Y*(w*.334f),face,label(int(id/12)),
            {u+.005f,v+.004f},{u+.495f,v+.162f});
}
}
