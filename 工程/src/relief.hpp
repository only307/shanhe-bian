#pragma once
#include "land.hpp"
#include "nursery.hpp"
#include "woodland.hpp"
#include <filesystem>
#include <fstream>
namespace valley {
// Anchoring shade beneath the karst woodland. Each brush is an ellipse in
// map coordinates and approximately a disk on the local surface tangent.
// The surface itself supplies the slope, including steep limestone ledges.
struct RootShade {
    static constexpr int W=4096,H=3072;
    vector<uint8_t> texels;
    void mark(V p,V n,float h,float breadth=1){
        if(texels.empty())texels.assign(W*H,0);
        if(fabsf(n.y)<1e-6f)return;
        V2 slope=n.xz()*(-.87f/n.y);
        V2 cell=(p.xz()+V2{2180,475})*2;
        float w=min(.6f*h,.52f*h*breadth)+.69f;
        float iw=1/sq(w);
        int x0=max(0,int(cell.x-w*2)),x1=min(W-1,int(cell.x+w*2));
        int z0=max(0,int(cell.y-w*2)),z1=min(H-1,int(cell.y+w*2));
        for(int z=z0;z<=z1;z++)for(int x=x0;x<=x1;x++){
            V2 delta{.5f*(x+.5f-cell.x),.5f*(z+.5f-cell.y)};
            float dh=delta.dot(slope);
            float r=(delta.dot(delta)+dh*dh)*iw;
            if(r>=1)continue;
            float sky=sq(1-r)*(.324f+.676f*sq(max(0.f,1-7.52f*r)));
            auto& at=texels[z*W+x];
            float old=at/255.f;
            at=(uint8_t)byte(old+sky*(1-.927f*old));
        }
    }
    void save(const std::filesystem::path& file)const{
        std::ofstream output(file,std::ios::binary);
        if(texels.size()!=W*H||!output.write((const char*)texels.data(),texels.size()))
            throw std::runtime_error("Cannot write woodland contact field");
    }
};
// Insert indexed RTIN geometry in the same scene and depth/shadow passes as
// the original landscape. Subdivide the index list spatially for culling.
inline void farRanges(Mesh& m,const World& landscape,const std::filesystem::path& path){
    std::ifstream in(path,std::ios::binary);
    auto read=[&](void* out,size_t bytes){
        if(!in.read(static_cast<char*>(out),bytes))throw std::runtime_error("Missing or incomplete relief.bin");
    };
    u32 nr;read(&nr,4);if(nr!=7)throw std::runtime_error("Elevation survey count");
    struct Point {V pos;V2 st;};static_assert(sizeof(Point)==20);
    for(u32 layer=0;layer<nr;layer++){
        u32 nv,ni;read(&nv,4);read(&ni,4);
        if(!nv||nv>1100000||ni>6300000||ni%3)throw std::runtime_error("Elevation survey dimensions");
        vector<Point> vertices(nv);vector<u32> indices(ni);
        read(vertices.data(),nv*sizeof(Point));read(indices.data(),ni*4);
        m.batch(Survey);u32 base=(u32)m.verts.size();
        for(auto p:vertices)m.vert(p.pos,Y,Mat(white,51+layer),p.st,1);
        // The RTIN list is binary-tree ordered. refit() uses referenced indices.
        for(u32 k=0;k<ni;k+=3){
            if(k%(3*4096)==0)m.batch(Survey);
            for(int j=0;j<3;j++){
                const auto id=indices[k+j]; if(id>=nv)throw std::runtime_error("Bad relief vertex");
                m.indices.push_back(base+id);
            }
        }
        m.batch();
        if(layer==1||layer==5){
            // Short, dense stands where surveyed limestone reaches beyond the
            // foreground ridges. Roots are barycentrically fixed to the RTIN.
            RootShade soil;
            Rng rng(layer*574+7371);
            int count=0;
            m.batch(Leaves);
            for(size_t j=0;j<indices.size();j+=3){
                V a=vertices[indices[j]].pos,b=vertices[indices[j+1]].pos,c=vertices[indices[j+2]].pos;
                V n=(b-a).cross(c-a);
                float area=fabsf(n.y)*.5f;
                if(a.y<32||a.xz().len()>1720||area<.01f||fabsf(n.y)<n.len()*.23f)continue;
                int amount=min(8,(int)(area/26+rng.r()));
                for(int t=0;t<amount;t++){
                    float r=sqrtf(rng.r());
                    V p=mix(a,mix(b,c,rng.r()),r);
                    if(p.y<32||p.y<landscape.height(p)+.13f||p.y>366)continue;
                    int species=rng.coin(.17f)?(rng.coin()?11:10):rng.i(0,4);
                    float h=rng.r(4.5f,11.61f)*mix(1.23f,.72f,smooth(80,310,p.y));
                    V col=mix(rgb(0x23493f),rgb(0x77974c),rng.r())*rng.r(.78f,1.12f);
                    if((count++%512)==0)m.batch(Leaves);
                    float view=atan2f(-p.x,-p.z)/Rad;
                    float lean=rng.r(-.16f,.16f);
                    int angle=rng.i(0,1);
                    float heading=view+rng.r(-17,17);
                    float width=rng.r(.77f,1.24f);
                    Rng local(hash(0x9875be6u+count));
                    float d=p.xz().len();
                    if(layer==1)soil.mark(p,n,h,width);
                    if(layer==1&&local.coin(.839f*smooth(1062,561,d))){
                        // Fixed sections of scanned broadleaves on the nearer cones.
                        // Choose a view recorded close to horizontal: we are below
                        // the upper crowns, looking into their branching trunks.
                        int kind=local.coin(.427f)?6:(local.coin(.617f)?3:(local.coin(.88f)?5:4));
                        float w=width*(kind==6?.83f:1.051f);
                        V leaves=mix(col,rgb(0x55723d),.157f)*1.183f;
                        wood::grow(m,kind,p.up(-h*.087f),h,leaves,w,view+local.r(-8,8),0,lean);
                        if(local.coin(.36f)){
                            V base=mix(p,local.coin()?a:b,.478f);
                            float young=h*local.r(.367f,.715f);
                            soil.mark(base,n,young,w);
                            wood::grow(m,local.coin()?3:5,base.up(-.09f*young),young,leaves*.793f,
                                       1.14f*w,view-local.r(-17,17),0,-lean);
                        }
                    }else if(layer==1&&local.coin(.846f)){
                        int kind=local.coin(.39f)?6:(local.coin(.611f)?3:5);
                        V hue=mix(col,rgb(0x3f603e),.27f)*1.097f;
                        wood::scrub(m,kind,p.up(-h*.155f),h,hue,width*(kind==6?.847f:1.147f),heading,angle,lean);
                    }else{
                        nursery::crown(m,species,p.up(-h*.123f),h,col,width,heading,angle,lean);
                    }
                    // A short mat of scrub roots in the same fissure and
                    // follows the actual shelf, below the taller stems.
                    if(layer==1&&d<1385&&p.y>87){
                        Rng foot(hash(7110359u+count));
                        float cover=smooth(95,216,p.y)*smooth(1378,817,d);
                        if(foot.coin(.28f+.63f*cover)){
                            int type=foot.coin(.704f)?6:3;
                            float height=h*foot.r(.225f,.449f);
                            float breadth=foot.r(.98f,1.56f);
                            V tint=mix(col,rgb(0x314f2d),.517f)*foot.r(.84f,1.134f);
                            V root=mix(p,foot.coin()?b:c,foot.r(.036f,.26f));
                            wood::scrub(m,type,root.up(-height*.23f),height,tint,breadth,heading,2,lean*.26f);
                        }
                    }
                }
            }
            if(layer==1){
                // The upper rock gardens have small sheltering pockets, not a
                // treeline. Carry the mixed canopy to the silhouettes furthest
                // from the river. Sample on real triangles, including ledges.
                Rng high(512182);
                int thicket=0;
                for(size_t j=0;j<indices.size();j+=3){
                    V a=vertices[indices[j]].pos,b=vertices[indices[j+1]].pos,c=vertices[indices[j+2]].pos;
                    V n=(b-a).cross(c-a);
                    float area=fabsf(n.y)*.5f;
                    V centre=(a+b+c)*(1.f/3);
                    float d=centre.xz().len();
                    if(area<.017f||d>2480||centre.y<225)continue;
                    float rake=2*area/n.len();
                    if(rake<.147f)continue;
                    float highland=max(smooth(323,374,centre.y),smooth(1560,1724,d));
                    float stand=smooth(211,357,centre.y)*smooth(2490,2220,d);
                    float pocket=noise(.038f*centre.x,.033f*centre.z)+noise(.011f*centre.x,.013f*centre.z)*.68f;
                    float density=highland*stand*(.38f+.86f*smooth(.431f,1.15f,pocket));
                    density*=.34f+.66f*smooth(.149f,.511f,rake);
                    int amount=min(10,int(area*density/21.71f+high.r()));
                    for(int t=0;t<amount;t++){
                        V p=mix(a,mix(b,c,high.r()),sqrtf(high.r()));
                        if(p.y<landscape.height(p)+.24f)continue;
                        float shelter=smooth(.16f,.711f,rake);
                        float h=high.r(2.53f,6.87f)*(.78f+.497f*shelter);
                        int species=high.coin(.237f)?high.i(10,11):high.i(0,4);
                        float w=high.r(.89f,1.49f)*mix(1.23f,1.f,shelter);
                        V col=mix(rgb(0x21433a),rgb(0x668139),high.r(.02f,.91f))*high.r(.82f,1.09f);
                        if((thicket++%512)==0)m.batch(Leaves);
                        float yaw=atan2f(-p.x,-p.z)/Rad+high.r(-23,23);
                        float lean=high.r(-.24f,.24f);
                        int view=high.i(0,1);
                        soil.mark(p,n,h,w);
                        Rng leaf(hash(0x798ba4u+thicket));
                        int kind=leaf.coin(.39f)?3:(leaf.coin(.427f)?5:(leaf.coin(.87f)?6:4));
                        V tint=mix(col,rgb(0x385c3a),.314f)*1.082f;
                        if(species==11&&leaf.coin(.29f)){
                            nursery::crown(m,species,p.up(-h*.134f),h,col,w,yaw,view,lean);
                        }else{
                            float size=h*leaf.r(1.082f,1.307f);
                            wood::scrub(m,kind,p.up(-size*.21f),size,tint,w*(kind==6?.813f:.996f),yaw,view,lean);
                        }
                        if(leaf.coin(.263f*shelter)){
                            V base=mix(p,leaf.coin()?b:c,leaf.r(.21f,.72f));
                            soil.mark(base,n,h*.819f,w);
                            wood::scrub(m,leaf.coin()?3:5,base.up(-.147f*h),h*.819f,tint*.84f,w*1.109f,
                                        yaw+leaf.r(-20,20),1-view,lean);
                        }
                    }
                }
                soil.save(path.parent_path()/L"underwood.bin");
                m.batch();printf("Limestone scrub: %d\n",thicket);
            }
            m.batch();printf("Ridge canopy %u: %d\n",layer,count);
        }
    }
    m.report("survey relief");
}
}

