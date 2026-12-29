// Offline building of additional index spans. The original index stream
// is immutable and is always used for the shadow maps and reflection probes.
#include "detail_range.hpp"
#include "lake_bake.hpp"
#include "portions.hpp"
#include "../third_party/meshoptimizer/meshoptimizer.h"
#include <atomic>
#include <thread>
#include <fstream>
#include <filesystem>

namespace valley::detail {
struct Attribute {float nx,ny,nz,u,v,r,g,b,k;};
struct Bake {
    vector<Vertex> vertices;
    vector<u32> indices;
    vector<Batch> batches;
    using Versions=std::array<vector<u32>,N>;
    vector<Versions> reduced;


    // Compare directed boundary edges after simplification. A closed interior
    // must have a matching reversed edge; extra folds touching a border also
    // disqualify a patch, even when both edge endpoints are still present.
    using EdgeKey=std::uint64_t;
    static bool rim(const vector<u32>& tris,vector<EdgeKey>& edge){
        edge.clear();edge.reserve(tris.size());
        for(size_t i=0;i<tris.size();i+=3)for(int j=0;j<3;j++){
            EdgeKey a=tris[i+j],b=tris[i+((j+1)%3)];
            EdgeKey key=(min(a,b)<<32)|(max(a,b)<<1)|(a>b);
            edge.push_back(key);
        }
        std::sort(edge.begin(),edge.end());
        size_t n=0;
        for(size_t j=0;j<edge.size();){
            size_t end=j+1;
            while(end<edge.size()&&(edge[end]>>1)==(edge[j]>>1))++end;
            if(end==j+1)edge[n++]=edge[j];
            else if(end!=j+2||edge[j+1]!=(edge[j]^1u))return false;
            j=end;
        }
        edge.resize(n);return true;
    }

    // Build secondary views of a terrain patch. Keep the precise set of
    // original vertex indices along EVERY shared edge, including the survey
    // cut lines. Coastal samples are pinned so they still meet the waves.
    void landscape(size_t i){
        const Batch& b=batches[i];
        bool map=(b.flags&Survey)!=0;
        const u32* src=indices.data()+b.start;
        u32 base=*std::min_element(src,src+b.count);
        u32 span=*std::max_element(src,src+b.count)+1-base;
        vector<u32> ids(span,~0u),global,local;
        vector<Vertex> patch;
        vector<unsigned char> locks;
        vector<Attribute> values;
        local.reserve(b.count);patch.reserve(b.count/2);
        for(u32 j=0;j<b.count;j++){
            u32 idx=src[j];
            auto& rank=ids[idx-base];
            if(rank==~0u){
                rank=u32(patch.size());
                global.push_back(idx);
                auto& v=vertices[idx];patch.push_back(v);
                auto n=(const u8*)&v.normKind,c=(const u8*)&v.albedo;
                values.push_back({n[0]/127.5f-1,n[1]/127.5f-1,n[2]/127.5f-1,
                                  v.tex.x,v.tex.y,c[0]/255.f,c[1]/255.f,c[2]/255.f,c[3]/255.f});
                // Keep the alpenglow and high-contrast details of the main peak.
                bool keep=(!map&&fabsf(v.pos.y)<1.65f)||((v.normKind>>24)==51&&v.pos.y>363.f);
                locks.push_back(keep?meshopt_SimplifyVertex_Lock:0);
            }
            local.push_back(rank);
        }
        constexpr float weights[]={.108f,.108f,.108f,.037f,.037f,.19f,.19f,.19f,.21f};
        auto mid=b.center,ext=b.half;
        float low=hypotf(max(0.f,fabsf(mid.x)-12-ext.x),max(0.f,fabsf(mid.z+127)-131-ext.z));
        // Keep a single, continuous second index stream over the whole
        // walk. No changing polygon count with yaw, zoom, or crossing a cell.
        auto& r=reduced[i][0];
        float tolerance=min(4.6f,.00133f*low);
        if(low>=99.f){
            vector<u32> tmp(local.size());
            float error=0;
            size_t used=meshopt_simplifyWithAttributes(tmp.data(),local.data(),local.size(),
                &patch.front().pos.x,patch.size(),sizeof(Vertex),&values.front().nx,sizeof(Attribute),
                weights,9,locks.data(),0,tolerance,meshopt_SimplifyErrorAbsolute|
                meshopt_SimplifyLockBorder|meshopt_SimplifyRegularize,&error);
            if(used&&used*24<local.size()*23&&error<=tolerance*1.0001f){
                tmp.resize(used);
                vector<EdgeKey> a,c;
                if(rim(local,a)&&rim(tmp,c)&&a==c){
                    r.resize(used);
                    meshopt_optimizeVertexCache(r.data(),tmp.data(),used,patch.size());
                    for(auto& v:r)v=global[v];
                    return;
                }
            }
        }
        // A rejected or close tile keeps its original indices at the same
        // place in the continuous stream. Adjacent tiles remain one draw.
        r.assign(src,src+b.count);
    }
    void simplify(size_t i){
        if(batches[i].flags&(Terrain|Survey))return landscape(i);
        auto& batch=batches[i];
        if(batch.count<600 || batch.flags&(Glow|Leaves|Windscreen|Terrain|Survey|Falling|Soaring|PearlTower|ShanghaiTower|FinancialCentre|Jinmao))return;
        auto* data=indices.data()+batch.start;
        const auto [a,b]=std::minmax_element(data,data+batch.count);
        const u32 base=*a, size=*b-base+1;
        if(size>batch.count*3+20000)return;
        // Small lamps can have a large footprint after reflection and bloom.
        // Leave every bright emitter, window and inscribed surface intact.
        vector<u32> original,fixed;
        for(size_t j=0;j<batch.count;j+=3){
            u32 m=vertices[data[j]].normKind>>24;
            bool emitter=m==Shine||m==LightSign||m==Paper||m==Windows||m==RippleLight||m==Lattice||m==Lantern||
                m==LampGlass||m==RunningLight||m==Flag||m==LampSilk||m==Filigree||m==Apartment||
                (m>=Curtain&&m<=WindowLit)||m==225||m==226||m==242||m==245;
            auto& list=emitter?fixed:original;
            for(int k=0;k<3;k++)list.push_back(data[j+k]-base);
        }
        if(original.size()<300)return;
        vector<Attribute> field(size);
        for(size_t j=0;j<size;j++){
            auto& v=vertices[base+j];
            auto n=(const u8*)&v.normKind, c=(const u8*)&v.albedo;
            auto uv=v.tex;
            u32 kind=v.normKind>>24;
            if(kind>=132&&kind<=137&&kind!=136){uv.x-=floorf(uv.x);uv.y-=floorf(uv.y);}
            field[j]={n[0]/127.5f-1,n[1]/127.5f-1,n[2]/127.5f-1,uv.x,uv.y,c[0]/255.f,c[1]/255.f,c[2]/255.f,c[3]/255.f};
        }
        constexpr float weight[]={.044f,.044f,.044f,.071f,.071f,.037f,.037f,.037f,.054f};
        V sc=batch.center,sh=batch.half;
        // Skip obsolete levels well below the closest walkable viewpoint.
        float low=hypotf(max(0.f,fabsf(sc.x)-12-sh.x),max(0.f,fabsf(sc.z+127)-131-sh.z));
        float high=(V{fabsf(sc.x)+12,fabsf(sc.y)+60,fabsf(sc.z+127)+131}+sh).len();
        size_t previous=batch.count;
        for(int k=0;k<N;k++){
            if(k+1<N&&Limits[k+1]*10900<low)continue;
            if(Limits[k]*310>high)break;
            vector<u32> out(batch.count);
            float error=0;
            auto used=meshopt_simplifyWithAttributes(out.data(),original.data(),original.size(),
                &vertices[base].pos.x,size,sizeof(Vertex),&field.front().nx,sizeof(Attribute),weight,
                sizeof(weight)/sizeof(weight[0]),nullptr,0,Limits[k],
                meshopt_SimplifyErrorAbsolute|meshopt_SimplifyPrune,&error);
            if(!used)continue;
            std::copy(fixed.begin(),fixed.end(),out.begin()+used);
            used+=fixed.size();
            if(used*10>=previous*9||used+100>previous)continue;
            // Any change of pole in a texture seam is forbidden. The default
            // topological constraints keep different materials disconnected.
            for(size_t j=0;j<used;j+=3){
                auto kind=[&](int d){return vertices[base+out[j+d]].normKind>>24;};
                if(kind(0)!=kind(1)||kind(1)!=kind(2)){used=0;break;}
            }
            if(used==0)continue;
            auto& r=reduced[i][k];r.resize(used);
            meshopt_optimizeVertexCache(r.data(),out.data(),used,size);
            for(auto& v:r)v+=base;
            previous=used;
            if(used<200)break;
        }
    }

    void run(const std::filesystem::path& src,const std::filesystem::path& dst){
        std::ifstream in(src,std::ios::binary);
        auto get=[&](void* p,size_t n){in.read((char*)p,n);if(!in)throw std::runtime_error("World read failed");};
        Header h{};get(&h,sizeof(h));
        if(h.version!=fileVersion)throw std::runtime_error("Invalid world");
        vertices.resize(h.nv);get(vertices.data(),sizeof(Vertex)*h.nv);
        indices.resize(h.ni);get(indices.data(),sizeof(u32)*h.ni);
        batches.resize(h.nb);get(batches.data(),sizeof(Batch)*h.nb);
        reduced.resize(h.nb);
        std::atomic<size_t> next=0;
        vector<std::thread> workers;
        for(int i=0;i<12;i++)workers.emplace_back([&](){
            for(size_t j=next++;j<batches.size();j=next++)simplify(j);
        });
        for(auto& w:workers)w.join();
        File file{Version,h.nv,h.ni,0,h.nb,N};
        vector<Choices> spans(h.nb);
        unsigned stats[N]{},updates[N]{};
        for(size_t i=0;i<h.nb;i++){
            auto& b=batches[i];
            Span parent{b.start,b.count};
            for(int k=0;k<N;k++){
                auto& v=reduced[i][k];
                if(!v.empty()){
                    parent={h.ni+file.count,(u32)v.size()};
                    file.count+=parent.count;
                    updates[k]++;
                }
                spans[i][k]=parent;stats[k]+=parent.count;
            }
        }
        std::ofstream target(dst,std::ios::binary);
        auto put=[&](const void* p,size_t n){target.write((const char*)p,n);};
        put(&file,sizeof(file));put(spans.data(),spans.size()*sizeof(Choices));
        for(auto& record:reduced)for(auto& r:record)if(!r.empty())put(r.data(),r.size()*4);
        if(!target)throw std::runtime_error("Detail output failed");
        File future=file;
        {
            CrestBake<> crest;
            future.count+=crest.bake(*this,dst.parent_path()/L"lookout.bin",file,spans);
        }
        {
            CrestBake<LakeHorizon,true> lake;
            lake.bake(*this,dst.parent_path()/L"lakeview.bin",future,spans);
        }
        Portions{}.bake(*this,dst.parent_path()/L"portions.bin");
        printf("Index LOD: +%.2f MiB\n",file.count/262144.);
        for(int k=0;k<N;k++)printf(" %.4fm: %4u new ranges, %7u triangles, %.1f%%\n",Limits[k],updates[k],stats[k]/3,100.*stats[k]/h.ni);
    }
};
}
int wmain(int argc,wchar_t** argv){
    if(argc!=3)return 2;
    try{valley::detail::Bake bake;bake.run(argv[1],argv[2]);}
    catch(const std::exception& e){fprintf(stderr,"%s\n",e.what());return 1;}
    return 0;
}
