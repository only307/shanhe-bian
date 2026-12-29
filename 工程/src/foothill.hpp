#pragma once
#include "land.hpp"
#include <fstream>
#include <filesystem>
namespace valley::silk {
// A single lighting solution for surface intersections. Rasterize the real
// triangle heights of the valley, the dune inserts and the remote Mingsha
// survey into a common local frame. The transition goes to zero well before
// the planted riverbanks and between mountain ranges.
inline void foothill(const Mesh& scene,const std::filesystem::path& path){
    constexpr int N=1280;constexpr float X0=294,Z0=-845;
    vector<float> other(N*N,-9999),sand(N*N,-9999),crest(N*N);
    for(auto& b:scene.batches)if((b.flags&(Terrain|Survey))!=0){
        if(b.center.x+b.half.x<X0||b.center.z+b.half.z<Z0||b.center.z-b.half.z>Z0+N)continue;
        int mat=int(scene.verts[scene.indices[b.start]].normKind>>24);
        if(mat!=Ground&&mat!=54&&mat!=53&&mat!=55)continue;
        auto& depth=mat==54?sand:other;
        for(u32 k=b.start;k<b.start+b.count;k+=3){
            V a=scene.verts[scene.indices[k]].pos-V{X0+.5f,0,Z0+.5f};
            V v=scene.verts[scene.indices[k+1]].pos-V{X0+.5f,0,Z0+.5f};
            V t=scene.verts[scene.indices[k+2]].pos-V{X0+.5f,0,Z0+.5f};
            int x0=max(0,int(min(a.x,min(v.x,t.x)))),x1=min(N-1,int(max(a.x,max(v.x,t.x))));
            int y0=max(0,int(min(a.z,min(v.z,t.z)))),y1=min(N-1,int(max(a.z,max(v.z,t.z))));
            if(x1<x0||y1<y0)continue;
            v-=a;t-=a;
            float den=v.x*t.z-v.z*t.x;
            if(fabsf(den)<1.e-8f)continue;
            for(int j=y0;j<=y1;j++)for(int i=x0;i<=x1;i++){
                float u=((i-a.x)*t.z-(j-a.z)*t.x)/den;
                float q=((j-a.z)*v.x-(i-a.x)*v.z)/den;
                if(min(u,q)<-.00007f||u+q>1.00007f)continue;
                int idx=j*N+i;
                depth[idx]=max(depth[idx],a.y+v.y*u+t.y*q);
            }
        }
    }
    auto blend=[](float a,float b){
        return max(a,b)+sq(max(12.f-fabsf(a-b),0.f))/48;
    };
    for(int i=0;i<N*N;i++)crest[i]=blend(sand[i],other[i]);
    vector<u32> lut(N*N);
    auto sun=sunDir();
    for(int y=20;y<N-20;++y)for(int x=20;x<N-20;x++){
        int i=y*N+x;
        float edge=smooth(20,110,float(min(min(x,N-x),min(y,N-y))));
        float presence=smooth(23,1.2f,fabsf(other[i]-sand[i]))*smooth(3,17,crest[i])*edge;
        if(presence<=0)continue;
        auto longSlope=[&](int k){
            return V{crest[i-k]-crest[i+k],2.f*k,crest[i-N*k]-crest[i+N*k]}.unit();
        };
        V n=(longSlope(3)+longSlope(8)*.72f+longSlope(14)*.26f).unit();
        float side=n.dot(sun);
        float curve=crest[i]-.25f*(crest[i-11]+crest[i+11]+crest[i-11*N]+crest[i+11*N]);
        lut[i]=pack({presence,side*.5f+.5f,.5f+.5f*tanhf(curve*.304f)},byte(crest[i]/360));
    }
    std::ofstream out(path,std::ios::binary);
    if(!out.write((char*)lut.data(),lut.size()*4))throw std::runtime_error("Foothill transitions write failed");
}
}
