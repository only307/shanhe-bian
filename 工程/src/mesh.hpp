#pragma once
#include "core.hpp"
#include <utility>
#include <numeric>
namespace valley {
struct Mat {
    V c;
    u32 id;
    float s,k;              // size per texture repeat in metres, extra material parameter
    Mat(V col=white,u32 mat=Plain,float scale=2,float factor=.5f):c(col),id(mat),s(scale),k(factor){}
    Mat(u32 col,u32 mat=Plain,float scale=2,float factor=.5f):Mat(rgb(col),mat,scale,factor){}
    Mat operator*(float b)const{return {c*b,id,s,k};}
};
inline Mat lamp(u32 col,float strength=2){return {col,Shine,1,strength*.125f};}
struct Mesh {
    vector<Vertex> verts;
    vector<u32> indices;
    vector<Batch> batches;
    vector<Light> lights;
    struct Wick {V p;float intensity,radius;};
    vector<Wick> wicks;
    struct Hull { V center,halfAxis; size_t first,last; float crest; };
    vector<Hull> hulls;
    Collider collider;
    u32 first=0,firstv=0,flags=0;
    void batch(u32 f=0){
        if(indices.size()>first){
            V lo{1e6f,1e6f,1e6f},hi=-lo;
            for(size_t i=firstv;i<verts.size();i++){
                V p=verts[i].pos;
                lo={min(lo.x,p.x),min(lo.y,p.y),min(lo.z,p.z)};
                hi={max(hi.x,p.x),max(hi.y,p.y),max(hi.z,p.z)};
            }
            V extra=white*((flags&Leaves)?1.5f:.18f);
            if(flags&Glow)extra=white*3;
            batches.push_back({(hi+lo)*.5f,(hi-lo)*.5f+extra,first,u32(indices.size()-first),flags});
        }
        first=u32(indices.size());firstv=u32(verts.size());flags=f;
    }
    void block(float x0,float x1,float z0,float z1){collider.blocks.push_back({x0,x1,z0,z1});}
    void light(V p,u32 c,float rad,float power=1){lights.push_back({p,rgb(c)*power,rad});}
    void warm(V p,float intensity,float radius){wicks.push_back({p,intensity,radius});}
    u32 vert(V p,V n,Mat m,V2 uv={0,0},float ao=1){
        u32 i=(u32)verts.size();
        verts.push_back({p,pack(n*.5f+white*.5f,m.id),pack(m.c,byte(m.k)),uv,pack({},byte(ao))});
        return i;
    }
    inline void id3(u32 a,u32 b,u32 c){indices.push_back(a);indices.push_back(b);indices.push_back(c);}
    // The glass shares the source vertices with its vehicle. Draw it after
    // opaque paint and the cabin so each pane can filter the view behind it.
    void vehicleIndices(const vector<u32>& ids,u32 base){
        for(int pane=0;pane<2;++pane){
            if(pane){batch(Vehicle|NoCast|Windscreen);firstv=base;}
            for(size_t j=0;j<ids.size();j+=3){
                u32 a=base+ids[j];
                if(((verts[a].normKind>>24)==Glass)!=bool(pane))continue;
                id3(a,base+ids[j+1],base+ids[j+2]);
            }
        }
        batch(Vehicle);
    }
    inline void id4(u32 a,u32 b,u32 c,u32 d){id3(a,b,c);id3(a,c,d);}
    void tri(V a,V b,V c,Mat m,V n={}){
        V t=(b-a).unit();
        if(n.dot(n)<.01f)n=t.cross(c-a).unit();
        u32 o=vert(a,n,m,{0,0});vert(b,n,m,{(b-a).len()/m.s,0});vert(c,n,m,{(c-a).dot(t)/m.s,(c-a).dot(n.cross(t))/m.s});
        id3(o,o+1,o+2);
    }
    void face(V a,V b,V c,V d,V n,Mat m,V2 uv0,V2 uv1){
        u32 o=vert(a,n,m,uv0);vert(b,n,m,{uv1.x,uv0.y});vert(c,n,m,uv1);vert(d,n,m,{uv0.x,uv1.y});
        id4(o,o+1,o+2,o+3);
    }
    void quad(V a,V b,V c,V d,Mat m,V n={}){
        if(n.dot(n)<.01f)n=(b-a).cross(d-a).unit();
        face(a,b,c,d,n,m,{0,0},{(b-a).len()/m.s,(d-a).len()/m.s});
    }
    // A rectangle specified by its centre and two full edge vectors. 'down' is v+.
    void panel(V p,V along,V down,V normal,Mat m,V2 uv0={0,0},V2 uv1={1,1}){
        V a=p-(along+down)*.5f;face(a,a+along,a+along+down,a+down,normal,m,uv0,uv1);
    }
    void sign(V p,V out,float w,float h,int item,float energy=0,V tint=white){
        V d=out.unit(),r=-d.right();
        V2 u{float(item%4)*.25f,float(item/4)/12.f};
        panel(p,r*w,-Y*h,d,Mat(tint,energy>0?LightSign:Sign,1,energy*.25f),
              u+V2{.00045f,.00045f},u+V2{.25f-.00045f,1.f/12-.00032f});
    }
    void obox(V p,V x,V y,V z,Mat m,int mask=63){
        V a=p+(y-x-z)*.5f,b=a+x,c=b+z,d=a+z;
        V nx=x.unit(),ny=y.unit(),nz=z.unit();
        if(mask&1)quad(a,b,c,d,m,ny);
        if(mask&2)quad(a-y,b-y,c-y,d-y,m,-ny);
        if(mask&4)quad(a,b,b-y,a-y,m,-nz);
        if(mask&8)quad(d,c,c-y,d-y,m,nz);
        if(mask&16)quad(a,d,d-y,a-y,m,-nx);
        if(mask&32)quad(b,c,c-y,b-y,m,nx);
    }
    void box(V p,V size,Mat m,int mask=63){obox(p,X*size.x,Y*size.y,Z*size.z,m,mask);}
    void localBox(V p,V f,V size,Mat m,int mask=63){obox(p,f.right()*size.x,Y*size.y,f*size.z,m,mask);}
    void plank(V a,V b,float w,float h,Mat m,V side={}){
        V f=(b-a).unit(),r=side.dot(side)>.01f?side:f.right().unit();
        if(r.dot(r)<.01f) r=X;
        obox((a+b)*.5f,r*w,f.cross(r).unit()*h,b-a,m);
    }
    void cone(V a,V b,float r0,float r1,Mat m,int sides=8,bool closed=true,float phase=0,bool flat=false){
        V axis=b-a;float h=axis.len();if(h<.0001f)return;
        V f=axis/h,t=(fabsf(f.y)<.94f?Y:X).cross(f).unit(),s=f.cross(t);
        u32 o=u32(verts.size());float scale=(r0+r1)*Pi/m.s;
        for(int j=0;j<=sides;++j){
            float u=j/(float)sides,theta=u*Tau+phase;
            V n=t*cosf(theta)+s*sinf(theta);
            V norm=(n+f*((r0-r1)/h)).unit();
            vert(a+n*r0,norm,m,{u*scale,h/m.s});
            vert(b+n*r1,norm,m,{u*scale,0});
            if(j){u32 k=o+j*2;id4(k-2,k,k+1,k-1);}
        }
        if(closed){
            for(int k=0;k<2;k++){
                float r=k?r1:r0;if(r<.0001f)continue;
                u32 start=u32(verts.size());
                for(int j=0;j<sides;++j){
                    float theta=j*Tau/sides+phase;
                    V2 uv{r*cosf(theta),r*sinf(theta)};
                    vert((k?b:a)+t*uv.x+s*uv.y,k?f:-f,m,uv/m.s);
                    if(j>=2)id3(start,start+j-1,start+j);
                }
            }
        }
    }
    void tube(V a,V b,float r,Mat m,int sides=8,bool closed=true){cone(a,b,r,r,m,sides,closed);}
    void pole(V a,float h,float r,Mat m,int sides=8,bool closed=true){tube(a,a.up(h),r,m,sides,closed);}
    void ball(V p,V r,Mat m,int seg=9,int rings=5,V front=Z){
        u32 o=u32(verts.size());
        for(int i=0;i<=rings;i++){
            float u=float(i)/rings,lat=(u-.5f)*Pi;
            for(int j=0;j<=seg;j++){
                float a=Tau*j/seg;
                V q{cosf(a)*cosf(lat),sinf(lat),sinf(a)*cosf(lat)};
                V n=V{q.x/r.x,q.y/r.y,q.z/r.z}.unit(),d=q*r;
                vert(p+front.right()*d.x+Y*d.y+front*d.z,front.right()*n.x+Y*n.y+front*n.z,m,
                  {j*r.x*Tau/seg/m.s,(1-u)*r.y*Pi/m.s});
                if(i&&j){u32 k=o+i*(seg+1)+j;id4(k-seg-2,k-seg-1,k,k-1);}
            }
        }
    }
    void orb(V p,float r,Mat m,int seg=9,int rings=5){ball(p,white*r,m,seg,rings);}
    void cable(V a,V b,float drop,float rad,Mat m,int steps=12,int sides=5){
        V last=a;
        for(int i=1;i<=steps;i++){
            float t=(float)i/steps;
            V q=mix(a,b,t).up(-drop*4*t*(1-t));tube(last,q,rad,m,sides,false);last=q;
        }
    }
    void ring(V p,V n,float r,float thick,Mat m,int seg=24,int small=5){
        V t=(fabsf(n.y)>.9f?Z:Y).cross(n).unit(),s=n.cross(t);
        u32 o=(u32)verts.size();
        for(int i=0;i<=seg;++i){
            V side=t*cosf(i*Tau/seg)+s*sinf(i*Tau/seg);
            for(int j=0;j<=small;++j){
                V norm=side*cosf(j*Tau/small)+n*sinf(j*Tau/small);
                vert(p+side*r+norm*thick,norm,m,{i*Tau*r/m.s/seg,j*Tau*thick/m.s/small});
                u32 k=o+i*(small+1)+j;if(i&&j)id4(k-small-2,k-small-1,k,k-1);
            }
        }
    }
    void card(V p,V w,V h,V n,Mat m,float ao0=.67f,float ao1=1){
        V a=p+(h-w)*.5f;
        u32 o=vert(a,n,m,{0,0},ao1);
        vert(a+w,n,m,{1,0},ao1);
        vert(a+w-h,n,m,{1,1},ao0);
        vert(a-h,n,m,{0,1},ao0);
        id4(o,o+1,o+2,o+3);
    }
    void floating(size_t start,V anchor,V direction,float halfLength,float heave=1){
        hulls.push_back({anchor,direction*halfLength,start,verts.size(),.099f*byte(heave)/255.f});
        u32 phase=1+int(fract(anchor.x*.0767f+anchor.z*.1041f)*254);
        // Unlit vertices with a red phase carry optional hull heave in green.
        u32 amplitude=heave<1?u32(byte(heave))<<8:0;
        for(size_t k=start;k<verts.size();k++)verts[k].irradiance|=phase|amplitude;
    }
    // Validate the immersed vertices of all watercraft at the extreme
    // heave and sway. Shore piers and banks are not part of the water mesh.
    template<typename Surface> void verifyMoorings(const Surface& w)const{
        float clearance=1.e6f;
        for(const auto& hull:hulls){
            float low=1.e6f;
            for(size_t i=hull.first;i<hull.last;i++){
                V p=verts[i].pos;
                low=min(low,p.y+hull.crest);
                if(p.y>hull.crest)continue;
                for(float sway:{-.081f,0.f,.081f}){
                    float h=w.height(p.x+sway,p.z);
                    clearance=min(clearance,p.y-hull.crest-h);
                    if(h>p.y-hull.crest-.132f){
                        printf("Grounded hull near (%.2f,%.2f), bed %.3f, vertex %.3f\n",p.x,p.z,h,p.y);
                        throw std::runtime_error("Insufficient channel clearance");
                    }
                }
            }
            if(low>-.021f)throw std::runtime_error("Hull lifted clear of the water");
        }
        printf("Minimum channel clearance for %zu floating objects %.3f m\n",hulls.size(),clearance);
    }
    void flare(V p,float size,u32 col,float strength){
        u32 o=vert(p,Y,Mat(col,Halo,1,strength),{-size,-size});
        vert(p,Y,Mat(col,Halo,1,strength),{size,-size});
        vert(p,Y,Mat(col,Halo,1,strength),{size,size});
        vert(p,Y,Mat(col,Halo,1,strength),{-size,size});
        id4(o,o+1,o+2,o+3);
    }
    void refit(){
        batch();
        for(auto& b:batches){
            V lo=white*1e6f,hi=-lo;
            bool moving=false;
            for(u32 j=0;j<b.count;j++){
                const auto& v=verts[indices[b.start+j]];
                V p=v.pos;
                u32 k=v.normKind>>24;
                bool foliage=(k>=20&&k<=25)||(k>=47&&k<=49)||(k>=60&&k<=91)||
                    (k>=100&&k<=115)||(k>=170&&k<=176)||(k>=192&&k<=197);
                if(foliage&&!(b.flags&Leaves))throw std::runtime_error("Cutout in opaque batch");
                if((b.flags&Terrain)&&k!=Ground)throw std::runtime_error("Unexpected terrain material");
                if((b.flags&Leaves)&&!foliage&&k!=0&&k!=3&&!(k>=158&&k<=162))
                    throw std::runtime_error("Unknown canopy companion");
                moving|=(k>=132&&k<=137&&k!=136)||foliage||k==Flag||k==Bird||k==149||k==Halo||k==Fallen||k==253||
                    (k>=MovingPaint&&k<=RollingTire)||((v.irradiance&0xffff)!=0);
                lo={min(lo.x,p.x),min(lo.y,p.y),min(lo.z,p.z)};
                hi={max(hi.x,p.x),max(hi.y,p.y),max(hi.z,p.z)};
            }
            if(!moving)b.flags|=FixedMesh;
            b.center=(hi+lo)*.5f;
            b.half=(hi-lo)*.5f+white*((b.flags&Glow)?2.75f:(b.flags&Leaves)?1.1f:.22f);
            if(b.flags&Traffic)b.half+=V{194,9,85};
            else if(b.flags&Soaring)b.half+=V{79,18,77};
            else if(b.flags&Flying)b.half+=V{31,5,39};
            if(b.flags&Falling)b.half+=V{5,7,4};
        }
    }
    void report(const char* what)const{
        printf("%-18s  %9zu vertices, %9zu triangles, %5zu batches\n",what,verts.size(),indices.size()/3,batches.size());
        fflush(stdout);
    }
};
// local coordinates, looking at a facade from outside: +x is right, +z comes toward viewer.
struct Frame {
    V origin,front,side;
    Frame(V p,V f):origin(p),front(f),side(-f.right()){}
    V p(float x,float y,float z=0)const{return origin+side*x+Y*y+front*z;}
    V vec(float x,float y,float z)const{return side*x+Y*y+front*z;}
};
}
