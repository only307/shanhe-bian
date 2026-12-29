#pragma once
#include "littoral.hpp"
#include <filesystem>
#include <fstream>
namespace valley::steppe {
// Terrain-locked plant communities and narrow paths to the nine tents.
// Coordinates are metres along and across the valley. The same field is
// read by the shader and the offline seed scatterer.
struct TurfMap {
    static constexpr int N=1024;
    vector<float> wear=vector<float>(N*N);
    vector<u32> texels=vector<u32>(N*N);
    V f=dir(Pasture),r=f.right();
    V pos(float d,float s)const{return f*d+r*s;}
    int at(float d,float s)const{
        int x=std::clamp(int((s+256)*2),0,N-1),y=std::clamp(int((d-64)*2),0,N-1);
        return x+y*N;
    }
    void print(V2 c,float radius,float strength){
        float i=(c.y+256)*2-.5f,j=(c.x-64)*2-.5f;
        for(int y=max(0,int(j-radius*2));y<=min(N-1,int(j+radius*2+1));y++)
        for(int x=max(0,int(i-radius*2));x<=min(N-1,int(i+radius*2+1));x++){
            float w=smooth(radius,radius*.15f,hypotf(x-i,y-j)*.5f);
            auto& a=wear[y*N+x]; a=max(a,w*strength);
        }
    }
    void trail(vector<V2> path,float width,float pressure){
        float length=0;
        for(int k=0;k+1<(int)path.size();++k){
            auto a=path[max(0,k-1)],b=path[k],c=path[k+1],d=path[min(k+2,(int)path.size()-1)];
            int n=max(1,int((b-c).len()*4));
            for(int j=0;j<n;++j){
                float t=float(j)/n;
                V2 q=b+((c-a)+(a*2-b*5+c*4-d+(b*3-a-c*3+d)*t)*t)*(.5f*t);
                float spread=width*(.86f+.241f*noise(length*.252f,5));
                float force=pressure*(.56f+.54f*noise(9,length*.114f));
                print(q,spread*1.74f,force*.443f);print(q,spread,force);
                length+=(b-c).len()/n;
            }
        }
    }
    void generate(const World& w){
        trail({{94,28},{115,31},{139,39},{163,35},{173,38},{181,47},{180,57},
            {190,66},{207.5f,71},{231,73},{265,64},{289,59},{312,71},{334,81},{342,87}},1.47f,.913f);
        trail({{180,57},{189,54},{212,53},{239,44},{260,45},{277,51},{291,59}},1.018f,.702f);
        trail({{177,-54},{188,-50},{210,-54},{224,-46},{229,-43},{242,-43},
            {250,-51},{252,-57},{265,-62},{274,-59},{297,-46},{319,-47},{337,-42},{358,-50}},1.56f,.941f);
        trail({{193,-21},{209,-29},{219,-34},{228,-43},{237,-53},{247,-59},{253,-76},
            {266,-83},{278,-93},{311,-95},{332,-103}},1.22f,.763f);
        trail({{242,-43},{248,-35},{254,-24},{269,-16},{295,-24},{307,-31},{319,-47}},1.27f,.75f);
        for(auto site:pitches){
            print({site.x,site.y},8.52f*site.z,.694f);
            print({site.x,site.y},6.15f*site.z,.991f);
        }
        for(int j=0;j<N;++j)for(int i=0;i<N;++i){
            float d=64+(j+.5f)*.5f,s=-256+(i+.5f)*.5f;
            float edge=smooth(64,124,d)*smooth(576,411,d)*smooth(242,118,fabsf(s));
            if(edge<=0)continue;
            V q=w.on(pos(d,s)); if(q.y<-.63f)continue;
            auto n=w.norm(q);
            float undulate=fb(d*.031f+s*.011f,111+s*.047f,4);
            float patches=fb(s*.152f+.024f*d,d*.091f,4);
            float dry=w.map[w.ix(int(World::index(q.x)+.5f),int(World::index(q.z)+.5f))].dry;
            float grass=edge*(1-smooth(.154f,.71f,dry))*smooth(.37f,.901f,n.y)*smooth(-.33f,.526f,q.y);
            float lane=wear[j*N+i]*smooth(.682f,.856f,n.y)*smooth(.317f,2.95f,q.y);
            float seed=sat(.518f+undulate*1.35f+patches*.83f+.129f*n.x-.218f*n.z);
            float green=sat(.52f+.91f*undulate+.257f*patches+.19f*(1-abs(n.x))-.181f*n.z-.269f*sat(q.y/34.f));
            texels[j*N+i]=pack({lane,seed,green},byte(grass));
        }
    }
    void save(const std::filesystem::path& path)const{
        std::ofstream out(path,std::ios::binary);
        if(!out.write((char*)texels.data(),texels.size()*4))throw std::runtime_error("Meadow grid write failed");
    }
};


// The large clearings keep trunks and shrubs away from livestock. Short
// ground cover instead follows the individual animals and worn footpaths.
inline void grazed(Mesh& m,const World& w,const TurfMap& field,const std::filesystem::path& dir0){
    constexpr int M=2048;
    vector<u8> contact(M*M*2,0);
    for(const auto& a:flock){
        float s=a.p.dot(field.r)+160,d=a.p.dot(field.f)-64;
        float local=M/320.f;
        int radius=int((a.depth*1.56f+2.4f)*local)+1;
        float i=s*local-.5f,j=d*local-.5f;
        for(int y=max(0,int(j)-radius);y<=min(M-1,int(j)+radius);y++)
        for(int x=max(0,int(i)-radius);x<=min(M-1,int(i)+radius);x++){
            V offset=field.pos((y-j)/local,(x-i)/local);
            float u=offset.dot(a.f.right()),v=offset.dot(a.f)+a.depth*.109f;
            float r=sq(u/(a.radius+.192f))+sq(v/(a.depth+.067f));
            float root=.69f*expf(-1.79f*r)+.29f*expf(-.45f*r);
            u8& tex=contact[2*(y*M+x)];
            tex=max(tex,u8(byte(root)));
        }
    }
    // The spare channel stores the emission footprint cast through the
    // five lit doorways. Calculate a wider penumbra farther from each opening.
    for(const auto& door:thresholds){
        float s=door.p.dot(field.r)+160,d=door.p.dot(field.f)-64;
        float local=M/320.f;
        float i=s*local-.5f,j=d*local-.5f;
        for(int y=max(0,int(j)-32);y<=min(M-1,int(j)+32);y++)
        for(int x=max(0,int(i)-32);x<=min(M-1,int(i)+32);x++){
            V offset=field.pos((y-j)/local,(x-i)/local);
            float across=offset.dot(door.f.right()),along=offset.dot(door.f);
            float wide=.497f+.135f*along;
            float spill=smooth(-.21f,.294f,along)*smooth(4.87f,1.17f,along);
            float core=door.strength*spill/(1+.341f*sq(along-.36f));
            core*=.67f*expf(-sq(across/max(.311f,wide)))+.33f*expf(-sq(across/1.512f));
            u8& tex=contact[2*(y*M+x)+1];
            tex=max(tex,u8(byte(sqrtf(core))));
        }
    }
    std::ofstream out(dir0/L"stubble.bin",std::ios::binary);
    if(!out.write((const char*)contact.data(),contact.size()))
        throw std::runtime_error("Grazing contact field failed");
    Rng g(920715);
    int count=0;
    for(auto fieldCentre:patches){
        m.batch(Leaves|NoCast);
        float radius=fieldCentre.y;
        for(int k=0;k<int(radius*radius*1.057f);k++){
            V center=fieldCentre+dir(g.r(0,360))*(sqrtf(g.r())*radius);
            float d=center.dot(field.f),s=center.dot(field.r);
            u32 cover=field.texels[field.at(d,s)];
            float density=(cover>>24)/255.f,wear=(cover&255)/255.f;
            float growth=((cover>>8)&255)/255.f,green=((cover>>16)&255)/255.f;
            float zone=fb(d*.317f,s*.134f+.57f,3);
            float rate=sat(.39f+growth*.68f+.82f*zone);
            if(density<.343f||wear>.612f||!g.coin(rate*density))continue;
            float h=g.r(.187f,.367f)*(.61f+growth*.637f);
            V wind=dir(g.r(58,84));
            V col=mix(V{.959f,.77f,.441f},V{.747f,.982f,.581f},green);
            bool dry=g.coin(.692f-.574f*green);
            for(int j=0,n=g.i(3,9);j<n;j++){
                V q=center+wind*g.r(-1.36f,1.36f)+wind.right()*g.r(-.46f,.46f);
                float near=100;
                for(auto& a:flock){
                    V l=q-a.p;
                    float dist2=sq(l.x)+sq(l.z);
                    if(dist2>18)continue;
                    near=min(near,sq(l.dot(a.f)/(a.depth+.078f))+sq(l.dot(a.f.right())/(a.radius+.071f)));
                }
                if(near<.32f)continue;
                float height=h*(.415f+.585f*smooth(.25f,3.51f,near));
                if(w.height(q)<.13f||height<.089f)continue;
                littoral::tuft(m,g,w,q,height,height*g.r(1.1f,2.15f),col,dry);
                count++;
            }
        }
    }
    m.batch();
    printf("Short swards: %d plants among %zu grazers\n",count,flock.size());
}

inline void meadow(Mesh& m,const World& w,const std::filesystem::path& out){
    TurfMap fields;
    fields.generate(w);fields.save(out);
    grazed(m,w,fields,out.parent_path());
    int tufts=0,petals=0,trees=0;
    Rng g(614276);
    for(int j=0;j<6;j++)for(int k=0;k<8;k++){
        m.batch(Leaves|NoCast);
        // Tufts are sampled, full 3-D herbarium meshes. Intervening swards use
        // the same seeded moisture and wear map in pasture.hlsli.
        for(int cluster=0;cluster<(j<3?365:141);cluster++){
            float d=87+(j+g.r())*47,s=(k+g.r()-4)*32;
            u32 v=fields.texels[fields.at(d,s)];
            float density=(v>>24)/255.f,track=(v&255)/255.f;
            float seed=((v>>8)&255)/255.f,green=((v>>16)&255)/255.f;
            if(track>.325f||density<.354f||!g.coin(density*(.227f+.972f*seed)))continue;
            if(d>354&&fabsf(s-melt::centre(d))<melt::half(d)+1)continue;
            V q=w.on(fields.pos(d,s));if(q.y<.25f||!w.open(q,-6.29f))continue;
            float high=g.r(.315f,.542f)*(.834f+.643f*seed);
            bool pale=g.coin(.758f-green*.639f);
            V col=mix(V{1,.841f,.479f},V{.812f,.969f,.652f},green);
            float angle=g.r(-36,18);
            V u=dir(angle);
            int n=g.i(5,14);
            for(int l=0;l<n;l++){
                V p=q+u*g.r(-2.941f,2.94f)+u.right()*g.r(-.832f,.832f);
                littoral::tuft(m,g,w,p,high,high*g.r(.891f,1.71f),col,pale&&g.coin(.371f));tufts++;
            }
            if(d<254&&seed>.47f&&g.coin(.049f)){
                u32 id=g.coin(.394f)?field::Buttercups:field::Blue;
                field::put(m,id,q.up(-.03f),u,V{0,high*.94f,0},V{1,.952f,.873f},(w.norm(q)+Y*2).unit());
                petals++;
            }
        }
    }
    m.batch(Leaves);
    // Deeper fir belts trace two ridges. Broad gaps above the river preserve
    // the silhouette of the pass below the sun.
    for(auto zone:{V{296,-111,36},V{409,-78,51},V{461,-42,38},V{398,68,41},V{473,90,53},
            V{571,-73,61},V{613,84,82},V{327,120,37},V{301,-35,18},V{227,-76,12}}){
        m.batch(Leaves);
        for(int j=0;j<int(zone.z*3.76f);j++){
            float d=zone.x+g.r(-1.26f,1.16f)*zone.z,s=zone.y+g.r(-.67f,.68f)*zone.z+9.47f*sinf(d*.077f);
            V q=w.on(fields.pos(d,s));
            if(q.y<2.98f||w.norm(q).y<.581f||!w.open(q,1.082f))continue;
            if(d>358&&fabsf(s-melt::centre(d))<13)continue;
            if(d<544){
                u32 t=fields.texels[fields.at(d,s)];
                if((t&255)>52)continue;
            }
            float patch=fb(.062f*q.x,q.z*.054f,3);
            if(!g.coin(.43f+patch*1.26f))continue;
            float h=g.r(4.73f,12.88f)*(.91f+.26f*sat(.53f+patch));
            V c=mix(rgb(0x213332),rgb(0x819044),g.r(.217f,.902f));
            wood::grow(m,g.coin(.81f)?0:g.i(1,2),q.up(-h*.057f),h,c,g.r(.78f,1.35f),
                  atan2f(-q.x,-q.z)/Rad+g.r(-7,7),g.i(0,1),g.r(-.055f,.055f));
            trees++;
        }
    }
    m.batch();
    printf("Forage: %d tufts, %d flowers, %d firs\n",tufts,petals,trees);
}
}

