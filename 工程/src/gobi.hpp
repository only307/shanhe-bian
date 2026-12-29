#pragma once
#include "land.hpp"
#include "littoral.hpp"
#include <filesystem>
#include <fstream>
#include <numeric>
namespace valley::gobi {
// A local drainage map on the eastern half of the shared valley. Pixels are
// half a metre apart. No material, tree or mesh is changed at run time.
struct Wash {
    static constexpr int W=1024,H=512,N=W*H;
    struct Flood {u8 bed,grain;};
    vector<Flood> braid=vector<Flood>(N);
    vector<u32> texels=vector<u32>(N);
    explicit Wash(const std::filesystem::path& f){
        std::ifstream stream(f/L"deposits.src",std::ios::binary);
        if(!stream.read((char*)braid.data(),N*sizeof(Flood)))throw std::runtime_error("Missing Yumen soil sample");
    }
    static int cell(float x,float z){
        int i=std::clamp(int((x-80)*2),0,W-1),j=std::clamp(int((z+128)*2),0,H-1);
        return i+W*j;
    }
    static V point(int i){return {80.25f+.5f*(i%W),0,-127.75f+.5f*(i/W)};}
    static float trail(V p){
        V f=dir(Oasis);
        float s=p.dot(f.right());
        float q=150+9.24f*sinf(s*.065f)+s*.245f+1.24f*sinf(s*.184f);
        return hypotf(p.dot(f)-q,max(0.f,max(-47.f-s,s-84.f)));
    }
    static float extent(V p,float q){
        float x=p.x,z=p.z+14.7f*q;
        float neck=11.7f+8.84f*sinf(.022f*x+2.9f)+.092f*(x-218);
        float meadow=smooth(108,167,x)*smooth(367,284,x)*smooth(neck+42,neck+3,z);
        meadow*=smooth(-72,-21,z)*smooth(1.7f,6.9f,trail(p));
        float shelf=smooth(216,335,x)*smooth(391,326,x)*smooth(38,12,fabsf(z-6.7f));
        float hill=smooth(291,367,x)*smooth(579,496,x);
        float wash=smooth(77,26,fabsf(z+17+.117f*(x-327)+6*sinf(x*.032f)));
        float sand=smooth(96,60,-p.z+q*24);
        float f=max(max(meadow,shelf),hill*wash*sand);
        return f*smooth(.14f,2.82f,p.y);
    }
    // Reserve height for a gravel apron. Incise only the broad channels. The
    // ground vertices are shared with the grass slope, shore and sand dunes.
    void incise(World& w)const{
        for(int j=int(w.index(-108.f));j<=int(w.index(116.f));j++)
        for(int i=int(w.index(89.f));i<=int(w.index(583.f));i++){
            auto& t=w.map[w.ix(i,j)]; V p{w.xx[i],t.h,w.xx[j]};
            float x=p.x,z=p.z;
            float q=fb(x*.0461f-43,z*.0494f,4),e=extent(p,q);
            if(e<.001f)continue;
            float mask=e;
            for(V a:pitches){
                V f=dir(Pasture);
                mask*=smooth(12.5f,22.38f,dist(p,f*a.x+f.right()*a.y));
            }
            float woven=0;
            for(int dx=-2;dx<=2;dx++)for(int dz=-2;dz<=2;dz++)
                woven+=(3-abs(dx))*(3-abs(dz))*braid[cell(x+dx*1.517f,z+dz*1.098f)].bed;
            woven/=81.f*255;
            float high=smooth(292,385,x)*smooth(26,44,t.h);
            float variation=fb(10+z*.063f,x*.044f,3);
            float bank=.185f+q*1.06f+.64f*variation-.41f*woven;
            float ridge=1.57f+4.71f*q+2.93f*variation-3.31f*woven;
            t.h+=mask*mix(bank,ridge,high)*smooth(1.23f,8,t.h);
            t.dry=mix(t.dry,sat(t.dry+.118f-.294f*woven+.257f*variation),mask*.65f);
        }
    }
    // Save a conservative contact footprint in the lowest third of the
    // microtexture channel, which otherwise contains normalised grain size.
    void anchor(V p,float width){
        float d=std::clamp(.716f*width+.14f,.36f,3.35f);
        int x0=int((p.x-80)*2),y0=int((p.z+128)*2),r=int(2*d)+2;
        for(int j=max(0,y0-r);j<=min(H-1,y0+r);j++)
        for(int i=max(0,x0-r);i<=min(W-1,x0+r);i++){
            int k=j*W+i;
            V v=point(k)-p;
            float q=sat(1.f-(v.x*v.x+v.z*v.z)/(d*d));
            if(q<=0)continue;
            u32 val=texels[k];
            u32 grain=(val>>8)&255;
            grain=min(grain,byte(1-q*(1.216f-.26f*q)));
            texels[k]=(val&0xffff00ff)|(grain<<8);
        }
    }
    void populate(Mesh& m,const World& w){
        // Irregular talus trains follow the lateral banks of the washes.
        // Cluster axes run down a slope; plants take root on shallower soil.
        int erratics=0,sage=0,straw=0;
        for(int row=0;row<6;row++){
            float lo=102+row*74.f;
            Rng rng(201953+row*311);
            vector<V> shrubs;
            auto allowed=[&](V p){
                if(p.y<.469f||p.z<-111||p.z>85||trail(p)<4.1f)return false;
                if(!w.open(p,1.18f))return false;
                V f=dir(Pasture);
                float d=p.dot(f),s=p.dot(f.right());
                if(d>163&&d<253&&fabsf(s-66.52f-7.93f*sinf(.193f*(d-169)/2.96f))<1.641f)return false;
                return true;
            };
            m.batch();
            for(int i=0;i<1263;i++){
                V anchor=w.on({rng.r(lo,lo+74),0,rng.r(-103,72)});
                int key=cell(anchor.x,anchor.z);
                float edge=float(texels[key]>>24)/255;
                if(edge<.08f)continue;
                V data=unpack(texels[key]);
                float high=smooth(203,379,anchor.x);
                float grouping=fb(anchor.x*.067f,anchor.z*.121f,3);
                float wet=sat(.73f*data.z+.39f*data.x+.742f*grouping);
                float lay=1-fabsf(data.x*2-1);
                float taper=smooth(.03f,.73f,edge)*smooth(-87,-41,anchor.z);
                float density=edge*(.49f+.51f*taper)*(.113f+.55f*wet+.24f*lay+.681f*grouping);
                if(!rng.coin(density*.69f)||!allowed(anchor))continue;
                V n=w.norm(anchor);
                V direction=(n.top(0)+dir(rng.r(0,360))*.197f).unit();
                float run=rng.r(1.31f,5.97f)*(1.f+high);
                float col=rng.r(.52f,1.f);
                int pieces=rng.i(3,8);
                bool plant=rng.coin(.27f+.50f*wet-.21f*high);
                float width=rng.r(.431f,1.31f)*(1+.88f*high+.76f*(1-n.y));
                if(high>.31f&&rng.coin(.126f))width*=2.106f;
                for(int j=0;j<pieces;j++){
                    V r=anchor+direction*rng.r(-.6f*run,run)+direction.right()*rng.r(-2.31f,2.31f);
                    V p=w.on(r);
                    if(!allowed(p)||(texels[cell(p.x,p.z)]>>24)<25)continue;
                    float grain=rng.r(.19f,1.f);
                    bool foliage=plant&&rng.coin(.74f);
                    if(foliage&&w.norm(p).y>.579f){
                        shrubs.push_back(p);
                    }else{
                        V normal=w.norm(p);
                        float scarp=high*smooth(.94f,.514f,normal.y);
                        float size=width*(j>0?grain:1)*(.74f+.26f*taper)*(1-.52f*scarp);
                        p=p.up(-size*(.043f+.153f*high*(1-normal.y)));
                        this->anchor(p,size*(1-.367f*scarp));
                        V tint=mix(V{.84f,.707f,.536f},V{1.181f,.982f,.736f},sat(col+grouping+grain*.34f));
                        tint=mix(tint,V{1.266f,.933f,.678f},high*.451f+scarp*.419f);
                        field::rock(m,rng,p,normal,size,size>1.34f?2:1,tint);
                        erratics++;
                    }
                }
            }
            m.batch(Leaves);
            for(V p:shrubs){
                float high=smooth(229,369,p.x);
                float l=noise(p.x*.065f,p.z*.087f);
                V col=mix(rgb(0x425029),rgb(0xb69648),sat(l+.27f*high+rng.r(-.131f,.087f)));
                float ht=rng.r(.385f,1.41f)*(.83f+.76f*high);
                if(p.x<246&&rng.coin(.418f)){
                    auto species=rng.coin(.68f)?field::Scrub:field::Thorn;
                    field::put(m,species,p.up(-.144f*ht),dir(rng.r(0,360)),
                        {ht*rng.r(.94f,1.59f),ht,ht*rng.r(.81f,1.31f)},{.98f,.888f,.576f},(Y+w.norm(p)).unit());
                }else{
                    int type=rng.i(8,11);
                    wood::grow(m,type,p.up(-.193f*ht),ht,col,rng.r(.66f,1.16f),
                        atan2f(-p.x,-p.z)/Rad+rng.r(-14,14),1);
                }
                this->anchor(p,.64f*ht);
                sage++;
                if(p.x>312)continue;
                int tufts=rng.i(5,15);
                for(int j=0;j<tufts;j++){
                    V point=p+V{rng.r(-1.f,1.66f),0,rng.r(-2.f,1.23f)};
                    if(!allowed(w.on(point)))continue;
                    float stem=rng.r(.283f,.626f);
                    littoral::tuft(m,rng,w,point,stem,stem*1.46f,V{1,.827f,.42f},rng.coin(.79f));
                    straw++;
                }
            }
            m.batch();
        }
        printf("Gobi transition: %d rocks, %d shrubs, %d tussocks\n",erratics,sage,straw);
    }
    // Multi-direction accumulation. Split volume among lower neighbours in
    // proportion to squared slope, accounting for the diagonal step length.
    // Sort once so every cell has received its entire upstream contribution.
    void route(const World& w){
        vector<float> level(N),mass(N),fan(N);
        vector<int> order(N);std::iota(order.begin(),order.end(),0);
        for(int i=0;i<N;i++){
            V p=w.on(point(i));
            float q=fb(p.x*.0461f-43,p.z*.0494f,4);
            fan[i]=extent(p,q);
            float dirt=braid[i].bed/255.f;
            level[i]=p.y+(.19f*fb(.25f*p.x,.25f*p.z,3)-.119f*dirt)*fan[i];
            mass[i]=p.y>0?.71f+.35f*dirt:0;
        }
        std::sort(order.begin(),order.end(),[&](int a,int b){
            return level[a]==level[b]?a<b:level[a]>level[b];
        });
        int next[]={1,W+1,W,W-1,-1,-W-1,-W,-W+1};
        for(int i:order){
            if(i<W||i>=N-W||i%W==0||i%W==W-1||level[i]<=0)continue;
            float sum=0,flow[8];
            for(int k=0;k<8;k++){
                float diff=max(0.f,level[i]-level[i+next[k]]);
                sum+=flow[k]=diff*diff*((k&1)?.5f:1);
            }
            if(sum>1e-8f)for(int k=0;k<8;k++)mass[i+next[k]]+=flow[k]*(mass[i]/sum);
        }
        for(int i=0;i<N;i++){
            auto sample=[&](int j){return sat((log2f(.336f+mass[std::clamp(j,0,N-1)])-.84f)*.114f);};
            float wet=sample(i)*.36f;
            for(int k=0;k<8;k++)wet+=sample(i+next[k]*2)*.08f;
            texels[i]=u32(braid[i].bed)|((83+(172u*braid[i].grain)/255)<<8)|(byte(wet)<<16)|(byte(fan[i])<<24);
        }
    }
    void save(const std::filesystem::path& f)const{
        std::ofstream stream(f/L"deposits.bin",std::ios::binary);
        if(!stream.write((char*)texels.data(),N*4))throw std::runtime_error("Cannot save alluvial fan");
    }
};
}

