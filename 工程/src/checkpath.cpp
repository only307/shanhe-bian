// This diagnostic intentionally links the same collision and locomotion code as the game.
#include "core.hpp"
#include <filesystem>
#include <fstream>
#include <algorithm>
#include <map>
namespace valley::qa {
using std::printf;
Collider collider;
int faults=0,reported=0,steps=0;
float maxRatio=0,maxGap=0,minEye=100;
void fault(const char* title,V2 a={},V2 b={},float q=0){
    if(reported++<14)printf("  %s (%.4f,%.4f) -> (%.4f,%.4f) / %.6f\n",title,a.x,a.y,b.x,b.y,q);
    faults++;
}
bool freeAt(V2 t){
    if((collider.project(t)-t).len()>.00012f)return false;
    if(t.y>=Ramp+1)return true;
    constexpr float r=Collider::player-.00004f;
    for(auto b:collider.blocks)
        if(t.x>b.left-r&&t.x<b.right+r&&t.y>b.back-r&&t.y<b.front+r)return false;
    return true;
}
void frame(Walker& w,float dt,V2 keys={},float turn=0,float look=0,bool boost=false,bool slow=false,bool zoom=false){
    ++steps;
    V2 from=w.p;
    w.update(collider,dt,keys,turn,look,boost,slow,zoom);
    if(!freeAt(w.p))fault("obstacle or bounds",from,w.p);
    float moved=(w.p-from).len();
    float ideal=w.velocity.len()*dt;
    float ratio=max(0.f,moved-.00004f)/max(.00001f,ideal);
    maxRatio=max(maxRatio,ratio);
    if(moved>ideal*1.033f+.00018f)fault("position discontinuity",from,w.p,ratio);
    auto c=w.camera();
    float eye=c.eye.y-footY(w.p.x,w.p.y);
    if(eye<1.59f||eye>1.66f||!std::isfinite(c.eye.y)||fabsf(c.pitch)>86.01f||
       !std::isfinite(c.yaw)||fabsf(c.front().len()-1)>.001f||fabsf(c.up().dot(c.right()))>.001f||
       c.fov<30.999f||c.fov>62.001f)
        fault("camera state",from,w.p,eye);
}
void journeys(){
    int orig=faults,count=0;reported=0;
    for(float dt:{.005f,1/120.f,1/60.f,1/30.f,1/15.f,.08f})for(int speed:{0,1,2}){
        Walker w;
        if(!freeAt(w.p))fault("spawn blocked",w.p);
        for(int i=0;i<2;i++){
            // The same forward key, turned around after the first ascent.
            w.yaw=i?180.f:0;
            float seconds=0;
            while((i?w.p.y>Start:w.p.y<Collider::circle-.182f)&&seconds<308){
                frame(w,dt,{0,1},0,0,speed==1,speed==2);
                seconds+=dt;
            }
            if(seconds>=308)fault("stalled",w.p);
            for(float t=0;t<1.202f;t+=dt)frame(w,dt);
            if(w.velocity.len()>.001f||w.weight>.002f||fabsf(w.p.x-.14f)>.012f)fault("stop / drift",w.p);
            V2 rest=w.p;
            for(int k=0;k<720;k++)frame(w,dt,{},1.f,k<360?.71f:-.71f,false,false,k>120&&k<480);
            if((w.p-rest).len()>.0002f||fabsf(remainderf(w.yaw-i*180,360.f))>.009f)fault("rotation drift",rest,w.p);
            ++count;
        }
    }
    printf("Forward/reverse traversals %d, faults %d\n",count,faults-orig);
}
void edgePaths(){
    int orig=faults;reported=0;
    std::vector<V2> seeds;
    for(float z:{-256.96f,-249.2f,-240.f,-221.f,-207.f,-181.1f,-178.f,-173.f,-170.13f,-168.1f,-168.f,-167.91f,-151.f,-102.f,-99.12f,-94.f,-89.f,-83.f,-79.f,-22.f,-16.f,-11.f,-10.016f,-9.7f,-9.65f,-9.63f,-8.67f,-4.f,.21f,5.f,9.7f}){
        for(float x:{-20.f,20.f,-2.077f,2.05f,.14f}){
            V2 p=collider.project({x,z});
            if(freeAt(p))seeds.push_back(p);
        }
    }
    for(float d:{-1.8f,-.42f,-.15f,-.011f,0.f,.007f,.072f,.34f,1.21f})
        for(float x:{-7.f,-1.45f,-.925f,.925f,1.45f,7.f})
            seeds.push_back(collider.project({x,Collider::join()+d}));
    for(int i=0;i<96;i++)seeds.push_back(dir(i*3.75f).xz()*Collider::circle);
    for(auto b:collider.blocks){
        for(float x:{b.left-Collider::player,b.right+Collider::player}){
            for(float z:{b.front+Collider::player,b.back-Collider::player,(b.front+b.back)*.5f}){
                if(freeAt({x,z}))seeds.push_back({x,z});
            }
        }
    }
    for(auto p:seeds)for(int a=0;a<16;a++){
        Walker w;w.p=p;w.yaw=a*22.5f;
        for(int i=0;i<24;i++)frame(w,i<16?.0167f:.08f,{0,1},0,0,true);
        for(int i=0;i<15;i++)frame(w,.033f,{0,-1},0,0,true);
    }
    printf("Boundary starts %zu x 16 directions, faults %d\n",seeds.size(),faults-orig);
    Rng g(45519);orig=faults;reported=0;
    for(int j=0;j<5000;j++){
        auto p=seeds[g.i(0,(int)seeds.size()-1)];
        Walker w;w.p=p;w.yaw=g.r(-180,180);
        for(int k=0;k<15;k++){
            V2 keys{float(g.i(-1,1)),float(g.i(-1,1))};
            float t=g.r(-6,6),l=g.r(-4,4);bool fast=g.coin(.66f);
            for(int i=0;i<26;++i)frame(w,g.r(.006f,.080f),keys,t,l,fast,false,g.coin(.07f));
        }
    }
    printf("Random multi-input movement faults %d | total steps %d | max horizontal speed ratio %.5f\n",faults-orig,steps,maxRatio);
}
constexpr int rate=16,nx=22*rate+1,nz=268*rate+1;
V2 point(int x,int z){return {float(x)/rate-11,float(z)/rate-257};}
float cross(V2 a,V2 b){return a.x*b.y-a.y*b.x;}
struct Cell{float floor=-1000;bool legal=false,linked=false;};
void checkGround(const vector<Vertex>& v,const vector<u32>& ix,const vector<Batch>& batches){
    int orig=faults;reported=0;
    vector<Cell> grid(nx*nz);
    int samples=0;
    for(int z=0;z<nz;z++)for(int x=0;x<nx;x++){
        V2 p=point(x,z);auto& a=grid[z*nx+x];a.legal=freeAt(p);
        if(a.legal)++samples;
    }
    // Flood the permitted grid including the plazas. Very thin unreachable slits
    // are counted separately from walkable corridors.
    vector<int> visit;
    auto expand=[&](int n){
        if(n<0||n>=nx*nz)return;
        auto& a=grid[n];if(!a.legal||a.linked)return;
        visit.push_back(n);a.linked=true;
    };
    expand(nx*int((Start+257)*rate)+int(11.14f*rate));
    for(size_t i=0;i<visit.size();i++){
        int r=visit[i];
        for(int d:{1,-1,nx,-nx})expand(r+d);
    }
    printf("Walkable grid at 6.25 cm: %d legal, %zu connected to start, %zu isolated\n",samples,visit.size(),samples-visit.size());
    if(visit.size()<samples*.995)fault("disconnected floor");
    std::map<int,int> issues;
    size_t inspected=0,vertices=0;
    for(auto batch:batches){
        if(batch.flags&(Leaves|Glow|Falling|Flying|Terrain))continue;
        if(batch.center.z-batch.half.z>11||batch.center.z+batch.half.z<-258||fabsf(batch.center.x)-batch.half.x>11.52f)continue;
        for(u32 i=batch.start;i<batch.start+batch.count;i+=3){
            V a=v[ix[i]].pos,b=v[ix[i+1]].pos,c=v[ix[i+2]].pos;
            float x0=min({a.x,b.x,c.x}),x1=max({a.x,b.x,c.x}),z0=min({a.z,b.z,c.z}),z1=max({a.z,b.z,c.z});
            if(x0>11||x1<-11.3f||z1<-257.38f||z0>10.7f)continue;
            ++inspected;
            if(z1< -165&&min({a.y,b.y,c.y})>Harbour+2.24f)continue;
            auto xindex=[](float x){return int((x+11)*rate+.5f);};
            auto zindex=[](float z){return int((z+257)*rate+.5f);};
            if(z1< -166){
                // Probe static geometry by its vertices and face interiors, including
                // vertical surfaces which have no projected area in the overhead test.
                for(auto t:{a,(a+b)*.5f,(a+b+c)/3.f}){
                    if(t.y<Harbour+.20f||t.y>Harbour+1.92f)continue;
                    vertices++;
                    int x=xindex(t.x),z=zindex(t.z);
                    int r=2;
                    for(int dz=-r;dz<=r;dz++)for(int dx=-r;dx<=r;dx++){
                        int u=x+dx,w=z+dz;
                        if(u<0||u>=nx||w<0||w>=nz||!grid[w*nx+u].linked)continue;
                        V2 q=point(u,w);
                        float dist=(q-t.xz()).len();
                        minEye=min(dist,minEye);
                        if(dist<.105f){
                            int key=int((t.z+259)*4)*64+int((t.x+12)*2);
                            if(!issues.count(key)&&issues.size()<41)
                                printf("  body overlap near (%.3f,%.3f), object (%.3f,%.3f,%.3f) material %u\n",q.x,q.y,t.x,t.y,t.z,v[ix[i]].normKind>>24);
                            issues[key]++;
                        }
                    }
                }
            }
            V2 e=(b-a).xz(),f=(c-a).xz();
            float area=cross(e,f);
            if(fabsf(area)<1.e-7f)continue;
            for(int z=max(0,zindex(z0));z<=min(nz-1,zindex(z1));z++)
              for(int x=max(0,xindex(x0));x<=min(nx-1,xindex(x1));x++){
                auto& cell=grid[z*nx+x];if(!cell.linked)continue;
                V2 p=point(x,z)-a.xz();
                float u=cross(p,f)/area,w=cross(e,p)/area;
                if(u<-.00002f||w<-.00002f||u+w>1.00002f)continue;
                float y=a.y+(b.y-a.y)*u+(c.y-a.y)*w;
                auto q=point(x,z);
                float h=footY(q.x,q.y);
                if(y<h+1.86f)cell.floor=max(cell.floor,y);
              }
        }
    }
    printf("Tested %zu solid faces, %zu street-level object samples, overlap groups %zu\n",inspected,vertices,issues.size());
    faults+=int(issues.size());int missing=0,high=0;
    float maxRaised=0;
    for(auto n:visit){
        auto q=point(n%nx,n/nx);
        float error=footY(q.x,q.y)-grid[n].floor;
        if(error>.089f){fault("gap",q,{},error);++missing;}
        if(error<-.197f){fault("obstruction",q,{},-error);++high;}
        maxGap=max(error,maxGap);
        maxRaised=max(-error,maxRaised);
    }
    printf("Ground holes %d, obstructions %d, max step down %.3fm, up %.3fm, surface faults %d\n",missing,high,maxGap,maxRaised,faults-orig);
}
int run(const std::filesystem::path& data){
    std::ifstream file(data,std::ios::binary);
    Header h{};file.read((char*)&h,sizeof(h));
    if(!file||h.version!=fileVersion||h.nv>15000000||h.ni>50000000||h.nb>100000||h.nboxes>100000)return 2;
    vector<Vertex> v(h.nv);vector<u32> ix(h.ni);vector<Batch> batches(h.nb);
    collider.blocks.resize(h.nboxes);
    auto read=[&](auto& a){file.read((char*)a.data(),sizeof(a[0])*a.size());};
    read(v);read(ix);read(batches);read(collider.blocks);
    if(!file)return 3;
    printf("Scene %u vertices, %u triangles, %u collision obstacles\n",h.nv,h.ni/3,h.nboxes);
    checkGround(v,ix,batches);
    journeys();
    edgePaths();
    printf("Result %s, total faults %d\n",faults?"FAIL":"PASS",faults);
    return faults?1:0;
}
}
int wmain(int argc,wchar_t** argv){
    if(argc!=2)return 4;
    return valley::qa::run(argv[1]);
}
