#pragma once
#include "crest_bake.hpp"

namespace valley::detail {
struct LakeHorizon {
    // Build a bound on the actual mirror mesh, including the secondary
    // simplification of distant ground. Every primitive touching a cell adds
    // its full vertical range. When folds overlap we retain the union.
    struct Envelope {
        float low=1.e5f,high=-1.e5f;
        void join(const Envelope& b){low=min(low,b.low);high=max(high,b.high);}
        void add(float y){low=min(low,y);high=max(high,y);}
    };
    static constexpr int H=992,A=1536;
    vector<Envelope> heights=vector<Envelope>(H*H);
    float axis[H+1];
    static int row(u32 index){return int(index/32768)*31+int(index/32)%32;}
    static int col(u32 index){return int(index/1024%32)*31+int(index%32);}
    int bin(float x)const{return int(std::upper_bound(axis,axis+H+1,x)-axis)-1;}
    template<class Data> void mesh(const Data& world){
        for(int i=0;i<1024;i++){
            if(!(world.batches[i].flags&Terrain))throw std::runtime_error("Terrain order");
            for(int k=0;k<32;k++)axis[(i%32)*31+k]=world.vertices[i*1024+k].pos.x;
            const auto& data=world.reduced[i][0];
            if(data.empty()||data.size()%3)throw std::runtime_error("No secondary mesh");
            for(size_t k=0;k<data.size();k+=3){
                int l=H,r=0,a=H,b=0;
                Envelope e;
                for(int j=0;j<3;j++){
                    auto q=data[k+j];
                    if(q/1024!=i)throw std::runtime_error("Not a terrain tile");
                    int x=col(q),z=row(q);
                    l=min(l,x);r=max(r,x);
                    a=min(a,z);b=max(b,z);
                    e.add(world.vertices[q].pos.y);
                }
                // Include edge-on triangles in at least one neighbour.
                if(l==r){if(r<H)r++;else l--;}
                if(a==b){if(b<H)b++;else a--;}
                for(int z=a;z<b;z++)for(int x=l;x<r;x++)heights[z*H+x].join(e);
            }
        }
        for(auto p:heights)if(p.low>p.high)throw std::runtime_error("Uncovered ground cell");
    }
    Envelope sample(float x,float z,float size)const{
        int a=bin(x-size),b=bin(x+size);
        int c=bin(z-size),d=bin(z+size);
        if(a<0||c<0||b>=H||d>=H)return {-1e5f,1e5f};
        Envelope hull;
        for(int i=c;i<=d;i++)for(int j=a;j<=b;j++)hull.join(heights[i*H+j]);
        return hull;
    }
    // For a vertex at horizontal distance R from the origin, sample the
    // fraction s/R along the line of sight. The footprint of the summit
    // square shrinks as (1-s/R). Using the whole square plus angular padding
    // overestimates its extent for all R >= s.
    vector<float> dist{17.8f};
    struct Proof {float covered=-1.e5f, clear=1.e5f;};
    vector<Proof> rays;
    template<class Data> void build(const Data& world){
        mesh(world);
        while(dist.back()<3590.f)dist.push_back(dist.back()*1.017f+.111f);
        rays.resize(dist.size()*A);
        for(int j=0;j<A;j++){
            V n=dir((j+.5f)*(360.f/A));
            for(size_t k=0;k<dist.size();k++){
                float s=dist[k];
                float edge=LakeSeat::radius+s*(Pi/A+.000005f)+.04f;
                auto bound=sample(n.x*s,n.z*s,edge);
                float err=.093f+.000034f*s;
                rays[j*dist.size()+k]={
                    (bound.low+LakeSeat::bottom-err)/s,
                    (bound.high+LakeSeat::top+err)/s};
            }
        }
    }
    bool occluded(const Vertex& a,const Vertex& b,const Vertex& c,u32 flags)const{
        u32 kind=a.normKind>>24;
        if(kind==Halo||kind==Flag||kind==Bird||kind==Fallen)return false;
        float wind=flags&Leaves?.412f:flags&(FixedMesh|Survey|Terrain)?.008f:.434f;
        V2 x=a.pos.xz(),y=b.pos.xz(),z=c.pos.xz();
        V2 n=(x+y+z).unit();
        float nearR=min(x.dot(n),min(y.dot(n),z.dot(n)))-wind-.036f;
        if(nearR<=23.f)return false;
        float farR=sqrtf(max(x.dot(x),max(y.dot(y),z.dot(z))))+wind+.028f;
        float low=min(a.pos.y,min(b.pos.y,c.pos.y))-wind-.05f;
        float high=max(a.pos.y,max(b.pos.y,c.pos.y))+wind+.05f;
        if(high<-.17f)return true;
        if(low<.266f)return false;
        // Eye height lies in [-top,-bottom]. Lower and upper bounds on
        // ray elevation at s are -top + s*lower and -bottom + s*upper.
        float lower=(low+LakeSeat::top)/farR,upper=(high+LakeSeat::bottom)/nearR;
        float rise=(LakeSeat::top+.044f)/lower;
        if(rise>=nearR-.433f||rise>dist.back())return false;
        int left=int(std::upper_bound(dist.begin(),dist.end(),rise)-dist.begin());
        int right=int(std::lower_bound(dist.begin(),dist.end(),nearR-.413f)-dist.begin())-1;
        if(right<=left)return false;
        float a0=atan2f(x.x,x.y);
        auto unwrap=[&](V2 p){
            float d=atan2f(p.x,p.y)-a0;
            return d>Pi?d-Tau:d< -Pi?d+Tau:d;
        };
        float l=unwrap(y),r=unwrap(z),extra=wind/nearR+.000039f;
        int i0=int(floorf((a0+min(0.f,min(l,r))-extra)*(A/Tau)));
        int i1=int(floorf((a0+max(0.f,max(l,r))+extra)*(A/Tau)));
        for(int j=i0;j<=i1;j++){
            auto* z=rays.data()+((j+2*A)%A)*dist.size();
            bool above=false,below=false;
            for(int k=left;k<=right;k++){
                above|=lower>z[k].clear;
                below|=upper<z[k].covered;
                if(above&&below)break;
            }
            // Both witnesses are above the plane clip, and closer than
            // the candidate. The two-sided terrain must intercept this ray.
            if(!above||!below)return false;
        }
        return true;
    }
};
}
