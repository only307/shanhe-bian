#pragma once
#include "mesh.hpp"
#include <fstream>
#include <filesystem>
namespace valley {
// Five volumes in four channels. The two western areas are stacked along Y. Lanterns in the
// street have a separate, colour-resolved original volume. Hardware
// interpolation of square-root encoding softens very small sources.
inline void lanternLight(const Mesh& m,const std::filesystem::path& path){
    struct Area {V lower,span;int offset=0,rows=VY;} regions[]={
        {{-440,-3,-269},{378,80.f*51/VY,329},0,51},
        {{123,-3,-223},{236,77,227}},{{-85,-3,152},{219,93,216}},
        {{-590,-4,-988},{1086,289,804}},
        {{-430,-3,51},{346,23,211},53,23}
    };
    size_t count=VX*VY*VZ;
    vector<u32> grid(count);
    for(int k=0;k<5;k++){
        auto& a=regions[k];
        V s={VX/a.span.x,a.rows/a.span.y,VZ/a.span.z};
        vector<float> layer(count);
        for(auto& l:m.wicks){
            V c=(l.p-a.lower)*s-white*.5f,r=s*l.radius;
            if(c.x+r.x<0||c.y+r.y<0||c.z+r.z<0||c.x-r.x>=VX||c.y-r.y>=a.rows||c.z-r.z>=VZ)continue;
            for(int z=max(0,int(c.z-r.z));z<=min(VZ-1,int(c.z+r.z+1));z++)
            for(int y=max(0,int(c.y-r.y));y<=min(a.rows-1,int(c.y+r.y+1));y++)
            for(int x=max(0,int(c.x-r.x));x<=min(VX-1,int(c.x+r.x+1));x++){
                float d=sq((x-c.x)/r.x)+sq((y-c.y)/r.y)+sq((z-c.z)/r.z);
                if(d<1)layer[x+VX*(y+a.offset+z*VY)]+=l.intensity*sq(1-d)/(1+14*d);
            }
        }
        for(size_t i=0;i<count;i++)grid[i]|=byte(sqrtf(layer[i]*.23f))<<((k%4)*8);
    }
    std::ofstream stream(path,std::ios::binary);
    if(!stream.write((char*)grid.data(),grid.size()*4))throw std::runtime_error("Courtyard lights failed");
    printf("Lamp sources outside the street: %zu\n",m.wicks.size());
}
}
