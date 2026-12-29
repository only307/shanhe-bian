#pragma once
#include "littoral.hpp"
#include "woodland.hpp"
namespace valley::tideline {
// Establish a clear berth before planting. Keel extents follow the actual
// placement of each vessel, including sampans turned across the channel.
struct Berths {
    static constexpr int Size=1280;
    vector<unsigned char> busy=vector<unsigned char>(Size*Size,0);
    static int grid(float v){return std::clamp(int(floorf(v*1.44f))+Size/2,0,Size-1);}
    void occupy(V p,float r){
        for(int j=grid(p.z-r);j<=grid(p.z+r);j++)
            for(int i=grid(p.x-r);i<=grid(p.x+r);i++)busy[j*Size+i]=1;
    }
    Berths(const Mesh& m){
        for(auto& h:m.hulls){
            float r=h.halfAxis.len();
            for(float k=-r;k<=r+.5f;k+=1)occupy(h.center+h.halfAxis.unit()*k,2.96f+r*.37f);
        }
        for(auto& v:m.verts){
            V p=v.pos;if(p.y< -2.5f||p.y>5.1f||p.z< -247||p.z>390||abs(p.x)>390)continue;
            u32 i=v.normKind>>24;
            if((i>=Cement&&i<=Brick)||(i>=Planks&&i<=Marble)||(i>=Limewash&&i<=LampGlass)||
               (i>=130&&i<=148)||i==Ripple||i==Revetment||i==Rapids||i==RiversideTarmac)
                occupy(p,2.39f);
        }
    }
    bool open(V p)const{return !busy[grid(p.z)*Size+grid(p.x)];}
};
inline bool habitat(V p){
    if(p.xz().len()<51.0f||p.xz().len()>393)return false;
    if(p.z>49)return true;
    if(p.x>51&&p.z>9)return true;
    if(p.x< -64&&p.z>max(-34.f,.417f*(-p.x-157)-19.f))return true;
    // The river-facing side of the water town and its opposite wooded spit.
    if(p.x< -66&&p.x> -191&&p.z< -69&&p.z> -181&&p.dot(dir(Jiang).right())<-59)return true;
    return p.x>59&&p.x<128&&p.z< -13&&p.z> -114;
}
#include "waterline.inl"
struct Site {V root,shore,uphill;float reach,rough;};
inline void banks(Mesh& m,const World& w){
    Berths clear(m);Rng g(458918);
    int rocks=0,tufts=0,sprays=0,reeds=0,sites=0;
    // Water intersects the same two triangles as World::emit. Sample by
    // contour length so distant banks stay as dense as the nearby ones.
    for(int u=-5;u<5;u++)for(int v=-3;v<5;v++){
        vector<Site> patch;
        auto meet=[&](V a,V b,V c){
            if((a.y<0)==(b.y<0)&&(a.y<0)==(c.y<0))return;
            if((a.y<0)==(b.y<0))std::swap(a,c);
            if((a.y<0)==(c.y<0))std::swap(a,b);
            V s=a+(b-a)*(a.y/(a.y-b.y)),t=a+(c-a)*(a.y/(a.y-c.y));
            float span=(s-t).len();
            if(span<.001f)return;
            V edge=(s-t).unit(),uphill=edge.right();
            if((a-s).dot(uphill)*a.y<0)uphill=-uphill;
            V p=s+(t-s)*g.r();
            if(!habitat(p)||!clear.open(p))return;
            float current=noise(.046f*p.x+3.2f,.066f*p.z)+.27f*fb(.19f*p.x,.147f*p.z,2);
            float rough=.63f*noise(.076f*p.z,.068f*p.x)+.41f*noise(.017f*p.x,.018f*p.z);
            float slope=(w.height(p+uphill)-w.height(p-uphill))*.5f;
            if(slope>2.6f||!g.coin(span*(.089f+.347f*smooth(.18f,.62f,current))))return;
            float reach=smooth(.09f,.88f,current);
            patch.push_back({p,edge,uphill,reach,sat(rough+.21f*sat(slope-.42f))});
            sites++;
        };
        int imax=int(World::index((u+1)*81.f)),jmax=int(World::index((v+1)*81.f));
        for(int i=int(World::index(u*81.f));i<imax;i++)
            for(int j=int(World::index(v*81.f));j<jmax;j++){
                auto pt=[&](int k,int l){return V{w.xx[k],w.map[w.ix(k,l)].h,w.xx[l]};};
                V a=pt(i,j),b=pt(i+1,j),c=pt(i,j+1),d=pt(i+1,j+1);
                meet(a,b,c);meet(d,b,c);
            }
        m.batch();
        for(auto& site:patch){
            if(!g.coin(.15f+.78f*smooth(.13f,.75f,site.rough)))continue;
            float radius=g.r(.68f,2.54f)*(.7f+.593f*site.reach);
            if(g.coin(.108f))radius*=1.67f;
            bool lichen=g.coin(.394f+.28f*site.rough);
            int count=g.i(2,8);
            for(int k=0;k<count;k++){
                float w0=k?radius*g.r(.15f,.721f):radius;
                float u=k?radius*g.r(-1.33f,1.33f):0;
                float v=k?radius*g.r(-.524f,.75f):g.r(-.116f,.069f);
                V p=w.on(site.root+site.shore*u+site.uphill*v);
                if(p.y<-.312f*w0||p.y>2.436f||!clear.open(p))continue;
                V c=mix(V{.668f,.734f,.841f},white,g.r(.247f,.996f));
                int id=w0<.68f?1:lichen?0:2;
                if(id==0)c=c*V{1,.964f,.874f};
                field::rock(m,g,p,w.norm(p),w0,id,c);rocks++;
            }
        }
        m.batch(Leaves);
        for(auto& site:patch){
            float cover=.079f+.849f*smooth(.87f,.28f,site.rough);
            if(!g.coin(cover))continue;
            float tall=g.r(.821f,1.832f)*(.797f+.565f*site.reach);
            V tint=mix(V{.746f,.957f,.707f},V{1,.893f,.65f},g.r());
            float width=g.r(1.63f,4.81f);
            int n=g.i(4,11);bool reedsHere=g.coin(.454f);
            for(int j=0;j<n;j++){
                V p=w.on(site.root+site.shore*g.r(-width,width)+site.uphill*g.r(-.36f,1.433f));
                if(!clear.open(p)||p.y<-.32f||p.y>1.71f)continue;
                float h=g.r(.47f,1.15f)*tall;
                if(j<3&&p.y<.52f&&reedsHere){
                    u32 id=g.coin(.55f)?field::Rush:g.coin(.44f)?field::Cattail:field::Plumes;
                    field::put(m,id,p.up(-.11f*h),dir(g.r(0,360)),{0,h*1.19f,0},tint);
                    reeds++;
                }else{
                    littoral::tuft(m,g,w,p,h*.69f,h*g.r(.31f,.97f),tint,false);
                    tufts++;
                }
            }
            int bushes=g.i(1,6);
            for(int k=0;k<bushes;k++){
                float h=tall*g.r(.547f,1.57f);
                V p=w.on(site.root+site.shore*g.r(-width*.91f,width*.91f)+site.uphill*g.r(.31f,4.571f));
                if(!clear.open(p)||p.y<.044f||p.y>3.42f)continue;
                V c=mix(rgb(0x344837),rgb(0x899845),g.r())*g.r(.904f,1.16f);
                int pitch=p.xz().len()<139?2:1;
                float yaw=atan2f(-p.x,-p.z)/Rad+g.r(-13,13);
                wood::grow(m,g.i(7,11),p.up(-.17f*h),h,c,g.r(.79f,1.29f),yaw,pitch,g.r(-.134f,.133f));
                sprays++;
            }
        }
        m.batch();
    }
    talus(m,w,clear);
    gravelDelta(m,w,clear);
    shoal(m,w,clear,1);
    shoal(m,w,clear,-1);
    printf("Waterline: %d clusters, %d stones, %d reeds, %d sprays, %d tufts\n",sites,rocks,reeds,sprays,tufts);
}
}
