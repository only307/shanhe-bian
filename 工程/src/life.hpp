#pragma once
#include "mesh.hpp"
#include "models.hpp"
namespace valley::life {
#include "gull.inl"
inline void flight(Mesh& m,V base,int count,float phase,float scale,Rng& g){
    m.batch(NoCast|Flying);
    for(int i=0;i<count;i++){
        float side=i%2?-1.f:1.f,r=float((i+1)/2);
        V p=base+V{side*r*2.85f,g.r(-1.31f,1.42f),r*1.35f*side};
        gull(m,p,min(1.30f,scale)*g.r(1.08f,1.51f),phase-r/255.f,g.r(),g.coin(.18f));
    }
    m.batch();
}
inline void leaf(Mesh& m,V p,V f,float size,Mat col,bool drift){
    size_t start=m.verts.size();
    V s=f.right(),root=p-f*(size*.47f),mid=p.up(size*.081f),tip=p+f*(size*.53f);
    for(float k:{1.f,-1.f}){
        V edge=p+s*(k*size*.214f);
        m.tri(root,mid,edge,col,Y);
        m.tri(mid,tip,edge,col*.82f,Y);
        m.tri(root,edge,tip,col*.80f,-Y);
    }
    if(drift)for(size_t i=start;i<m.verts.size();i++)m.verts[i].tex=(m.verts[i].pos-p).xz();
}
inline void create(Mesh& m){
    // One aerial silhouette above the gorge. The shader rotates both
    // wing joints before banking the entire bird around the flight path.
    m.batch(NoCast|Flying|Soaring);
    catalog::place(m,catalog::Hawk,V{-39.f,80.721f,89.f},Z,V{1.91f,0,0},rgb(0xf5f1df),1.18f);
    m.batch();
    Rng g(18376);
    flight(m,{39,13.6f,-231},5,.128f,1.02f,g);
    flight(m,{49,28.33f,-139},3,.743f,1.16f,g);
    flight(m,{-95,69,88},7,.392f,1.62f,g);
    flight(m,{54,63,121},3,.266f,1.61f,g);
    flight(m,{-143,39,-54},5,.912f,1.67f,g);
    flight(m,{109,51,-48},4,.581f,1.43f,g);
    for(float z:{-235.678f,-196.06f,-252.533f}){
        auto shade=[&](){return mix(rgb(0x745037),rgb(0xd49d3f),g.r());};
        m.batch(NoCast|Unreflected);
        for(int j=0;j<50;j++){
            float x=g.r(-1.29f,2.49f),a=z+g.r(-3.82f,3.12f);
            if(x>1.634f&&fabsf(a-z)<1.88f)continue;
            float h=fabsf(x+.769f)<.189f?.036f:.006f;
            leaf(m,{x,Harbour+h,a},dir(g.r(0,360)),g.r(.054f,.123f),Mat(shade()),false);
        }
        m.batch(NoCast|Unreflected|Falling);
        for(int j=0;j<9;j++){
            leaf(m,{g.r(1.23f,2.42f),Harbour+.071f,z+g.r(-1.43f,1.13f)},dir(g.r(0,360)),
                g.r(.076f,.126f),Mat(shade(),Fallen,1,g.r()),true);
        }
    }
    m.batch();
}
}
