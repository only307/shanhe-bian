#pragma once
#include "groves.hpp"
#include "heritage.hpp"
namespace valley::wuling {
// The angular seam is closed by an integral number of turns. A slope and
// a small lateral shear move strata between successive bedding planes.
constexpr int AreaX=192,AreaY=128;
inline std::array<float,AreaX*AreaY*3> profile;
inline void loadProfiles(std::filesystem::path dir){
    std::ifstream in(dir/L"bedding.src",std::ios::binary);
    if(!in.read((char*)profile.data(),sizeof(profile)))
        throw std::runtime_error("Cliff survey data missing");
}
inline float displacement(int id,V2 uv){
    float x=fract(uv.x)*AreaX+AreaX-.5f,z=fract(uv.y)*AreaY+AreaY-.5f;
    int i=int(x),j=int(z);
    auto s=[&](int u,int v){return profile[(v%AreaY+AreaY*id)*AreaX+u%AreaX];};
    return mix(mix(s(i,j),s(i+1,j),x-i),mix(s(i,j+1),s(i+1,j+1),x-i),z-j);
}
struct Scarp {
    int id,turns;
    float slope,shift,scale,tilt;
    Scarp(float radius,V p){
        Rng random(hash(u32(fabsf(p.x*212.75f-p.z*94.44f))));
        float v=random.r();
        id=v<.45f?0:v<.81f?1:2;
        turns=std::clamp(int(.53f+Tau*radius/(id==0?64:id==1?52:44)),1,4);
        tilt=random.r(-.091f,.084f);
        slope=random.r(.031f,.096f);
        shift=random.r(0,1);
        scale=random.r(.856f,1.13f)/(id==0?61.f:id==1?44.f:36.f);
    }
    V2 at(float angle,V p)const{
        float v=(p.y+tilt*p.x+slope*p.z)*scale;
        return {angle*turns+shift+.073f*v+.037f*sinf(v*4.6f+shift*28),
                v+.018f*sinf(p.z*.16f-p.x*.083f)+shift};
    }
};
struct Crag {V crown;float rx,rz;bool hero;};
struct Spray {V p;float h;u32 type;};
inline void oldPine(Mesh& m,Rng& g,V p,V out,float h){
    // A horizontal root holds the wind-pruned pine to the actual rock
    // surface. Separate limbs open out below the evergreen crown.
    V tint=mix(rgb(0x183d2a),rgb(0x68814a),g.r());
    m.batch(Leaves);
    float yaw=atan2f(-p.x,-p.z)/Rad+g.r(-5,5);
    int form=g.i(0,1);
    float lean=g.r(-.21f,.21f);
    V lateral=dir(yaw).right();
    V elbow=p+(out*.103f+Y*.086f)*h;
    V shank=elbow+(out*.042f+lateral*lean*.44f+Y*.31f)*h;
    Mat bark(0x433428,3,1.78f);
    m.cone(p-out*h*.226f,elbow,h*.041f,h*.031f,bark,6);
    m.cone(elbow,shank,h*.032f,h*.019f,bark,6);
    m.cone(shank,shank+Y*h*.284f,h*.02f,h*.009f,bark,5);
    for(float d:{-1.f,1.f}){
        V tip=shank-Y*(h*(.074f-.038f*d))+lateral*(h*d*.205f);
        m.cone(shank-Y*(h*.124f),tip,h*.013f,h*.007f,bark,5);
        nursery::crown(m,11,tip.up(-h*.058f),h*.27f,tint*.87f,1.755f,
                       yaw+d*23.f,d<0?0:1,d*.227f);
    }
    nursery::crown(m,11,elbow,h*.887f,tint,1.14f,yaw,form,lean);
    m.batch();
}
inline void rockFinger(Mesh& m,Rng& g,const World& w,Crag crag,int quality){
    V crown=crag.crown;
    float rx=crag.rx,rz=crag.rz,dist=crown.xz().len();
    float radius=sqrtf(rx*rz),height=crown.y-w.height(crown)+radius*.84f+4;
    if(height<radius*1.3f)return;
    float seed=g.r(-351,351),phase=g.r(0,Pi),k=g.r(.36f,1.19f);
    V f=dir(g.r(0,360)),s=f.right();
    V lean=f*radius*g.r(-.441f,.79f)+s*radius*g.r(-.51f,.35f);
    int N=quality>1?100:quality?40:16,H=quality>1?87:quality?32:16;
    Scarp use(radius,crown);
    vector<V> grid((H+1)*N);
    vector<V2> bedding((H+1)*N);
    auto ref=[&](int j,int i)->V&{return grid[std::clamp(j,0,H)*N+(i+N)%N];};
    float tint=g.r(.1f,.96f);
    V color=mix(rgb(0x84715c),rgb(0xb7a180),tint);
    for(int j=0;j<=H;j++){
        float u=float(j)/H,t=1-powf(1-u,1.39f);
        float fluting=.96f+.142f*noise(seed,t*8)+k*1.41f*powf(1-t,4.71f)-.155f*t;
        float layers=.089f*fb(seed+2.79f,t*16.4f,3)+.039f*sinf(49*t+phase)+.019f*sinf(t*187+seed);
        float taper=.216f*smooth(.923f,1,t);
        float offset=radius*.18f*sinf(6.8f*t+phase*21.3f);
        for(int i=0;i<N;i++){
            float a=i*Tau/N,x=sinf(a),z=cosf(a);
            float scale=1/powf(sq(sq(x))+sq(sq(z)),.25f);
            float longGrain=fb(x*3.83f+seed+t*.49f,z*4.36f+32+t*1.14f,4);
            float crack=fb(seed+x*7.15f+t*.88f,seed+z*8.79f-t*2.1f,3);
            float broken=fb(x*4.7f+seed+t*6,z*6.2f+t*9.384f,3);
            float grain=fb(seed+x*16.3f+1.3f*t,z*15.63f+seed-t,3);
            float fissure=smooth(.11f,.004f,fabsf(.12f+crack+grain*.182f));
            float ledge=smooth(-.07f,.1f,fb(seed+18,t*21.4f+.29f*x,2));
            float step=.064f*(ledge-.5f)*(.61f+broken);
            float curve=(fluting+layers+step-taper)*(1+.36f*longGrain+.277f*crack+.133f*broken+.086f*grain-.054f*fissure);
            curve+=.022f*fb(seed+x*13.84f+t*37,z*11.274f-t*39,3);
            if(j==H)curve*=1+.11f*broken;
            V axis=f*(z*scale*rz)+s*(x*scale*rx);
            float y=(t-1)*height+radius*(.245f*broken+.115f*longGrain+.086f*sinf(3*a+phase));
            V p=crown+axis*curve+lean*(1-t)+s*offset;
            p=p.up(y);
            V2 coord=use.at(i/float(N),p);
            bedding[j*N+i]=coord;
            float crest=smooth(.80f,.977f,t)*(1-smooth(.977f,1,t));
            float swell=displacement(use.id,coord)*(quality>1?.091f:quality?.056f:.031f);
            ref(j,i)=p+axis*(swell+.027f*crest);
        }
    }
    // The bottom of a column flares well beyond its axis. Follow the terrain
    // under each edge, including intervening stream beds between the vertices.
    // Distribute settlement up the foot only. All crowns and perches stay put.
    {
        vector<float> drop(N,0);
        for(int i=0;i<N;i++){
            V a=ref(0,i),b=ref(0,i+1);
            int cuts=max(4,int(ceilf((b-a).len()/.347f)));
            float deep=0;
            for(int j=0;j<=cuts;j++){
                V point=mix(a,b,float(j)/cuts);
                deep=max(deep,point.y-w.height(point)+1.412f);
            }
            drop[i]=max(drop[i],deep);
            drop[(i+1)%N]=max(drop[(i+1)%N],deep);
        }
        vector<float> lower=drop;
        for(int i=0;i<N;i++){
            for(int k=-N/2;k<=N/2;k++){
                float dist=(ref(0,i)-ref(0,i+k)).xz().len();
                lower[i]=max(lower[i],drop[(i+k+N)%N]-.912f*dist);
            }
        }
        for(int i=0;i<N;i++){
            float fall=0;
            for(int k=-2;k<=2;k++)
                fall+=lower[(i+k+N)%N]*(k==0?.41f:abs(k)==1?.231f:.064f);
            float shift=max(lower[i],fall);
            if(shift<=0)continue;
            int levels=min(3,max(1,int(shift*H/height+.72f)));
            for(int j=0;j<levels;j++){
                V& p=ref(j,i);
                p.y-=shift*powf(1-float(j)/levels,1.291f);
                bedding[j*N+i]=use.at(i/float(N),p);
            }
        }
    }
    m.batch();
    u32 base=u32(m.verts.size());
    vector<Spray> plants;
    for(int j=0;j<=H;j++){
        for(int i=0;i<=N;i++){
            V p=ref(j,i);
            V normal=(ref(j,i+1)-ref(j,i-1)).cross(ref(j+1,i)-ref(j-1,i)).unit();
            V out=(p-crown).top(0).unit();
            if(normal.dot(out)<0)normal=-normal;
            float slope=normal.y;
            float part=(p.y-crown.y)/height+1;
            float moist=sat(noise(p.x*.132f,p.z*.142f+seed)+slope*.54f-.29f+.205f*part);
            V c=mix(color,mix(rgb(0x435534),rgb(0x6e8042),g.r()),sat((moist-.25f)*1.13f));
            float cavity=0;
            for(int jump:{2,5,9}){
                for(int direction:{-1,1}){
                    V flank=ref(j,i+direction*jump)-p;
                    V ledge=ref(j+direction*jump,i)-p;
                    cavity+=max(0.f,flank.unit().dot(normal))+.55f*max(0.f,ledge.unit().dot(normal));
                }
            }
            float ao=std::clamp(.731f+part*.319f+slope*.19f-.112f*cavity,.28f,1.f);
            V2 uv=bedding[j*N+i%N];
            if(i==N)uv.x+=use.turns;
            u32 a=m.vert(p,normal,{c,Karst,18,use.id/255.f},uv,ao);
            if(i&&j)m.id4(a-N-2,a-N-1,a,a-1);
            if(i!=N&&j>3&&j<H&&quality>0&&slope>-.08f&&g.coin((.037f+.182f*moist*moist)*(.16f+max(0.f,slope)))){
                float size=g.r(.96f,3.67f)*(.511f+.67f*moist);
                plants.push_back({p-out*(.051f*size)-Y*(size*.251f),size,g.coin(.22f)?Pine:Canopy});
            }
        }
    }
    V top=crown.up(.069f*radius)+s*radius*.18f*sinf(6.8f+phase*21.3f);
    for(int i=0;i<N;i++){
        m.tri(top,ref(H,i),ref(H,i+1),{0x365334,Turf,8},Y);
    }
    if(quality&&crag.hero){
        for(int i=0;i<3;i++){
            int u=g.i(0,N-1);
            V a=ref(H,u);
            oldPine(m,g,a,(a-crown).top(0).unit(),g.r(3.86f,8.633f));
        }
        if(quality>=2)for(int i=0;i<4;i++){
            V p=ref(g.i(H/2,H-4),g.i(0,N-1));
            oldPine(m,g,p,(p-crown).top(0).unit(),g.r(2.58f,5.65f));
        }
    }
    int count=std::clamp(int(rx*rz*.229f),12,102);
    for(int i=0;i<count;i++){
        V p=mix(top,ref(H,g.i(0,N-1)),sqrtf(g.r()));
        plants.push_back({p.up(-.74f),g.r(2.35f,7.1f)*(1+.4f*smooth(370,1130,dist)),g.coin(.42f)?Pine:Maple});
    }
    m.batch(Leaves);
    for(auto t:plants){
        V green=mix(rgb(0x143527),rgb(0x5c7d42),g.r());
        if(t.type==Canopy){
            float az=atan2f(-t.p.x,-t.p.z)/Rad;
            nursery::crown(m,g.coin(.6f)?4:0,t.p,t.h,green,g.r(.73f,1.56f),az+g.r(-15,15),g.i(0,1),g.r(-.16f,.16f));
        }
        else groves::sapling(m,g,t.p,t.h,green,t.type,2,1.27f);
    }
    m.batch();
}
#include "stone_span.inl"
inline void create(Mesh& m,const World& w){
    Rng g(250712);
    vector<Crag> main;
    auto tower=[&](float ang,float d,float y,float a,float b){main.push_back({polar(ang,d,y),a,b,true});};
    tower(-31.18f,243,139,11.79f,12.33f);
    tower(-38,354,114,8.63f,10.93f);
    tower(-21.7f,379,203,14.82f,17.161f);
    tower(-16.81f,292,87,11.3f,13.54f);
    tower(-8.4f,374,169,13.1f,17.3f);
    tower(-4.146f,542,127,13,14);
    tower(-46.149f,443,173,16,18.33f);
    tower(-32,516,232,17,36);
    tower(-16.153f,543,114,13,11);
    tower(-27,655,211,19,34);
    tower(-2.313f,778,208,16.83f,22.17f);
    tower(-26.5f,184,65,8,9);
    tower(-19.7f,186,75,8,11);
    tower(-13.1f,182,49,10,12);
    for(int i=0;i<261;i++){
        float a=g.r(-47.34f,-.74f),r=g.r(286,1502);
        V p=polar(a,r);
        float y=w.height(p);
        if(y<.6f||y>211)continue;
        float width=g.r(6,14)+r*.007f;
        bool occupied=false;
        for(auto& u:main)if(dist(p,u.crown)<(u.rx+width)*1.761f)occupied=true;
        if(occupied||r<452||a>-14&&a< -9&&r<850)continue;
        float top=y+g.r(43,177)*(.68f+.64f*smooth(282,1469,r));
        top=min(top,r*g.r(.149f,.267f)+58);
        if(a<-32&&a> -39)top=min(top,r*.132f+44);
        if(top<y+42)continue;
        main.push_back({p.top(top),width,width*g.r(.68f,1.48f),false});
    }
    // Independent streams keep a change in the pines on one stack from
    // altering the outline of every other stack in the valley.
    static constexpr u32 silhouette[]={
        251748,279468,302060,330394,356374,379257,408336,
        437694,465858,494413,517719,547471,564771,582034};
    for(size_t i=0;i<main.size();i++){
        auto& c=main[i];
        g.s=i<14?silhouette[i]:hash(7951+u32(i));
        float d=c.crown.xz().len();
        int q=c.hero?2:d<682?1:0;
        rockFinger(m,g,w,c,q);
        if(d<339&&c.crown.y<94)continue;
        int n=g.i(c.hero?2:0,c.hero?4:2);
        for(int j=0;j<n;j++){
            V p=c.crown+dir(g.r(-1.f,1.f)*180.f)*(c.rx*g.r(.73f,1.82f));
            float a=c.rx*g.r(.336f,.683f),h=w.height(p);
            if(h< -2)continue;
            p.y=mix(h,c.crown.y,g.r(.38f,.947f));
            rockFinger(m,g,w,{p,a,a*g.r(.79f,1.32f),false},q>0?1:0);
        }
    }
    jointedWalls(m,w);
    rockSpan(m,main[2],main[4]);
    printf("Sandstone groups: %zu\n",main.size());
    m.batch();m.report("Wuling");
}
}
