#pragma once
#include "land.hpp"
namespace valley::silk {
// A compact 1 m insert over the survey crests. Its perimeter is buried
// below the shared ground. Keeping the original, closed surface underneath
// also preserves the conservative occlusion and all foundation tests.
struct DuneCaps {
    static constexpr int w=381,h=391,x0=-190,y0=317;
    V f=dir(Oasis),r=f.right();
    vector<float> level,mask;
    explicit DuneCaps(const World& land):level(w*h),mask(w*h){
        // Fit a low-frequency offset to the common valley bed, keeping all
        // measured high frequencies along the original transverse axis.
        vector<float> offset(w*h),ground(w*h),blur(w*h);
        for(int j=0;j<h;j++)for(int i=0;i<w;i++){
            int k=j*w+i;
            float d=float(y0+j),s=float(x0+i);
            level[k]=land.duneHeight(d,s);
            ground[k]=land.height(f*d+r*s);
            offset[k]=ground[k]-level[k];
        }
        for(int pass=0;pass<4;pass++){
            for(int j=0;j<h;j++)for(int i=0;i<w;i++){
                float a=0;
                for(int m=-3;m<=3;m++){
                    int u=pass&1?i:std::clamp(i+m,0,w-1);
                    int v=pass&1?std::clamp(j+m,0,h-1):j;
                    a+=offset[v*w+u];
                }
                blur[j*w+i]=a/7;
            }
            offset.swap(blur);
        }
        for(int j=0;j<h;j++)for(int i=0;i<w;i++){
            int k=j*w+i;
            float d=float(y0+j),s=float(x0+i);
            float lip=smooth(318,356,d)*smooth(706,666,d)*smooth(189,166,fabsf(s));
            lip*=smooth(.379f,.273f,fabsf(s)/d)*smooth(-104,-131,(f*d+r*s).z);
            // The beginnings of the wall and its saddle keep their profile.
            lip*=smooth(41,76,hypotf(s-106,(d-379)*.85f));
            float range=smooth(26,7,fabsf(offset[k]));
            float target=level[k]+offset[k]+.964f;
            lip*=range*smooth(6,13,ground[k]);
            mask[k]=lip;
            level[k]=mix(ground[k]-2.77f,min(ground[k]+2.77f,target),lip);
        }
    }
    float top(float d,float s,float original)const{
        int i=int(s-x0),j=int(d-y0);
        if(i<0||j<0||i>=w-1||j>=h-1)return original;
        int k=j*w+i;
        float a=s-x0-i,b=d-y0-j;
        return max(original,mix(mix(level[k],level[k+1],a),mix(level[k+w],level[k+w+1],a),b));
    }
    void emit(Mesh& m,const World& land)const{
        int added=0;
        auto vertex=[&](int i,int j){
            int k=j*w+i;
            float d=float(y0+j),s=float(x0+i);
            V p=(f*d+r*s).top(level[k]);
            int u=land.ix(int(.5f+land.index(p.x)),int(.5f+land.index(p.z)));
            auto a=land.map[u];
            float dx=level[j*w+max(i-1,0)]-level[j*w+min(i+1,w-1)];
            float dz=level[max(j-1,0)*w+i]-level[min(j+1,h-1)*w+i];
            V normal=(Y*2+r*dx+f*dz).unit();
            return m.vert(p,normal,{a.color,Ground,1,a.dry},p.xz()*.036f,land.occlusion[u]);
        };
        constexpr int piece=60;
        vector<u32> cache(w*h,~0u);
        for(int v=0;v<h-1;v+=piece)for(int u=0;u<w-1;u+=piece){
            m.batch(Terrain);
            for(int j=v;j<min(v+piece,h-1);j++)for(int i=u;i<min(u+piece,w-1);i++){
                int k=j*w+i;
                if(max(max(mask[k],mask[k+1]),max(mask[k+w],mask[k+w+1]))<.028f)continue;
                for(int b:{0,1})for(int a:{0,1}){
                    u32& id=cache[k+a+b*w];
                    if(id==~0u)id=vertex(i+a,j+b);
                }
                m.id3(cache[k],cache[k+w],cache[k+1]);
                m.id3(cache[k+w],cache[k+w+1],cache[k+1]);
                added+=2;
            }
        }
        m.batch();printf("Interior dune faces: %d\n",added);
    }
};
}
