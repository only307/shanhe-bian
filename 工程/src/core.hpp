#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>
#include <cstdio>
#include <cstdint>
#include <cstring>
#include <cstdlib>
#include <string>
#include <stdexcept>
#include <limits>
#include <chrono>

namespace valley {
using std::vector;
using std::min;
using std::max;
using u32=uint32_t;
using u8=uint8_t;
constexpr float Pi=3.14159265358979323846f, Rad=Pi/180.f, Tau=Pi*2;
inline float sat(float x){return max(0.f,min(1.f,x));}
inline float sq(float x){return x*x;}
inline float fract(float x){return x-floorf(x);}
inline float cubic(float x){return x*x*(3-2*x);}
inline float smooth(float a,float b,float x){return cubic(sat((x-a)/(b-a)));}
template<class T> inline T mix(T a,T b,float t){return a+(b-a)*t;}
struct V2 {
    float x=0,y=0;
    V2 operator+(V2 b)const{return {x+b.x,y+b.y};}
    V2 operator-(V2 b)const{return {x-b.x,y-b.y};}
    V2 operator-()const{return {-x,-y};}
    V2 operator*(float b)const{return {x*b,y*b};}
    V2 operator/(float b)const{return *this*(1/b);}
    V2 &operator+=(V2 b){return *this=*this+b;}
    float dot(V2 b)const{return x*b.x+y*b.y;}
    float len()const{return sqrtf(x*x+y*y);}
    V2 unit()const{return *this/max(len(),1.e-10f);}
};
struct V {
    float x=0,y=0,z=0;
    V operator+(V b)const{return {x+b.x,y+b.y,z+b.z};}
    V operator-(V b)const{return {x-b.x,y-b.y,z-b.z};}
    V operator-()const{return {-x,-y,-z};}
    V operator*(float b)const{return {x*b,y*b,z*b};}
    V operator*(V b)const{return {x*b.x,y*b.y,z*b.z};}
    V operator/(float b)const{return *this*(1/b);}
    V& operator+=(V b){return *this=*this+b;}
    V& operator-=(V b){return *this=*this-b;}
    float dot(V b)const{return x*b.x+y*b.y+z*b.z;}
    V cross(V b)const{return {y*b.z-z*b.y,z*b.x-x*b.z,x*b.y-y*b.x};}
    float len()const{return sqrtf(dot(*this));}
    V unit()const{return *this/max(len(),1.e-12f);}
    V2 xz()const{return {x,z};}
    V up(float d)const{return {x,y+d,z};}
    V top(float h)const{return {x,h,z};}
    V right()const{return {z,0,-x};}
};
struct V4 {float x,y,z,w;};
constexpr V X{1,0,0},Y{0,1,0},Z{0,0,1},white{1,1,1};
inline V dir(float degrees){float a=Rad*degrees;return {sinf(a),0,cosf(a)};}
inline V polar(float deg,float d,float y=0){return (dir(deg)*d).up(y);}
inline V at(float a,float d,float s,float h=0){V n=dir(a);return n*d+n.right()*s+Y*h;}
inline u32 hash(u32 a){
    a^=a>>16; a*=0x7feb352du; a^=a>>15; a*=0x846ca68bu; return a^(a>>16);
}
inline float rand01(unsigned n){return (hash(n)>>8)*(1.f/16777216.f);}
struct Rng {
    u32 s;
    explicit Rng(u32 i=13921):s(i){}
    float r(float a=0,float b=1){return mix(a,b,rand01(++s));}
    int i(int a,int b){return a+int((b-a+1)*r());}
    bool coin(float p=.5f){return r()<p;}
    V unit(){float a=r(0,Tau),h=r(-1,1),r0=sqrtf(1-h*h);return {sinf(a)*r0,h,cosf(a)*r0};}
};
inline float lattice(int x,int y){return rand01(u32(x)*0x8da6b343u+u32(y)*0xd8163841u);}
inline float noise(float x,float y){
    int i=(int)floorf(x),j=(int)floorf(y);
    float s=cubic(x-i),t=cubic(y-j);
    return mix(mix(lattice(i,j),lattice(i+1,j),s),mix(lattice(i,j+1),lattice(i+1,j+1),s),t);
}
inline float fb(float x,float z,int n=5,float f=.51f){
    float a=1,h=0,m=0;
    for(int i=0;i<n;++i){
        h+=(noise(x,z)*2-1)*a; m+=a; a*=f;
        float q=1.64f*x+1.27f*z+7.28f;
        z=1.64f*z-1.27f*x+11.1f; x=q;
    }
    return h/m;
}
inline V rgb(u32 c){return V{float(c>>16&255),float(c>>8&255),float(c&255)}/255.f;}
inline u32 byte(float x){return u32(sat(x)*255+.5f);}
inline u32 pack(V v,u32 k=255){return byte(v.x)|(byte(v.y)<<8)|(byte(v.z)<<16)|(min(255u,k)<<24);}
inline V unpack(u32 a){return V{float(a&255),float(a>>8&255),float(a>>16&255)}/255.f;}
constexpr float Harbour=4.25f, Summit=57.5000f, Start=-241.3f, Ramp=-168.f;
constexpr float Radius=2.8400f, Mouth=-2.4883f, Scale=Radius/10.5f, StreetEnd=-257.f;
constexpr float SunYaw=64, SunAlt=8.7f;
inline V sunDir(){return dir(SunYaw).up(tanf(SunAlt*Rad)).unit();}
// Integrate a constant grade with short, tangent-continuous easements at each end.
inline float rise(float l,float r,float t,float edge=5){
    float u=std::clamp(t-l,0.f,r-l),len=r-l;
    if(u<edge) return .5f*u*u/edge/(len-edge);
    if(len-u<edge)return 1-.5f*sq(len-u)/edge/(len-edge);
    return (u-edge*.5f)/(len-edge);
}
inline float deckY(float z){
    return Harbour+(Summit-Harbour)*(.49f*rise(Ramp,-95,z)+.51f*rise(-84,Mouth,z));
}
inline float lift(float r){return 0.1270f*(1-rise(1.18f,9.97f,r/Scale,.94f));}
inline float footY(float x,float z){return deckY(z)+lift(sqrtf(x*x+z*z));}
inline float deckW(float z){
    return 2.44f+1.44f*smooth(-157,-168,z)+3.6f*smooth(12,4,fabsf(z+89.5f))
             -1.1080f*smooth(-23,Mouth-.6f,z);
}
inline float slope(float z){return (deckY(z+.06f)-deckY(z-.06f))/.12f;}
// A common survey for the geometry compiler and the run-time point lights.
inline float bridgeStation(float t){return Ramp+158*t+(Mouth+10.f)*max(0.f,(t-.55f)/.45f);}
inline float railCrest(float z){return mix(.98f,.59f,smooth(-44,-11,z))-.357f*smooth(13,5.6f,fabsf(z+89.5f));}
inline bool hasLamp(int k){return (k%6==0&&k!=36&&k!=42)||k==34||k==40||k==45||k==80;}
inline V4 bridgeLight(int k){
    float z=bridgeStation(k/80.f);
    float size=k==0?.413f:(k>=72?.186f:.281f);
    return {deckW(z),deckY(z)+(k==0?2.42f:railCrest(z))+.105f+size*.68f,z,size};
}
struct ActiveBox {float left,right,back,front;};
struct Collider {
    vector<ActiveBox> blocks;
    static constexpr float player=.32f;
    // The street and both bridge landings have compatible edge positions and
    // tangents. An orthogonal projection avoids acceleration along a widening bend.
    static constexpr float circle=Radius-.35f;
    static float join(){return -sqrtf(sq(circle)-sq(deckW(Mouth)-.36f));}
    static float edge(float z,int side){
        if(z<Ramp)return side<0?mix(-10.701f,-3.52f,smooth(-181,Ramp,z)):2.89f;
        float w=deckW(z)-.36f;
        if(side<0)return -w;
        return w-.63f*smooth(-161,Ramp,z);
    }
    static float extent(float z){
        if(z>join())return sqrtf(max(0.f,sq(circle)-z*z));
        return edge(z,1);
    }
    V2 project(V2 v)const{
        float seam=join();
        if(v.y>=seam){
            float length=v.len();
            if(length<=circle)return v;
            return v*(circle/length);
        }
        V2 p{v.x,max(StreetEnd,v.y)};
        int side=p.x<0?-1:1;
        float b=edge(p.y,side);
        if((p.x-b)*side<=0)return p;
        if(p.y>seam-1.15f){
            V2 boundary{b,p.y};
            V2 radial=p*(circle/p.len());
            if(radial.y>seam&&(p-radial).len()<(p-boundary).len())return radial;
            return boundary;
        }
        float z=p.y;
        for(int j=0;j<4;j++){
            float dx=(edge(z+.024f,side)-edge(z-.024f,side))/.048f;
            if(fabsf(dx)<.00001f)break;
            z=std::clamp(z+((p.y-z)+(p.x-edge(z,side))*dx)/(1+dx*dx),StreetEnd,seam);
        }
        return {edge(z,side),z};
    }
    bool blocked(V2 p)const{
        if(p.y>=Ramp+1)return false;
        for(const auto& b:blocks)
            if(p.x>b.left-player&&p.x<b.right+player&&p.y>b.back-player&&p.y<b.front+player)return true;
        return false;
    }
    V2 slide(V2 v,V2 dest)const{
        V2 t=project(dest);
        if(v.y>join()&&dest.y>join()&&dest.dot(dest)>sq(circle)){
            V2 d=dest-v;
            // Walk up to the rim along the heading when approaching nearly head-on.
            // Otherwise the curvature would keep turning a stopped character sideways.
            if(d.dot(v)>.992f*d.len()*v.len()){
                float a=d.dot(d),b=v.dot(d),c=v.dot(v)-sq(circle);
                float disc=b*b-a*c;
                if(a>0&&disc>0)t=v+d*sat(-c/(b+sqrtf(disc)));
            }
        }
        if(t.y>=Ramp+1)return t;
        for(int pass=0;pass<3;pass++){
            bool hit=false;
            for(const auto& b:blocks){
                float x0=b.left-player,x1=b.right+player,z0=b.back-player,z1=b.front+player;
                if(t.x<=x0||t.x>=x1||t.y<=z0||t.y>=z1)continue;
                hit=true;
                bool fromX=v.x<=x0||v.x>=x1;
                bool fromZ=v.y<=z0||v.y>=z1;
                float bx=(v.x<=x0)?x0:x1,bz=(v.y<=z0)?z0:z1;
                if(fromX&&(!fromZ||fabsf((bx-v.x)*(t.y-v.y))>=fabsf((bz-v.y)*(t.x-v.x))))t.x=bx;
                else if(fromZ)t.y=bz;
            }
            if(!hit)return t;
            t=project(t);
        }
        return blocked(t)?v:t;
    }
    V2 travel(V2 v,V2 d)const{
        int n=1+int(d.len()/.047f);
        d=d/float(n);
        float limit=d.len()*1.001f+.000009f;
        for(int k=0;k<n;++k){
            V2 target=slide(v,v+d);
            // At a concave junction either boundary can be closest. Even when
            // the closest one changes, a single step cannot exceed its budget.
            if((target-v).len()>limit){
                float lo=0,hi=1;
                V2 best=v;
                for(int it=0;it<9;it++){
                    float u=(lo+hi)*.5f;
                    V2 test=slide(v,v+d*u);
                    if((test-v).len()<=limit){best=test;lo=u;}else hi=u;
                }
                target=best;
            }
            v=target;
        }
        return v;
    }
};
struct Camera {
    V eye{};
    float yaw=0,pitch=0,fov=62;
    V front()const{return dir(yaw)*cosf(pitch*Rad)+Y*sinf(pitch*Rad);}
    V right()const{return dir(yaw).right();}
    V up()const{return front().cross(right());}
};
struct Walker {
    V2 p{.14f,Start};
    float yaw=0,pitch=2.35f,fov=62,foot=0,weight=0;
    V2 velocity{};
    float field()const{return mix(62.f,55.2f,smooth(-81.f,-14.f,p.y));}
    void update(const Collider &c,float dt,V2 input,float turn,float look,bool fast,bool slow,bool zoom){
        yaw=std::remainder(yaw+turn,360.f);
        pitch=std::clamp(pitch+look,-86.f,86.f);
        fov=mix(fov,zoom?31.f:field(),1-expf(-dt*10));
        V f=dir(yaw);
        V2 want=(f*input.y+f.right()*input.x).xz();
        want=want*( (fast?6.6f:(slow?1.17f:2.45f))/max(1.f,want.len()) );
        velocity=mix(velocity,want,1-expf(-dt*(input.len()<.01f?22:16)));
        if(velocity.len()<.0001f)velocity={};
        V2 travel=velocity*dt; travel.y/=sqrtf(1+sq(slope(p.y)));
        V2 last=p;p=c.travel(p,travel);
        float l=sqrtf(sq((p-last).len())+sq(footY(p.x,p.y)-footY(last.x,last.y)));
        foot+=l*(fast?2.04f:slow?4.17f:3.23f);
        weight=mix(weight,sat(l/(max(.0001f,dt)*2.8f)),1-expf(-dt*12));
    }
    Camera camera()const{
        float amt=weight*smooth(38,62,fov);
        return {V{p.x,footY(p.x,p.y)+1.625f+.016f*amt*sinf(foot*2),p.y}+dir(yaw).right()*(.011f*amt*sinf(foot)),yaw,pitch,fov};
    }
};
// Files contain only fixed layout records. Changing vertex formats requires rebuilding the world.
struct Vertex { V pos; u32 normKind,albedo; V2 tex; u32 irradiance; };
static_assert(sizeof(Vertex)==32);
struct Batch {V center,half; u32 start,count,flags;};
enum :u32 {Leaves=1, Unreflected=2, Small=4, NoCast=8, Terrain=16, Interior=32, Short=64, Glow=128, Vehicle=256, Flying=512, Falling=1024, Survey=2048, PearlTower=4096, ShanghaiTower=8192, FinancialCentre=16384, Jinmao=32768, Downtown=65536, Traffic=131072, FixedMesh=262144, Soaring=524288, BridgeRail=1048576, Windscreen=2097152};
enum Kind :u32 {
    Plain=0, Turf=1, Asphalt=2, Bark=3, Cement=4, Paving=5, Plaster=6, Brick=7, 
    Scree=8, Cliff=9, Grain=10, Sand=11, Planks=12,
    Metal=13, Glass=14, Shine=15, Sign=16, LightSign=17, Car=18, Marble=19,
    Leaf=20, Fir=21, Canopy=22, Grass=23, Reed=24, Flowers=25,
    Ground=26, Granite=27, Dune=28, Snow=29, Karst=30, Limestone=31,
    Windows=32, RoofTile=33, Solar=34, Ripple=35, Gilt=36, RippleLight=37, Sail=38, Bird=39,
    Paper=40, Vine=41, Halo=42, Flag=43, Flock=44, Moss=45, Glazing=46, Elm=47, Maple=48, Pine=49, Fallen=50,
    Limewash=177, Quay=178, Slate=179, OldTimber=180, Lattice=181, Rampart=182,
    Parapet=183, Lantern=184, Pewter=185, Purlin=186, Carved=187, Canvas=188, LampGlass=189,
    Curtain=198, Ruby=199, Ribbon=200, Crown=201, Bund=202, Beacons=203, Glint=204, WindowLit=205,
    MovingPaint=206, MovingGlass=207, RunningLight=208, MovingAlloy=209, RollingTire=210, RiversideTarmac=211, PaintedTruss=212, LanternPost=213, CedarWalk=214, RedUrushi=215, InsetStone=216, WeatheredBronze=217, Brass=218, LampSilk=219, BeadedRope=220, Filigree=221, Apartment=228, Revetment=235, Rapids=236, Felt=237, Braid=238, Hearth=239, GildedTile=250, Fisher=251, Basketwork=252, Estuary=254, Stock=255
};
struct Header { u32 version,nv,ni,nb,nboxes; };
constexpr u32 fileVersion=0x42564708;
struct Light {V p,color;float radius;};
constexpr int LX=112,LY=48,LZ=416;
constexpr int VX=352,VY=76,VZ=294;
const V lightMin{-22,-1,-264},lightSize{32,16,112};
}
