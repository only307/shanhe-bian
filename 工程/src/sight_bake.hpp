#pragma once
#include "visibility.hpp"
#include "land.hpp"
#include <atomic>
#include <filesystem>
#include <fstream>
#include <thread>
namespace valley::sight {
// Min pyramid in the original, irregularly spaced terrain coordinates.
// An upper horizon may only be claimed if *every* terrain vertex affecting
// this angular interval lies above it. Interpolating cannot make a lower hill.
struct Bounds {
    static constexpr int N=World::N;
    vector<vector<float>> levels;
    const World& w;
    explicit Bounds(const World& world):w(world){
        levels.emplace_back(N*N);
        for(int i=0;i<N*N;i++)levels.front()[i]=world.map[i].h;
        for(int s=N;s>1;s=(s+1)/2){
            int t=(s+1)/2;
            vector<float> dst(t*t,1e5f);
            for(int z=0;z<s;z++)for(int x=0;x<s;x++){
                auto& h=dst[z/2*t+x/2];
                h=min(h,levels.back()[z*s+x]);
            }
            levels.push_back(std::move(dst));
        }
    }
    float minimum(float x0,float z0,float x1,float z1)const{
        if(x0<w.xx.front()||z0<w.xx.front()||x1>w.xx.back()||z1>w.xx.back())return -1e4f;
        int i0=int(World::index(x0)),i1=int(World::index(x1))+1;
        int j0=int(World::index(z0)),j1=int(World::index(z1))+1;
        int k=0,s=N;
        while(max(i1-i0,j1-j0)>6){
            ++k;i0/=2;i1/=2;j0/=2;j1/=2;s=(s+1)/2;
        }
        auto& field=levels[k];
        float h=1e4f;
        for(int j=j0;j<=j1;j++)for(int i=i0;i<=i1;i++)h=min(h,field[j*s+i]);
        return h;
    }
};
inline vector<Cell> cells(){
    vector<Cell> result;
    auto row=[&](float a,float b,float x0,float x1,int n){
        for(int j=0;j<n;j++){
            Cell cell{};
            cell.lo={mix(x0,x1,float(j)/n)-.04f,deckY(a)+1.49f,a-.043f};
            cell.hi={mix(x0,x1,float(j+1)/n)+.04f,deckY(b)+1.937f,b+.043f};
            result.push_back(std::move(cell));
        }
    };
    for(float t=-258;t< -168;t+=5)row(t,t+5,-11.28f,3.53f,4);
    for(float t=-168;t< -4;t+=4){
        bool wide=t>=-104&&t<=-80;
        float ext=wide?6.4f:t< -156?4.2f:2.61f;
        row(t,t+4,-ext,ext,wide?4:2);
    }
    row(-4,-1,-2.68f,2.68f,2);
    row(-1,1.04f,-2.68f,2.68f,2);
    row(1.04f,2.65f,-2.68f,2.68f,2);
    return result;
}
struct Wedge {V2 lower,upper;};
inline Wedge sector(int i){
    V v=dir((i+.5f)*(360.f/Bearings));
    constexpr float radius=Pi/Bearings+.0002f;
    return {v.xz()-V2{radius,radius},v.xz()+V2{radius,radius}};
}
inline void buildCell(Cell& c,const Bounds& bounds,const Mesh& m,const vector<float>& radii){
    const int steps=(int)radii.size();
    vector<float> skyline(steps*Bearings,-1e4f);
    for(int a=0;a<Bearings;a++){
        Wedge w=sector(a);
        auto& water=c.arcs[a];
        water={32000,0};
        float horizon=-1e4f;
        for(int j=1;j<steps;j++){
            float s=radii[j-1],e=radii[j];
            float x0=c.lo.x+min(s*w.lower.x,e*w.lower.x)-.03f;
            float z0=c.lo.z+min(s*w.lower.y,e*w.lower.y)-.03f;
            float x1=c.hi.x+max(s*w.upper.x,e*w.upper.x)+.03f;
            float z1=c.hi.z+max(s*w.upper.y,e*w.upper.y)+.03f;
            float level=bounds.minimum(x0,z0,x1,z1)-.041f;
            // Any receiver on the water plane in this band must be above
            // the previously certified horizon. The radius is horizontal.
            if(level<=0&&-c.lo.y/e>=horizon-.0004f){
                water.nearWater=min(water.nearWater,s);
                water.farWater=max(water.farWater,e);
            }
            // Keep the occluder inside the renderer's distance budget.
            // The two ends of each radial strip cover all eye positions.
            float reach=c.lo.y>42?4840.f:408.f;
            if(e<reach&&level>-100){
                float slope=(level-c.hi.y)/e;
                horizon=max(horizon,slope);
            }
            skyline[j*Bearings+a]=horizon;
        }
    }
    c.open.assign((m.batches.size()+7)/8,0);
    V centre=(c.lo+c.hi)*.5f,extent=(c.hi-c.lo)*.5f;
    for(size_t i=0;i<m.batches.size();i++){
        const auto& batch=m.batches[i];
        V2 delta=(batch.center-centre).xz();
        // The Minkowski sum includes moving leaves, pennants, vehicle
        // envelopes and lights, as well as the whole camera volume.
        float r=delta.len(),cover=(extent+batch.half).xz().len()+.92f;
        float nearR=r-cover;
        bool visible=nearR<9||batch.flags&(Glow|Flying|Falling|Traffic);
        if(!visible){
            float h=batch.center.y+batch.half.y+.55f-c.lo.y;
            float slope=h/(h>=0?nearR:r+cover);
            int step=int(std::lower_bound(radii.begin(),radii.end(),nearR-1.f)-radii.begin())-1;
            int heading=int(floorf(atan2f(delta.x,delta.y)*Bearings/Tau));
            int sweep=int(ceilf(asinf(min(1.f,cover/r))*Bearings/Tau))+1;
            for(int k=heading-sweep;k<=heading+sweep;k++){
                if(skyline[step*Bearings+((k+Bearings)%Bearings)]<slope+.0015f){
                    visible=true;break;
                }
            }
        }
        if(visible)c.open[i/8]|=u8(1u<<(i%8));
    }
}

inline void bake(const World& w,const Mesh& m,const std::filesystem::path& out){
    Bounds bounds(w);
    auto result=cells();
    vector<float> radii{0,.12f};
    while(radii.back()<13000)radii.push_back(radii.back()+max(.73f,.046f*radii.back()));
    std::atomic<size_t> next=0;
    vector<std::thread> workers;
    for(int i=0;i<10;++i)workers.emplace_back([&](){
        for(size_t j=next++;j<result.size();j=next++)buildCell(result[j],bounds,m,radii);
    });
    for(auto& w:workers)w.join();
    std::ofstream target(out,std::ios::binary);
    auto put=[&](const void* p,size_t size){target.write((const char*)p,size);};
    Header h{Version,(u32)result.size(),(u32)m.batches.size(),Bearings};
    put(&h,sizeof(h));
    for(auto& cell:result){
        put(&cell.lo,sizeof(V));put(&cell.hi,sizeof(V));
        put(cell.arcs.data(),sizeof(cell.arcs));put(cell.open.data(),cell.open.size());
    }
    if(!target)throw std::runtime_error("Visibility write failed");
    printf("Sight intervals: %zu cells, %d bearings, %zu steps\n",result.size(),Bearings,radii.size());
}
}
