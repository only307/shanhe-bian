#pragma once
#include "land.hpp"
#include "woodland.hpp"
namespace valley::li {
// Two continuous surfaces follow the actual cross-sections of the river.
// They may bend outward, so there can be overhangs which are impossible
// with a regular height field. All four margins finish inside the terrain.
struct RockSlice {
    vector<float> samples=vector<float>(256*256*2);
    explicit RockSlice(const std::filesystem::path& folder){
        std::ifstream in(folder/L"gorge.src",std::ios::binary);
        if(!in.read((char*)samples.data(),samples.size()*sizeof(float)))
            throw std::runtime_error("Missing marble cliff displacement");
    }
    float grain(int layer,V2 uv)const{
        V2 p=uv*256-V2{.5f,.5f};
        int i=int(floorf(p.x)),j=int(floorf(p.y));
        auto a=[&](int s,int t){return samples[((layer*256+(t&255))*256)+(s&255)];};
        return mix(mix(a(i,j),a(i+1,j),p.x-i),mix(a(i,j+1),a(i+1,j+1),p.x-i),p.y-j);
    }
    void wall(Mesh& m,const World& w,int bank)const{
        auto f=dir(Guilin),across=f.right()*float(bank);
        float begin=bank>0?244.f:277.f,end=bank>0?445.f:408.f;
        int layer=bank>0?0:1;
        int nu=int((end-begin)/.824f),nv=134;
        struct Point {V p,n;V2 uv;float depth,relief,wet;};
        vector<Point> ridge((nu+1)*(nv+1));
        auto at=[&](int u,int v)->Point&{return ridge[std::clamp(u,0,nu)*(nv+1)+std::clamp(v,0,nv)];};
        auto centre=[&](float d){return f*d+f.right()*liRiver(d);};
        vector<float> tops(nu+1);
        for(int i=0;i<=nu;i++){
            float d=mix(begin,end,float(i)/nu);
            V start=centre(d);
            for(float u=32;u<=108;u+=.41f)tops[i]=max(tops[i],w.height(start+across*u));
        }
        float margin=1.e7f;
        int surface=0;
        for(int i=0;i<=nu;i++){
            float d=mix(begin,end,float(i)/nu);
            V start=centre(d);
            float ceiling=tops[i];
            for(int k=-6;k<=6;k++){
                float bound=tops[std::clamp(i+k,0,nu)];
                ceiling=min(ceiling,bound+abs(k)*.87f);
            }
            float low=5.53f+2.3f*noise(d*.063f,17);
            float high=ceiling*(.921f+.042f*sinf(d*.092f)+.034f*fb(d*.059f,3.1f))-1.428f;
            if(high<low+3.f)throw std::runtime_error("Insufficient limestone above river");
            float u=28.f;
            for(int j=0;j<=nv;j++){
                float h=mix(low,high,float(j)/nv);
                auto height=[&](float s){return w.height(start+across*s);};
                while(height(u)<h&&u<109)u+=.213f;
                if(u>=109)throw std::runtime_error("Open river section");
                float lo=u-.213f,hi=u;
                for(int k=0;k<10;k++){
                    float md=(lo+hi)*.5f;
                    if(height(md)<h)lo=md;else hi=md;
                }
                u=hi;
                float wavy=fb(d*.051f,h*.012f+11,3);
                float roll=fb(d*.019f-4,h*.027f+1,4);
                V2 uv={d*.0151f+.069f*wavy+.00051f*h+.079f*sinf(.063f*d+.011f*h),
                       -h*.0161f+d*.00137f+.039f*roll+.0038f*liRiver(d)};
                float g=grain(layer,uv);
                float vein=grain(1-layer,V2{d*.046f+.0022f*h,-h*.035f+d*.0043f});
                float face=smooth(0,12,d-begin)*smooth(0,18,end-d);
                float bottom=smooth(low,low+7+4*wavy,h);
                float top=smooth(high,high-18+7*roll,h);
                float shelf=smooth(14,45,ceiling);
                float mask=face*bottom*top*shelf;
                float flutes=peakNoise(d*.064f+.001f*h,h*.011f,3);
                float depth=3.662f+.857f*g+.384f*vein+4.247f*roll+2.122f*wavy+1.66f*(flutes-.44f);
                if(bank<0)depth*=.869f;
                float advance=mix(-1.63f,max(.716f,depth),mask);
                V p=(start+across*(u-advance)).top(h);
                if(i==0||j==0||i==nu||j==nv){
                    float pad=0;
                    while(w.height(p)-h<2.29f&&pad<18){
                        p+=across*.294f;pad+=.294f;
                    }
                    margin=min(margin,w.height(p)-h);
                }
                if(w.height(p)<h)surface++;
                at(i,j)={p,{},uv,g,mask,wavy};
            }
        }
        auto normal=[&](int i,int j){
            V along=at(i+1,j).p-at(i-1,j).p;
            V rise=at(i,j+1).p-at(i,j-1).p;
            return (along.cross(rise)*float(bank)).unit();
        };
        m.batch();
        int count=0;
        for(int i=0;i<=nu;i++)for(int j=0;j<=nv;j++){
            Point& knot=at(i,j);
            V n=normal(i,j);
            V soft=n*3.f+normal(i+1,j)+normal(i-1,j)+normal(i,j+1)+normal(i,j-1);
            knot.n=(n*.64f+soft.unit()*.36f).unit();
            float ao=.716f+.229f*smooth(-1.96f,.668f,knot.depth);
            u32 a=m.vert(knot.p,knot.n,Mat({knot.relief,.57f,.51f},Karst,1,(layer+3)/255.f),knot.uv,ao);
            if(i&&j){
                if(bank>0)m.id4(a-nv-2,a-1,a,a-nv-1);
                else m.id4(a-nv-2,a-nv-1,a,a-1);
            }
        }
        m.batch(Leaves);
        vector<std::pair<V,V>> anchors;
        Rng r(bank>0?271153:62621);
        for(int i=1;i<nu;i++)for(int j=2;j<nv;j++){
            const Point& a=at(i,j);
            if(a.relief<.284f||a.p.y<w.height(a.p)+.32f)continue;
            float lip=smooth(.29f,.817f,a.n.y);
            float alcove=smooth(.81f,-.484f,a.depth);
            float group=smooth(-.24f,.376f,a.wet+fb(a.p.x*.106f,a.p.z*.076f,3));
            float seam=smooth(.957f,.311f,a.relief);
            float scatter=.105f*lip+.054f*alcove+.017f*group+.173f*seam;
            if(!r.coin(scatter*(.14f+.773f*group+.513f*seam)))continue;
            float h=r.r(1.141f,4.73f)*(.691f+.351f*lip+.399f*seam);
            V color=mix(rgb(0x223931),rgb(0x88a046),r.r(.04f,.872f));
            float yaw=atan2f(-a.p.x,-a.p.z)/Rad;
            float bias=a.n.dot(dir(yaw).right());
            anchors.push_back({a.p-a.n*(.088f*h),a.p+a.n*(.094f*h)+Y*(.323f*h)});
            wood::scrub(m,r.i(3,6),a.p+a.n*(.065f*h)-Y*(.121f*h),h,color,r.r(.954f,1.416f),
                        yaw+r.r(-23,23),r.i(0,2),bias*.284f);
            ++count;
        }
        m.batch();
        for(auto [base,tip]:anchors){
            float r=.053f*(tip-base).len();
            m.cone(base,tip,r,r*.581f,Mat(0x54412e,Bark),4,false);
        }
        m.batch();
        printf("Mural cliff %d: %d exposed knots, edge %.3fm underground, %d bushes\n",
               bank,surface,margin,count);
        if(margin<.612f)throw std::runtime_error("Exposed mural margin");
    }
    void place(Mesh& m,const World& w)const{
        wall(m,w,1);
        wall(m,w,-1);
    }
};
}
