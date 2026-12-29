#pragma once
#include "groves.hpp"
#include "models.hpp"
namespace valley::steppe {
const Mat pale(0xf3e8d3,Felt,2.29f),cord(0x68402f,Grain),belt(0x99382a,Braid,1.37f),ink(0x21202a),night(0x285474,Braid,1.37f);
inline void chimney(Mesh& m,V p,float brightness){
    // A conservative integration surface for a drifting world-space column.
    m.batch(Glow|NoCast|Unreflected);
    V face=(-p.top(0)).unit(),side=face.right();
    V a=p-Y*3.72f-side*11.7f,b=side*23.4f,c=Y*24;
    u32 first=(u32)m.verts.size();
    Mat steam({brightness,p.y-floorf(p.y),.412f},Hearth,1,floorf(p.y)/255.f);
    for(auto q:{a,a+b,a+b+c,a+c})m.vert(q,face,steam,p.xz());
    m.id4(first,first+1,first+2,first+3);
    m.batch();
}
#include "felt.inl"
// Half-extents in metres in the local horizontal frame of an animal.
struct Grazer { V p,f;float radius,depth,height; };
inline vector<Grazer> flock;
inline vector<V> patches;
struct Threshold {V p,f;float strength;};
inline vector<Threshold> thresholds;
#include "gestures.inl"
#include "grazing.inl"
inline void create(Mesh& m,const World& w,const std::filesystem::path& folder){
    const grazing::Distribution survey(folder);
    gestures.read(folder);
    Rng g(41093);
    flock.clear();patches.clear();thresholds.clear();
    V f=dir(Pasture),r=f.right();
    auto site=[&](float d,float x){return w.on(f*d+r*x);};
    int camps=0;
    vector<V> plumes;
    for(auto t:pitches){
        V p=site(t.x,t.y);float lo=p.y,hi=p.y;
        for(int k=0;k<16;k++){
            float y=w.height(p+dir(22.5f*k)*4.55f*t.z);
            lo=min(lo,y);hi=max(hi,y);
        }
        if(hi-lo>3.35f||lo<1)continue;
        w.clear(p,9.1f);
        V view=dir(Pasture+g.r(143,215));
        if(camps==0||camps==2||camps==7){
            float size=t.z*.92f;
            V centre=p.top(hi-.032f);
            V exhaust=summerTent(m,w,centre,view,size,hi-lo,camps);
            if(camps!=2){
                plumes.push_back(exhaust);
                thresholds.push_back({centre+view*(size*4.39f),view,.31f});
            }
        }else{
            constexpr float scale[9]={1,.843f,1,.866f,.902f,.783f,.931f,1,.845f};
            constexpr float bearing[9]={0,129,0,204,167,145,221,0,169};
            float size=t.z*scale[camps];
            view=dir(Pasture+bearing[camps]);
            V centre=p.top(hi-.039f);
            V exhaust=yurt(m,w,centre,view,size,hi-lo,camps);
            if(camps==3||camps==6)plumes.push_back(exhaust);
            if(camps==3||camps==6||camps==8)
                thresholds.push_back({centre+view*(4.68f*size),view,camps==6?.868f:.42f});
            // Logs and a stool by the entrance are kept within each level pad.
            V seat=w.on(centre+view*4.12f*size+view.right()*3.15f*size);
            m.pole(seat.up(-.64f),1.19f,.311f,cord,9);
            for(int j=0;j<5;j++){
                V log=seat+view*(-2.11f+.29f*(j%3))+Y*(.12f+.279f*int(j/3));
                V a=(view*.63f+view.right()*.83f).unit();
                log+=view.right()*1.17f;
                float dy=.106f+.246f*int(j/3);
                m.tube(w.on(log-a*.68f,dy),w.on(log+a*.68f,dy),.157f,Mat(0x614131,Bark),7);
            }
        }
        camps++;
    }
    m.batch();
    for(auto p:plumes)chimney(m,p,.791f+.209f*noise(p.x,p.z));
    for(float side:{1.f,-1.f}){
        V last;
        for(int j=0;j<=25;j++){
            float d=side>0?169+j*2.96f:221+j*3.47f;
            float u=side>0?66.52f+7.93f*sinf(.193f*j):(-87+4.13f*cosf(.239f*j));
            V p=site(d,u);
            m.pole(p.up(-.36f),1.881f+.092f*cosf(j*6.173f),.082f,cord,5);
            if(j>0&&j!=13)for(float k:{.512f,1.175f})m.tube(last.up(k),p.up(k),.058f,cord,4,false);
            last=p;
        }
    }
    vector<V> placed;
    int lambs=0,horses=0,plot=0;
    for(auto c:{V{147,29,37},V{204,-48,44},V{235,-15,19},V{311,82,12},V{306,-68,24},V{191,46,-7},V{223,-69,-5},V{264,-20,-6}}){
        bool equine=c.z<0;
        V ctr=site(c.x,c.y);
        w.clear(ctr,equine?16.f:24.f);
        patches.push_back(ctr.top(equine?12.6f:20.12f));
        int target=int(fabsf(c.z)),num=0;
        if(!equine){
            grazing::set(m,w,survey,plot++,ctr,f,r,target,placed);
            lambs+=target;m.batch();continue;
        }
        float heading=g.r(-90,40);
        for(int j=0;j<target*53&&num<target;j++){
            float x=g.r(-1,1),y=g.r(-1,1);
            V p=site(c.x+17*x,c.y+y*14+x*5);
            if(grazing::fence(p,f,r))continue;
            if(sq(x)+sq(y)>1||p.y<1.2f||w.norm(p).y<(equine?.948f:.905f))continue;
            bool clash=false;
            for(auto q:placed)if(dist(p,q)<(equine?4.86f:2.56f)){clash=true;break;}
            for(auto q:w.clearings)if(q.y<10&&dist(p,q)<q.y+.61f)clash=true;
            if(clash)continue;
            V dir0=dir(heading+g.r(-54,54));
            grazer(m,g,w,p,dir0,g.r(1.167f,1.39f),true);
            if(equine)horses++;else lambs++;
            placed.push_back(p);num++;
        }
        m.batch();
    }
    m.batch();
    grazing::homebound(m,w,f,r);
    printf("Summer pasture: %d tents, %d sheep, %d horses\n",camps,lambs,horses);
    m.report("steppe");
}
}
