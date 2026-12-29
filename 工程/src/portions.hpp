#pragma once
#include "detail_range.hpp"
namespace valley::detail {
// Axis-aligned, per-span bounds for the same primitive sequence used by
// the renderer. Do not reorder, split or reindex a triangle. Positions
// are from the unlit model, before irradiance bytes are filled in.
struct Portions {
    vector<Portion> data;
    u32 n=0;
    V lo=white*1e6f,hi=-lo;
    void finish(){
        data.push_back({(lo+hi)*.5f,(hi-lo)*.5f+white*.013f});
        lo=white*1e6f;hi=-lo;
    }
    void add(const vector<Vertex>& v,const vector<u32>& indices){
        for(u32 j:indices){
            auto& a=v[j];
            V p=a.pos;
            u32 m=a.normKind>>24;
            // Animated birds, traffic, billboards, fallen leaves and lights
            // have their own path and are excluded from subdivision. Guard
            // a mixed interval as well. Canopy wind is horizontal only.
            V w{};
            if(m==Halo||m==Flag||m==Bird||m==Fallen||m==149||(m>=MovingPaint&&m<=RollingTire))w=white*256;
            else if((m>=20&&m<=25)||(m>=47&&m<=49)||(m>=60&&m<=91)||
                    (m>=100&&m<=115)||(m>=170&&m<=176)||(m>=192&&m<=197))
                w={.48f,0,.48f};
            else if((a.irradiance&65535)||(m>=132&&m<=137)||m==253)w=white*.365f;
            lo={min(lo.x,p.x-w.x),min(lo.y,p.y-w.y),min(lo.z,p.z-w.z)};
            hi={max(hi.x,p.x+w.x),max(hi.y,p.y+w.y),max(hi.z,p.z+w.z)};
            if(++n%PortionIndices==0)finish();
        }
    }
    template<class Data> void bake(const Data& world,const std::filesystem::path& dst){
        add(world.vertices,world.indices);
        for(const auto& item:world.reduced)for(const auto& v:item)add(world.vertices,v);
        for(auto file:{L"lookout.bin",L"lakeview.bin"}){
            std::ifstream src(dst.parent_path()/file,std::ios::binary);
            PeakFile header{};
            src.read((char*)&header,sizeof(header));
            if(!src||header.base!=n)throw std::runtime_error("Invalid index sequence");
            src.seekg(header.batches*sizeof(Peak),std::ios::cur);
            vector<u32> items(header.count);
            src.read((char*)items.data(),header.count*4);
            if(!src)throw std::runtime_error("Incomplete sequence");
            add(world.vertices,items);
        }
        if(n%PortionIndices)finish();
        PortionInfo info{PortionVersion,n,PortionIndices,u32(data.size())};
        std::ofstream out(dst,std::ios::binary);
        out.write((const char*)&info,sizeof(info));
        out.write((const char*)data.data(),sizeof(Portion)*data.size());
        if(!out)throw std::runtime_error("Span file failed");
        printf("Stored %u conservative bounds, %.2f MiB\n",info.records,info.records*sizeof(Portion)/1048576.);
    }
};
}
