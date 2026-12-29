// Offline depth layers from the actual triangles and alpha masks of the
// Poly Haven trees. View/light independent tree data, no scene rendering.
#include "core.hpp"
#include <thread>
namespace valley::woods {
constexpr int Size=320,SS=3,N=Size*SS,Layers=3,Views=3;
struct Texel {float z=-10,l=0,nx=0,ny=0;};
struct Projected {float x,y,r,z,l,nx,ny;V2 uv;};
struct Frame {
    V f,side;
    float c,s,x0,x1,y0,y1,r0,r1;
    vector<Texel> fragments;
    void clear(V half,float mid,float angle,float slope){
        f=dir(angle);side=f.right();c=cosf(slope);s=sinf(slope);
        float w=fabsf(side.x)*half.x+fabsf(side.z)*half.z;
        float d=fabsf(f.x)*half.x+fabsf(f.z)*half.z;
        x0=-w*1.02f;x1=-x0;r0=-d;r1=d;
        y0=(mid-half.y)*c-d*s-.016f;
        y1=(mid+half.y)*c+d*s+.016f;
        fragments.assign(N*N*Layers,{});
    }
    void add(const V* pos,const V* norm,const V2* uv,const u32* indices,u32 nv,u32 ni,
             const u32* tex,int size,V root,float inv,int leafy){
        vector<Projected> pts(nv);
        for(u32 i=0;i<nv;i++){
            V p=(pos[i]-root)*inv;
            V n=norm[i];
            float u=p.dot(side),r=p.dot(f),v=p.y*c-r*s;
            float k=n.dot(f)*c+n.y*s>0?1.f:-1.f;
            pts[i]={(u-x0)*(N/(x1-x0)),(y1-v)*(N/(y1-y0)),r,p.y*s+r*c,
                p.y,n.dot(side)*k,(n.y*c-n.dot(f)*s)*k,uv[i]};
        }
        for(u32 i=0;i<ni;i+=3){
            auto a=pts[indices[i]],b=pts[indices[i+1]],d=pts[indices[i+2]];
            float u=b.x-a.x,t=b.y-a.y,l=d.x-a.x,w=d.y-a.y;
            float det=u*w-l*t;
            if(fabsf(det)<.000001f)continue;
            float factor=1/det;
            int top=max(0,int(min(a.y,min(b.y,d.y))+.5f)),bottom=min(N-1,int(max(a.y,max(b.y,d.y))-.5f));
            int left=max(0,int(min(a.x,min(b.x,d.x))+.5f)),right=min(N-1,int(max(a.x,max(b.x,d.x))-.5f));
            for(int y=top;y<=bottom;y++)for(int x=left;x<=right;x++){
                float mx=x+.5f-a.x,my=y+.5f-a.y;
                float j=(w*mx-l*my)*factor,k=(u*my-t*mx)*factor,q=1-j-k;
                if(min(j,min(k,q))<0)continue;
                float r=q*a.r+j*b.r+k*d.r;
                int layer=r<r0*.183f?0:r>r1*.183f?2:1;
                float z=q*a.z+j*b.z+k*d.z;
                auto& slot=fragments[(layer*N+y)*N+x];
                if(z<=slot.z)continue;
                V2 st=a.uv*q+b.uv*j+d.uv*k;
                int x0=(int)(fract(st.x)*size)%size,y0=(int)(fract(st.y)*size)%size;
                u32 color=tex[y0*size+x0];
                if((color>>24)<115)continue;
                float lum=unpack(color).dot({.258f,.639f,.103f});
                float a0=leafy?(.138f+lum*.84f):(.096f+.49f*lum);
                slot={z,a0,q*a.nx+j*b.nx+k*d.nx,q*a.ny+j*b.ny+k*d.ny};
            }
        }
    }
    void finish(u32* dst,float* data){
        // Sample filtering separately for each depth interval, retaining holes.
        data[0]=x0;data[1]=x1;data[2]=y0;data[3]=y1;data[4]=r1*.411f;data[5]=s;
        float total=0,weight=0;
        for(auto& a:fragments)if(a.z>-9){total+=a.l;weight++;}
        float gain=.508f/max(.13f,total/max(weight,1.f));
        for(int k=0;k<Layers;k++){
            auto view=dst+k*Size*Size;
            for(int j=0;j<Size;j++)for(int i=0;i<Size;i++){
                int a=0;
                float z=0,x=0,y=0,l=0;
                for(int b=0;b<SS*SS;b++){
                    auto px=fragments[((k*Size+j)*SS+b/SS)*N+i*SS+b%SS];
                    if(px.z<-9)continue;
                    z+=px.z;l+=px.l;x+=px.nx;y+=px.ny;a++;
                }
                if(!a){view[j*Size+i]=0;continue;}
                x/=a;y/=a;z/=a;l/=a;
                float cover=0,gx=0,gy=0;
                for(int m=0;m<26;m++){
                    float angle=m*2.39996f+.22f;
                    float r=3+129*sq((m+.5f)/26);
                    float dx=cosf(angle),dy=sinf(angle);
                    int X=int(i*SS+1+r*dx),Y=int(j*SS+1+r*dy);
                    if(X<0||X>=N||Y<0||Y>=N)continue;
                    float other=-10;
                    for(int t=0;t<Layers;t++)other=max(other,fragments[(t*N+Y)*N+X].z);
                    if(other<-9)continue;
                    float d=(other-z)/(max(x1-x0,y1-y0)*r/N);
                    float f=sat(.51f*d-.013f);
                    cover+=f*(.89f-.51f*dy);
                    gx+=sat(d+.5f)*dx;gy+=sat(d+.5f)*dy;
                }
                float dep=1.064f-.0271f*cover;
                float lum=l*gain*dep*(.922f+.174f*k*.5f+.153f*(1-j/float(Size)));
                float nx=x*.393f+.62f*(i/float(Size)-.5f)-gx*.098f;
                float ny=y*.337f+.37f*(.65f-j/float(Size))+gy*.097f;
                float alpha=powf(a/(SS*SS*1.f),.81f);
                view[j*Size+i]=pack(V{std::clamp(lum,.098f,.985f),sat(.5f+nx*.5f),sat(.5f+ny*.5f)}*alpha,byte(alpha));
            }
        }
    }
};
Frame frames[Views];
template<class F> void parallel(F fn){
    std::thread t([&]{fn(1);}),u([&]{fn(2);});
    fn(0);t.join();u.join();
}
}
using namespace valley;
using namespace valley::woods;
extern "C" __declspec(dllexport) void beginTree(const float* a){
    V half{a[0],a[1],a[2]};
    parallel([&](int i){
        float angles[]={16.7f,113.3f,231.4f};
        float elevations[]={.036f,.189f,.633f};
        frames[i].clear(half,.5f,angles[i],elevations[i]);
    });
}
extern "C" __declspec(dllexport) void addTree(const V* p,const V* n,const V2* uv,const u32* ids,
    u32 nv,u32 count,const u32* tex,int size,const float* x,int leaves){
    parallel([&](int i){frames[i].add(p,n,uv,ids,nv,count,tex,size,{x[0],x[1],x[2]},x[3],leaves);});
}
extern "C" __declspec(dllexport) void finishTree(u32* img,float* data){
    parallel([&](int i){frames[i].finish(img+i*Layers*Size*Size,data+i*6);});
}
