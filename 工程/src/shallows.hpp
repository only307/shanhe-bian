#pragma once
#include "drift.hpp"
#include "land.hpp"
#include <filesystem>
#include <fstream>
namespace valley {
// Distance to the nearest dry bank, water depth, and local elevation.
// This deliberately follows the live height field, including the canals.
inline void shallows(const World& w,const std::filesystem::path& path){
    constexpr int n=2048;
    vector<float> range(n*n);
    vector<float> ground(n*n);
    for(int z=0;z<n;z++)for(int x=0;x<n;x++){
        int i=z*n+x;
        float y=w.height((x+.5f)*.5f-512,(z+.5f)*.5f-512);
        ground[i]=y;
        range[i]=y>=0?0.f:128.f;
    }
    for(int s : {1,-1}){
        for(int a=1;a<n-1;a++)for(int b=1;b<n-1;b++){
            int i=s==1?a*n+b:(n-1-a)*n+n-1-b;
            float axis=min(range[i-s],range[i-s*n])+.5f;
            float corner=min(range[i-s*n-1],range[i-s*n+1])+.70710678f;
            range[i]=min(range[i],min(axis,corner));
        }
    }
    vector<u32> data(n*n);
    for(int i=0;i<n*n;i++){
        float z=ground[i];
        float exposure=smooth(.2f,10,range[i]);
        // B stores the dry height in metres for the warm, low aerosol layer.
        float shore=std::max(0.f,z)/255.f;
        data[i]=pack({range[i]/85.f,-z/22.f,shore},byte(exposure));
    }
    std::ofstream out(path,std::ios::binary);
    if(!out.write((char*)data.data(),data.size()*4))throw std::runtime_error("Shoreline field failed");
}
}


namespace valley {
// A coarse acceleration grid. Water shading evaluates the distance to the
// actual hull analytically, so the grid spacing never quantizes a ripple.
inline void moorings(const Mesh& m,const std::filesystem::path& path){
    constexpr int n=512;
    vector<V4> data(n*n);
    vector<float> depth(n*n,1.e8f);
    for(const auto& h:m.hulls){
        float halfLength=h.halfAxis.len(),extent=halfLength*3+5;
        V axis=h.halfAxis/halfLength;
        auto cell=[](float coord){return max(0,min(n-1,int(coord*.5f+256)));};
        for(int j=cell(h.center.z-extent);j<=cell(h.center.z+extent);j++){
            for(int i=cell(h.center.x-extent);i<=cell(h.center.x+extent);i++){
                V q=V{float(2*i-511),0,float(2*j-511)}-h.center;
                float along=q.dot(axis),across=q.dot(axis.right());
                float d=sq(max(0.f,fabsf(along)-.81f*halfLength))+sq(across);
                int idx=j*n+i;
                if(d>=depth[idx]||d>sq(2*halfLength+2.34f))continue;
                depth[idx]=d;
                data[idx]={h.center.x,h.center.z,h.halfAxis.x,h.halfAxis.z};
            }
        }
    }
    std::ofstream out(path,std::ios::binary);
    if(!out.write((char*)data.data(),data.size()*sizeof(V4)))throw std::runtime_error("Moorings write failed");
    printf("Floating hulls: %zu\n",m.hulls.size());
}
}

namespace valley {
// A local sun horizon and the relief of the two faces of each dune. Start
// from the rendered surface. Restore short ridges lost to terrain decimation
// only at points that still lie on the unmixed field, away from foundations.
inline void desertLight(const World& w,const std::filesystem::path& path){
    constexpr int n=960;
    V f=dir(Oasis),r=f.right(),sun=sunDir();
    vector<u32> lut(n*n);
    vector<float> height(n*n);
    silk::DuneCaps ridges(w);
    for(int j=0;j<n;++j)for(int i=0;i<n;++i){
        float d=j+137.5f,s=i-479.5f;
        float ground=w.height(f*d+r*s),survey=w.duneHeight(d,s);
        float mixin=smooth(351,429,d)*smooth(775,685,d)*smooth(.345f,.256f,fabsf(s)/d);
        height[j*n+i]=ridges.top(d,s,mix(ground,survey,mixin*smooth(2.77f,.27f,fabsf(ground-survey))));
    }
    float u=sun.dot(r),v=sun.dot(f);
    World::rows([&](int j){
        if(j>=n)return;
        for(int i=0;i<n;++i){
            float d=j+137.5f,s=i-479.5f;
            if(fabsf(s)>d*.601f+64)continue;
            auto h=[&](float x,float y){
                float xx=std::clamp(i+x,0.f,n-1.001f),yy=std::clamp(j+y,0.f,n-1.001f);
                int a=int(xx),b=int(yy);xx-=a;yy-=b;
                auto q=height.data()+b*n+a;
                return mix(mix(q[0],q[1],xx),mix(q[n],q[n+1],xx),yy);
            };
            float ground=h(0,0),horizon=-1;
            for(float k=3.2f;k<341;k+=1.34f+.079f*k){
                if(i+u*k<1||j+v*k>=n-2)break;
                horizon=max(horizon,(h(u*k,v*k)-ground-.27f)/k);
            }
            float dr=(h(-1.62f,0)-h(1.62f,0))/3.24f;
            float df=(h(0,-1.62f)-h(0,1.62f))/3.24f;
            V normal=(Y+r*dr+f*df).unit();
            float exposure=normal.dot(sun),visibility=smooth(sun.y+.019f,sun.y-.017f,horizon);
            float broad=smooth(.63f,.118f,horizon);
            float relief=ground-.25f*(h(5,0)+h(-5,0)+h(0,5)+h(0,-5));
            lut[j*n+i]=pack({exposure*.5f+.5f,visibility,broad},byte(.49f+relief*.862f));
        }
    });
    std::ofstream out(path,std::ios::binary);
    if(!out.write((char*)lut.data(),lut.size()*4))throw std::runtime_error("Dune lighting write failed");
}
// A wind-aligned field computed once, from the actual mesh triangles.
// R elevation, G transport over a crest, B broad curvature, A dry exposure.
inline void sandfield(const World& w,const std::filesystem::path& path){
    constexpr int n=960;
    V wind={-.446f,0,-.895f};
    vector<u32> data(n*n);
    for(int j=0;j<n;j++)for(int i=0;i<n;i++){
        V q={i+.5f,0,j-661.5f};
        float distance=q.dot(dir(Oasis)),axis=q.dot(dir(Oasis).right());
        float area=smooth(94,175,distance)*smooth(958,769,distance)*
                   smooth(.38f*distance+59,.26f*distance+21,fabsf(axis));
        if(area<.001f)continue;
        float ground=w.height(q);
        auto sample=[&](float d){return w.height(q+wind*d);};
        float up=sample(-8),down=sample(8);
        float relief=ground-.5f*(sample(-22)+sample(22));
        float crest=smooth(-.62f,2.21f,ground-.5f*(up+down));
        float dry=area*smooth(6,26,ground)*smooth(.166f,.672f,crescent(distance,axis));
        float exposure=dry*smooth(-.74f,4.733f,relief);
        float plume=(.29f+.61f*crest+.33f*smooth(1,8,ground-down))*exposure;
        data[j*n+i]=pack({ground/261,plume,.5f+relief/26},byte(dry));
    }
    std::ofstream out(path,std::ios::binary);
    if(!out.write((char*)data.data(),data.size()*4))throw std::runtime_error("Sand transport write failed");
}
}
