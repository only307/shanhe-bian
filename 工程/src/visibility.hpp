#pragma once
#include "core.hpp"
namespace valley::sight {
// Each cell encloses the full stereo-independent walking envelope, including
// head bob. Sectors are fixed geographic bearings, not camera directions.
constexpr int Bearings=360;
constexpr u32 Version=0x56495302;
struct Cell {
    V lo,hi;
    struct Arc {float nearWater,farWater;};
    std::array<Arc,Bearings> arcs;
    vector<u8> open;
    bool contains(V a)const{
        return a.x>=lo.x&&a.x<=hi.x&&a.y>=lo.y&&a.y<=hi.y&&a.z>=lo.z&&a.z<=hi.z;
    }
};
struct Header {u32 version,count,batches,arcs;};
}
namespace valley::sight {
struct Rect {
    float left=1,top=1,right=0,bottom=0;
    bool valid()const{return left<=right&&top<=bottom;}
    void include(float x,float y){
        left=min(left,x);right=max(right,x);top=min(top,y);bottom=max(bottom,y);
    }
};
struct Projector {
    V side,up,axis;
    explicit Projector(const Camera& c,float aspect){
        float y=.5f/tanf(c.fov*.5f*Rad);
        side=c.right()*(y/aspect);up=c.up()*(-y);axis=c.front();
    }
    V transform(V v)const{return {v.dot(side),v.dot(up),v.dot(axis)};}
    Rect quad(V a,V b,V c,V d)const{
        Rect r;
        constexpr float plane=.01f;
        V last=transform(d);
        auto append=[&](V p){r.include(.5f+p.x/p.z,.5f+p.y/p.z);};
        for(auto v:{a,b,c,d}){
            V t=transform(v);
            if((t.z>=plane)!=(last.z>=plane)){
                V l=mix(t,last,(plane-t.z)/(last.z-t.z));
                l.z=plane;append(l);
            }
            if(t.z>=plane)append(t);
            last=t;
        }
        return r;
    }
};
// Screen-space envelope of potentially visible reflective surfaces, expanded
// before testing projected batches for the full animated wave footprint.
struct Window {
    static constexpr int Columns=32;
    std::array<float,Columns> lo{},hi{};
    Rect envelope;
    void clear(){
        lo.fill(1);hi.fill(0);envelope=Rect{};
    }
    void include(Rect r,float dx,float dy){
        if(!r.valid()||r.left>1.004f||r.top>1.004f||r.right<-.004f||r.bottom<-.004f)return;
        float x0=sat(r.left-dx),x1=sat(r.right+dx),y0=sat(r.top-dy),y1=sat(r.bottom+dy);
        envelope.include(x0,y0);envelope.include(x1,y1);
        for(int i=min(Columns-1,int(x0*Columns));i<=min(Columns-1,int(x1*Columns));i++){
            lo[i]=min(lo[i],y0);hi[i]=max(hi[i],y1);
        }
    }
    void whole(){include({0,0,1,1},0,0);}
    bool overlaps(V q,V ext,V x,V y,V z,float th,float tv)const{
        auto rad=[&](V a){return fabsf(a.x)*ext.x+fabsf(a.y)*ext.y+fabsf(a.z)*ext.z;};
        float d=q.dot(z),e=rad(z);
        if(d-e<.025f)return true;
        float x0=q.dot(x),y0=-q.dot(y);
        float h=rad(x),v=rad(y);
        auto bound=[&](float a,bool upper){
            return .5f+.5f*a/(((a>0)==upper)?(d-e):(d+e));
        };
        float low=bound((y0-v)/tv,false)-.004f,high=bound((y0+v)/tv,true)+.004f;
        if(low>envelope.bottom||high<envelope.top)return false;
        float left=bound((x0-h)/th,false)-.004f,right=bound((x0+h)/th,true)+.004f;
        if(left>envelope.right||right<envelope.left)return false;
        int i0=min(Columns-1,int(sat(left)*Columns));
        int i1=min(Columns-1,int(sat(right)*Columns));
        for(int i=i0;i<=i1;i++)if(lo[i]<=high&&hi[i]>=low&&lo[i]<=hi[i])return true;
        return false;
    }
};
// The near riverbank is only one coarse terrain cell from the eye. Intersect
// each angular interval with the solid 4.12 m deck, then with the opaque
// street-front wall planes. Dimensions are inset from street.hpp/building().
// If the eye leaves this volume, fall back to the original terrain-only arc.
struct Quayside {
    struct Wall {float x,z,half;};
    static constexpr Wall row[]={{-11.51f,-262.4f,4.98f},{-11.67f,-250.678f,4.80f},
        {-11.76f,-236.77f,7.86f},{-22.073f,-220.71f,7.186f},{-11.48f,-205.49f,6.32f},
        {-11.876f,-193.64f,4.49f},{-11.30f,-182.8f,4.72f}};
    static bool water(V eye,V left,V right,float& lower){
        if(eye.y>6.25f||eye.y<5.5f||eye.z< -258||eye.z>=-168.28f||eye.x>3.41f||eye.x< -11.26f)return true;
        auto exit=[&](float x,float z){
            return min((x>0?3.419f-eye.x:eye.x+26.32f)/max(.0002f,fabsf(x)),
                       (z>0?-168.091f-eye.z:eye.z+295.911f)/max(.0002f,fabsf(z)));
        };
        float reach=min(exit(left.x,left.z),exit(right.x,right.z));
        lower=max(lower,reach*eye.y/(eye.y-4.085f)-.119f);
        if(left.x<-.032f&&right.x<-.032f){
            float a=-left.z/left.x,b=-right.z/right.x;
            for(Wall w:row){
                float dx=eye.x-w.x;
                if(dx<=.06f||dx>min(-left.x,-right.x)*lower-.16f)continue;
                float z=eye.z-w.z;
                // A plane blocks rays of all lengths only if y is still
                // above its opaque bottom at the closest receiver.
                if(eye.y*(1-dx/(min(-left.x,-right.x)*lower))<4.237f)continue;
                if(max(fabsf(z+dx*a),fabsf(z+dx*b))<w.half)return false;
            }
        }
        return true;
    }
};
struct ViewRange {
    vector<Cell> cells;
    const Cell* selected=nullptr;
    Window river,street;
    bool enabled=true,compact=true;
    void prepare(const Camera& c,float aspect){
        selected=nullptr;
        if(enabled)for(const auto& cell:cells)if(cell.contains(c.eye)){selected=&cell;break;}
        street.clear();river.clear();
        if(!selected){river.whole();street.whole();return;}
        Projector view(c,aspect);
        if(c.eye.z< -131){
            // Wet pavements only, with the entire asphalt shader distance,
            // possible height differences, offset and reflected sampling taps.
            for(float a=-265;a< -167.1f;a+=3.5f){
                if(a>c.eye.z+51||a+3.5f<c.eye.z-51)continue;
                Rect r;
                for(float h:{4.08f,4.397f}){
                    V p=V{-11.31f,h,a}-c.eye,dx=X*15.21f,dz=Z*3.5f;
                    Rect b=view.quad(p,p+dx,p+dx+dz,p+dz);
                    if(b.valid()){r.include(b.left,b.top);r.include(b.right,b.bottom);}
                }
                street.include(r,compact?.032f:.042f,compact?.044f:.061f);
            }
        }
        static const auto wedges=[](){
            std::array<V,Bearings+1> result{};
            for(int i=0;i<=Bearings;i++)result[i]=dir(i*360.f/Bearings);
            return result;
        }();
        for(int i=0;i<Bearings;i++){
            const auto& w=selected->arcs[i];
            if(w.nearWater>w.farWater)continue;
            // The last metres fade fully to sky before the distance cut on
            // the street. Keep the sky plane in case no reflection is needed.
            float l=max(0.f,w.nearWater-.05f),r=w.farWater*1.001f+.05f;
            V u=wedges[i],v=wedges[i+1],h=Y*(-c.eye.y);
            if(compact&&(!Quayside::water(c.eye,u,v,l)||l>r))continue;
            Rect e=view.quad(u*l+h,v*l+h,v*r+h,u*r+h);
            // .052 and .122 maximum wave excursion plus jitter, filtering and smear.
            river.include(e,.062f,.145f);
        }
    }
};
}
