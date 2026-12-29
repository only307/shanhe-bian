#pragma once
#include "core.hpp"
namespace valley::detail {
// Error is expressed in world metres. These records point into one index
// buffer. No alternate vertex positions or normals are loaded at run time.
constexpr float Limits[]={.0075f,.0165f,.037f,.083f,.188f,.421f};
constexpr int N=sizeof(Limits)/sizeof(Limits[0]);
constexpr u32 Version=0x414c5403;
struct File {u32 version,vertices,base,count,batches,levels;};
struct Span {u32 first,count;};
using Choices=std::array<Span,N>;

// Bounds are shared with the terrain-only occlusion pass in crest_bake.hpp.
constexpr u32 PeakVersion=0x57545301;
struct Lookout{
    static constexpr float left=-2.81f,right=2.81f,nearZ=-11.f,farZ=2.81f,bottom=53.f,top=59.34f;
    static bool inside(V e){
        return e.x>=left&&e.x<=right&&e.z>=nearZ&&e.z<=farZ&&e.y>=bottom&&e.y<=top;
    }
};
// A lake uses the virtual camera below y=0. Unlike the real eye it may be
// underground. A high point alone does not prove occultation: the water clip
// plane can remove a silhouette entirely. Certify a crossing with TWO bounds.
constexpr u32 LakeVersion=0x4b4c5801;
struct LakeSeat{
    static constexpr float radius=2.84f,bottom=58.85f,top=59.42f;
    static bool inside(V e){
        return fabsf(e.x)<=radius&&fabsf(e.z)<=radius&&e.y>=bottom&&e.y<=top;
    }
};
// Each secondary range is a contiguous part of the existing index buffer.
constexpr u32 PortionVersion=0x50303001;
constexpr u32 PortionIndices=128*3;
struct Portion {V center,extent;};
struct PortionInfo {u32 version,indices,stride,records;};
using Peak=std::array<Span,N+1>;
struct PeakFile {u32 version,base,batches,count;};
struct Screen {
    float scaled[N]{};
    Screen(float tangent,int height,bool mirror){
        float factor=height*.5f/((mirror?.795f:.22f)*tangent);
        for(int k=0;k<N;k++)scaled[k]=sq(max(mirror?8.f:32.f,factor*Limits[k]));
    }
    int select(float distance2)const{
        for(int k=N-1;k>=0;k--)if(distance2>=scaled[k])return k;
        return -1;
    }
};
}

