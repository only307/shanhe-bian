// Build-only bridge for glTF primitive reduction and locality optimisation.
// The Python side supplies packed float32 xyz, normal xyz and texcoords uv.
#include "../third_party/meshoptimizer/meshoptimizer.h"
extern "C" __declspec(dllexport) unsigned reducePrimitive(float* v,unsigned nv,
            const unsigned* in,unsigned count,unsigned* out,unsigned target){
    float weights[]={.018f,.018f,.018f,.045f,.045f};
    unsigned size=count;
    if(target>=count){
        meshopt_optimizeVertexCache(out,in,count,nv);
        return size;
    }
    size=(unsigned)meshopt_simplifyWithAttributes(out,in,count,v,nv,8*sizeof(float),v+3,
        8*sizeof(float),weights,5,nullptr,target,.085f,0,nullptr);
    meshopt_optimizeVertexCache(out,out,size,nv);
    return size;
}



// Bodies that bend after baking cannot tolerate long slivers between seams.
// Prefer similarly sized triangles and preserve the normals and UV islands.
extern "C" __declspec(dllexport) unsigned reduceArticulated(float* v,unsigned nv,
             const unsigned* in,unsigned count,unsigned* out,unsigned target){
    const float weights[]={.093f,.093f,.093f,.138f,.138f};
    unsigned n=(unsigned)meshopt_simplifyWithAttributes(out,in,count,v,nv,8*sizeof(float),v+3,
        8*sizeof(float),weights,5,nullptr,target,.059f,meshopt_SimplifyRegularize,nullptr);
    meshopt_optimizeVertexCache(out,out,n,nv);
    return n;
}

// Offline, orthographic capture of weathered relief and source UVs in the
// coordinate system of a nearly vertical cliff. Positive Z faces the viewer.
#include <algorithm>
#include <cmath>
namespace relief {
struct Point {float x,y,z,u,v;};
struct Texel {float u,v,z;};
}
extern "C" __declspec(dllexport) int reliefCapture(const relief::Point* v,unsigned nv,
            const unsigned* in,unsigned count,relief::Texel* out,int w,int h){
    if(count%3||!nv||!w||!h)return 0;
    for(unsigned i=0;i<count;i+=3){
        if(std::max({in[i],in[i+1],in[i+2]})>=nv)return 0;
        auto a=v[in[i]],b=v[in[i+1]],c=v[in[i+2]];
        float ux=b.x-a.x,uy=b.y-a.y,vx=c.x-a.x,vy=c.y-a.y;
        float area=ux*vy-uy*vx;
        if(std::abs(area)<.00001f)continue;
        int x0=std::max(0,int(std::ceil(std::min({a.x,b.x,c.x}))));
        int y0=std::max(0,int(std::ceil(std::min({a.y,b.y,c.y}))));
        int x1=std::min(w-1,int(std::floor(std::max({a.x,b.x,c.x}))));
        int y1=std::min(h-1,int(std::floor(std::max({a.y,b.y,c.y}))));
        for(int y=y0;y<=y1;y++){
            float dy=y-a.y;
            for(int x=x0;x<=x1;x++){
                float dx=x-a.x;
                float q=(dx*vy-dy*vx)/area,r=(dy*ux-dx*uy)/area;
                float s=1-q-r;
                if(q<-.00001f||r<-.00001f||s<-.00001f)continue;
                float z=s*a.z+q*b.z+r*c.z;
                auto& t=out[x+y*w];
                if(z>t.z)t={s*a.u+q*b.u+r*c.u,s*a.v+q*b.v+r*c.v,z};
            }
        }
    }
    return 1;
}
