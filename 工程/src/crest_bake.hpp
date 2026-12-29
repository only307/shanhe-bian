#pragma once
// Offline, view-independent upper bound on terrain occlusion from the entire
// summit disk and the end of the bridge. It is a mask on original triangles,
// not replacement geometry. Keep all data for shadow, probe and mirror views.
#include "detail_range.hpp"
#include <atomic>
#include <filesystem>
#include <fstream>
#include <thread>

namespace valley::detail {
struct Skyline {
    // Same diagonal and duplicated tile edges as World::emit. Use the
    // actual exported positions, including all height corrections.
    static constexpr int N=993, RadiusCount=9, A=3072;
    static constexpr float band[RadiusCount]={155,241,355,501,691,1050,1550,2530,50000};
    float axis[N];
    vector<float> grid=vector<float>(N*N);
    vector<float> rings{9};
    using Row=std::array<float,A>;
    vector<Row> slopes;
    void surface(const vector<Vertex>& vertices){
        if(vertices.size()<1024*1024)throw std::runtime_error("Terrain absent");
        for(int b=0;b<1024;++b){
            for(int z=0;z<32;z++)for(int x=0;x<32;x++){
                int i=(b%32)*31+x,j=(b/32)*31+z;
                auto& v=vertices[b*1024+32*z+x];
                if((v.normKind>>24)!=Ground)throw std::runtime_error("Terrain must be first");
                if(!j)axis[i]=v.pos.x;
                if(axis[i]!=v.pos.x)throw std::runtime_error("Terrain patch x mismatch");
                if(((b%32&&x==0)||(b/32&&z==0))&&grid[j*N+i]!=v.pos.y)
                    throw std::runtime_error("Terrain crack");
                grid[j*N+i]=v.pos.y;
            }
        }
        for(int b=0;b<1024;++b)for(int z=0;z<32;z++)if(axis[b/32*31+z]!=vertices[b*1024+z*32].pos.z)
            throw std::runtime_error("Terrain patch z mismatch");
        if(!std::is_sorted(axis,axis+N))throw std::runtime_error("Terrain order");
        // No surface can intercept rays at the origin if the camera is below it.
        for(int j=0;j<N;j++)for(int i=0;i<N;i++)
            if(fabsf(axis[i])<16&&fabsf(axis[j])<20&&grid[j*N+i]>Lookout::bottom-.5f)
                throw std::runtime_error("Terrain intersects lookout");
    }
    int bin(float x)const{
        return int(std::upper_bound(axis,axis+N,x)-axis)-1;
    }
    float minimum(float x0,float z0,float x1,float z1)const{
        int a=bin(x0),b=bin(x1),c=bin(z0),d=bin(z1);
        if(a<0||c<0||b>=N-1||d>=N-1)return -1e5f;
        float result=1e5f;
        for(int j=c;j<=d;j++)for(int i=a;i<=b;i++){
            float invX=1/(axis[i+1]-axis[i]),invZ=1/(axis[j+1]-axis[j]);
            float u0=i==a?sat((x0-axis[i])*invX):0,u1=i==b?sat((x1-axis[i])*invX):1;
            float v0=j==c?sat((z0-axis[j])*invZ):0,v1=j==d?sat((z1-axis[j])*invZ):1;
            auto h=&grid[j*N+i];
            auto height=[&](float u,float v){
                float y=u+v<=1?h[0]*(1-u-v)+h[1]*u+h[N]*v:
                    h[N+1]*(u+v-1)+h[N]*(1-u)+h[1]*(1-v);
                result=min(result,y);
            };
            // A clipped triangle is affine. Its lowest value occurs at a
            // rectangle corner or an endpoint of the clipped diagonal.
            height(u0,v0);height(u0,v1);height(u1,v0);height(u1,v1);
            float left=max(u0,1-v1),right=min(u1,1-v0);
            if(left<=right+.00001f){
                result=min(result,mix(h[N],h[1],left));
                result=min(result,mix(h[N],h[1],right));
            }
        }
        return result;
    }
    void build(const vector<Vertex>& vertices){
        surface(vertices);
        while(rings.back()<3700)rings.push_back(rings.back()*1.008f+.37f);
        slopes.resize(RadiusCount*rings.size());
        std::atomic<int> next=0;
        vector<std::thread> workers;
        for(int j=0;j<10;j++)workers.emplace_back([&](){
            for(int item=next++;item<A*RadiusCount;item=next++){
                int k=item/A,i=item%A;
                V2 ray=dir((i+.5f)*(360.f/A)).xz();
                float h=-1e5f;
                for(size_t t=0;t<rings.size();++t){
                    float s=rings[t];if(s>=band[k])break;
                    // At the fraction s/r along a ray, the footprint of the
                    // eye box shrinks by 1-s/r. r <= band[k]. The rest of
                    // this box contains the complete angular sector at s.
                    V2 p=ray*s;
                    float part=1-s/band[k];
                    float e=s*(Pi/A+.000003f)+.008f;
                    float y=minimum(p.x-e+part*Lookout::left,p.y-e+part*Lookout::nearZ,
                                    p.x+e+part*Lookout::right,p.y+e+part*Lookout::farZ);
                    h=max(h,(y-.052f-Lookout::top)/s);
                    slopes[k*rings.size()+t][i]=h;
                }
            }
        });
        for(auto& t:workers)t.join();
    }
    bool occluded(const Vertex& a,const Vertex& b,const Vertex& c,u32 flags)const{
        u32 kind=a.normKind>>24;
        if(kind==Halo||kind==Flag||kind==Bird||kind==Fallen)return false;
        float wind=flags&Leaves?.412f:flags&(FixedMesh|Survey|Terrain)?.006f:.421f;
        V2 x=a.pos.xz(),y=b.pos.xz(),z=c.pos.xz();
        V2 axis=(x+y+z).unit();
        float nearR=min(x.dot(axis),min(y.dot(axis),z.dot(axis)))-wind-.02f;
        if(nearR<18)return false;
        float farR=sqrtf(max(x.dot(x),max(y.dot(y),z.dot(z))))+wind+.024f;
        if(farR>=band[RadiusCount-1])return false;
        float h=max(a.pos.y,max(b.pos.y,c.pos.y))+wind+.022f-Lookout::top;
        float top=h/(h>=0?nearR:farR)+.000016f;
        int k=int(std::lower_bound(band,band+RadiusCount,farR)-band);
        int t=int(std::lower_bound(rings.begin(),rings.end(),nearR-.346f)-rings.begin())-1;
        if(t<0)return false;
        auto& row=slopes[k*rings.size()+t];
        // A section intersecting the platform or subtending a half circle
        // failed the near bound. All the other triangles have an unambiguous
        // angle interval relative to their first corner, including due south.
        float a0=atan2f(x.x,x.y);
        auto unwrap=[&](V2 p){
            float d=atan2f(p.x,p.y)-a0;
            return d>Pi?d-Tau:d< -Pi?d+Tau:d;
        };
        float l=unwrap(y),r=unwrap(z);
        float extra=wind/nearR+.000031f;
        int i0=int(floorf((a0+min(0.f,min(l,r))-extra)*(A/Tau)));
        int i1=int(floorf((a0+max(0.f,max(l,r))+extra)*(A/Tau)));
        for(int j=i0;j<=i1;j++)if(top>=row[(j+2*A)%A])return false;
        return true;
    }
};

template<class Occluder=Skyline,bool Lake=false> struct CrestBake {
    Occluder test;
    using Variants=std::array<vector<u32>,N+1>;
    vector<Variants> masks;
    template<class Data> void mark(const Data& source,int i){
        auto& b=source.batches[i];
        if(b.flags&(Flying|Falling|Glow|Windscreen|Traffic))return;
        if(Lake&&(b.flags&Unreflected))return;
        for(int k=0;k<=N;k++){
            if(k&&source.reduced[i][k-1].empty())continue;
            if((b.flags&(Terrain|Survey))&&k!=(Lake?1:0))continue;
            auto start=k?source.reduced[i][k-1].data():source.indices.data()+b.start;
            u32 size=k?u32(source.reduced[i][k-1].size()):b.count;
            auto& result=masks[i][k];
            result.reserve(size);
            for(u32 j=0;j<size;j+=3){
                auto* tri=start+j;
                if(!test.occluded(source.vertices[tri[0]],source.vertices[tri[1]],source.vertices[tri[2]],b.flags))
                    result.insert(result.end(),tri,tri+3);
            }
            // Avoid breaking existing draw ranges for negligible reductions.
            bool stream=(k==(Lake?1:0)&&(b.flags&(Terrain|Survey)))||(!k&&(b.flags&Leaves));
            // Adjacent spires and their plinths form a single consistent
            // reflection run in the source. Retain the neighbouring ranges
            // even when one of them loses very few triangles.
            if(Lake&&!k&&(b.flags&(PearlTower|ShanghaiTower|FinancialCentre|Jinmao|Downtown)))stream=true;
            if(!stream&&size-result.size()<max(size_t(120),size/14ull))result.clear();
            else if(result.empty())result.push_back(~0u);
        }
    }
    template<class Data>
    u32 bake(const Data& source,const std::filesystem::path& dst,const File& file,const vector<Choices>& spans){
        if constexpr(Lake)test.build(source);
        else test.build(source.vertices);
        masks.resize(source.batches.size());
        vector<std::thread> workers;
        std::atomic<int> next=0;
        for(int j=0;j<12;j++)workers.emplace_back([&](){
            for(int i=next++;i<int(masks.size());i=next++)mark(source,i);
        });
        for(auto& t:workers)t.join();
        PeakFile f{Lake?LakeVersion:PeakVersion,file.base+file.count,file.batches,0};
        vector<Peak> peak(f.batches);
        u32 culled[N+1]{};
        for(size_t i=0;i<masks.size();i++){
            auto& b=source.batches[i];Span base{b.start,b.count},prev{};
            for(int k=0;k<=N;k++){
                Span lod=k?spans[i][k-1]:base;
                Span use=k&&prev.first==lod.first&&prev.count==lod.count?peak[i][k-1]:lod;
                auto& a=masks[i][k];
                if(!a.empty()){
                    bool empty=a[0]==~0u;
                    if(empty)a.clear();
                    use={f.base+f.count,u32(a.size())};
                    f.count+=use.count;
                }
                culled[k]+=lod.count-use.count;
                peak[i][k]=use;prev=lod;
            }
        }
        std::ofstream out(dst,std::ios::binary);
        out.write((const char*)&f,sizeof(f));
        out.write((const char*)peak.data(),peak.size()*sizeof(Peak));
        for(auto& part:masks)for(auto& a:part)if(!a.empty())out.write((const char*)a.data(),a.size()*4);
        if(!out)throw std::runtime_error("Crest file failed");
        printf("%s visibility %.2f MiB. Removed triangles by level",Lake?"Water":"Crest",f.count/262144.);
        for(auto v:culled)printf(" %u",v/3);
        printf("\n");
        return f.count;
    }
};
}

