#pragma once
#include "mesh.hpp"
#include "nursery.hpp"
namespace valley {
inline void leafClump(Mesh& m,Rng& g,V p,float w,float h,V col,int type=Canopy,int planes=3,float ao=.64f){
    float rot=g.r(0,180);
    for(int i=0;i<planes;i++){
        V axis=dir(rot+180.f*i/planes);
        V side=axis.right();
        V top=(Y+axis*g.r(-.35f,.35f)).unit();
        V n=(Y*.74f+side*g.r(-.23f,.23f)+axis*g.r(-.47f,.47f)).unit();
        m.card(p,side*w,top*h,n,{col*g.r(.88f,1.1f),u32(type)},ao,1.f);
    }
}
inline void meadow(Mesh& m,Rng& g,V p,float radius,float h,V color,int count,int kind=Grass){
    for(int k=0;k<count;k++){
        V pos=p+dir(g.r(0,360))*g.r(0,radius);
        float height=h*g.r(.48f,1.28f);
        V tilt=dir(g.r(0,360));
        V a=Y*height+tilt*g.r(-.22f,.22f)*height;
        m.card(pos+a*.47f,tilt.right()*(height*g.r(1,1.68f)),a,(Y+tilt*.6f).unit(),
          Mat(color*g.r(.8f,1.25f),kind),.31f,1);
    }
}
inline void shrub(Mesh& m,Rng& g,V p,float w,float h,V color,bool rich=false){
    if(!rich){leafClump(m,g,p.up(h*.47f),w,h,color,Canopy,3,.34f);return;}
    for(int i=0;i<15;i++){
        V v=g.unit();v.y=fabsf(v.y);
        leafClump(m,g,p.up(h*.19f)+v*V{w*.35f,h*.56f,w*.35f},w*g.r(.36f,.65f),h*g.r(.48f,.86f),
                  color*(.7f+.45f*v.y),Leaf,2,.56f);
    }
}
inline void orchard(Mesh& m,Rng& g,V base,float h,V col,int detail=1,bool narrow=false){
    if(nursery::ready){
        int candidates[]={0,2,3,5,6,1,3};
        int species=narrow?6:candidates[g.i(0,6)];
        if(detail>1)species=base.z< -242?3:(base.z< -203?0:5);
        if(detail>0&&base.z< -127&&base.z> -293&&fabsf(base.x)<41){
            V tint=mix(white,col*1.87f,.34f);
            if(species==5)tint=V{1.32f,.79f,.64f};
            nursery::grow(m,species,base.up(-.052f),h,g.r(0,360),tint,narrow?.88f:1.02f,detail>1?.386f:.311f);
        }else{
            m.batch(Leaves);
            nursery::crown(m,species,base,h,col,1.f,atan2f(-base.x,-base.z)/Rad,g.i(0,1),g.r(-.13f,.13f),-.19f);
            m.batch();
        }
        return;
    }
    // Individual trunks, branch forks and small leaf sprays for trees close to the path.
    Mat bark(0x604e3c,Bark,1.76f);
    V bend=dir(g.r(0,360))*g.r(.025f,.066f)*h;
    V p=base.up(h*.255f)+bend*.46f,top=base.up(h*.823f)+bend;
    float thick=h*(narrow?.016f:.021f);
    m.cone(base.up(-.16f),p,thick*1.63f,thick,bark,detail?8:5,false);
    m.cone(p,top,thick,.012f,bark,detail?7:4,false);
    if(detail>1)for(int j=0;j<7;j++){
        V v=dir(51.f*j+9);
        m.cone(base.up(.33f),base+v*thick*2.6f,thick*.76f,.021f,bark,6,false);
    }
    struct Tip {V p; float rad;V tint;};
    vector<Tip> tips,outer;
    Rng twig(51714+int(fabsf(base.z*367)));
    int branches=detail>1?16:detail?9:5;
    for(int j=0;j<branches;j++){
        float q=(j+g.r(.06f,.88f))/branches;
        V n=dir(134.3f*j+g.r(0,51));
        V root=mix(p,top,q*.9f);
        float reach=h*(narrow?.151f:.307f)*g.r(.64f,1.03f)*sqrtf(1-q*.78f);
        V high=root+n*reach+Y*g.r(.11f,.26f)*h;
        V mid=mix(root,high,.5f)+n.right()*reach*g.r(-.27f,.21f);
        if(detail){
            if(detail>1){
                V elbow=mix(root,mid,.388f)+n.right()*(reach*twig.r(-.056f,.087f))+Y*(reach*twig.r(.027f,.106f));
                float r=thick*(.82f-.43f*q);
                m.cone(root,elbow,r,r*.78f,bark,8,false);
                m.cone(elbow,mid,r*.8f,r*.433f,bark,8,false);
                m.ball(elbow,white*(r*.784f),bark,7,4);
                m.cone(mid,high,r*.454f,.012f,bark,6,false);
                // A loose fringe below the crown leaves glimpses of sky between leaflets.
                for(int l=0;l<5;l++){
                    V node=mix(elbow,mid,twig.r(.17f,1));
                    V ray=dir(twig.r(0,360));
                    V q1=node+ray*twig.r(.17f,.52f)+Y*twig.r(.13f,.42f);
                    m.cone(node,q1,.024f,.011f,bark,6,false);
                    for(int u=0;u<3;u++){
                        V q2=q1+ray*twig.r(.04f,.32f)+ray.right()*twig.r(-.33f,.33f)+Y*twig.r(-.28f,.16f);
                        m.cone(q1,q2,.012f,.0036f,bark,4,false);
                        outer.push_back({q2,twig.r(.24f,.567f),mix(col,rgb(0xc8a943),twig.r(.01f,.393f))});
                    }
                }
            }else{
                m.cone(root,mid,thick*.65f,thick*.375f,bark,5,false);
                m.cone(mid,high,thick*.38f,.014f,bark,5,false);
            }
        }
        tips.push_back({high,h*(narrow?.21f:.36f)*g.r(.69f,1.09f),col*(.76f+.27f*q)});
        if(detail>1)for(int k=0;k<4;k++){
            V branch=mix(mid,high,g.r(.04f,.93f));
            V tip=branch+(n*.36f+n.right()*g.r(-1.05f,1.12f))*reach*.6f+Y*(h*g.r(.07f,.16f));
            m.cone(branch,tip,.025f,.005f,bark,4,false);
            tips.push_back({tip,h*(narrow?.141f:.215f)*g.r(.74f,1.15f),col*g.r(.82f,1.13f)});
        }
    }
    m.batch(Leaves);
    for(auto& t:outer)leafClump(m,twig,t.p,t.rad,t.rad*.78f,t.tint,Leaf,2,.56f);
    for(auto& t:tips){
        if(detail>1){
            for(int k=0;k<3;k++){
                V n=g.unit();
                V here=t.p+n*t.rad*.31f;
                float size=g.r(.48f,.94f)*t.rad;
                leafClump(m,g,here,size,size*g.r(.68f,1.05f),t.tint*(.92f+.14f*n.y),Leaf,2,.57f);
            }
        }else leafClump(m,g,t.p,t.rad,t.rad*.87f,t.tint,Canopy,2,.56f);
    }
    m.batch();
}
inline void poplar(Mesh& m,Rng& g,V p,float height,V color,float width=.46f){
    V q=p.up(.48f*height);
    float phi=g.r(0,180);
    for(int k=0;k<3;k++){
        V a=dir(phi+k*60);m.card(q,a*(width*height),Y*height,(a.right()*.24f+Y).unit(),Mat(color,Fir),.61f);
    }
}
inline V forestColor(float warm,float gold,Rng& g){
    V cool=mix(rgb(0x203e34),rgb(0x667c44),g.r());
    V hot=mix(rgb(0x8c3722),rgb(0xe7641e),g.r());
    V yellow=mix(rgb(0xe99326),rgb(0xf4c953),g.r());
    return mix(cool,mix(hot,yellow,gold),warm);
}
inline void stones(Mesh& m,Rng& g,V p,float scale,Mat color,int rings=3,int sides=7){
    float phi=g.r(-1,1);
    V shape{g.r(.68f,1.41f),g.r(.51f,1.1f),g.r(.76f,1.13f)};
    u32 first=u32(m.verts.size());
    for(int i=0;i<=rings;i++){
        float a=(float(i)/rings-.5f)*Pi;
        for(int j=0;j<=sides;j++){
            V d=dir(phi*24+360.f*(j%sides)/sides);
            V n=d*cosf(a)+Y*sinf(a);
            V t=n*shape*(scale*g.r(.76f,1.24f));
            auto idx=m.vert(p+t,n,color,{j*scale/sides,i*scale/rings},.35f+.65f*i/rings);
            if(j==sides)m.verts[idx].pos=m.verts[idx-sides].pos;
            if(i&&j)m.id4(idx-sides-2,idx-sides-1,idx,idx-1);
        }
    }
}
}
