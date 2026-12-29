#pragma once
#include "mesh.hpp"
#include <filesystem>
#include <fstream>
namespace valley::wood {
struct Profile {float left,right,bottom,top,depth,sine;};
inline std::array<Profile,36> profiles;
inline void load(const std::filesystem::path& folder){
    std::ifstream input(folder/L"woodland.src",std::ios::binary);
    if(!input.read((char*)profiles.data(),sizeof(profiles)))throw std::runtime_error("Prepare the woodland atlas first");
}
// The final twelve profiles are pre-composited, preserving alpha and normals.
// The foothills still use all three depth intervals in grow().
inline void scrub(Mesh& m,int species,V p,float h,V color,float width,float yaw,int view,float lean=0){
    int id=3*species+view;
    const auto& f=profiles[id];
    V face=dir(yaw),side=face.right(),up=Y+side*lean;
    V centre=p+up*(.5f*(f.top+f.bottom)*h);
    Mat sample(color,176,1,float(108+id-9)/255.f);
    m.card(centre,side*(width*h*(f.right-f.left)),up*((f.top-f.bottom)*h),face,sample,.58f,1);
}
// Fixed world-space depth slices. Every branch belongs to exactly one slice.
// A player on the platform can look between the foreground and rear leaves
// without turning a card or switching any tree geometry to a different LOD.
inline void grow(Mesh& m,int species,V p,float h,V color,float width,float yaw,int view,float lean=0){
    int id=3*species+view;
    const auto& f=profiles[id];
    V face=dir(yaw),side=face.right();
    float s=f.sine,c=sqrtf(1-s*s);
    V up=(Y*(.68f/c+.32f*c)-face*(.32f*s)+side*lean);
    V n=face*c+Y*s;
    for(int k=0;k<3;k++){
        float offset=(k-1)*f.depth;
        V centre=p+(up*(.5f*(f.top+f.bottom)+offset*s)+face*offset)*h;
        Mat sample(color,176,1,float(3*id+k)/255.f);
        m.card(centre,side*(width*h*(f.right-f.left)),up*((f.top-f.bottom)*h),n,sample,.637f,1);
    }
}
}
