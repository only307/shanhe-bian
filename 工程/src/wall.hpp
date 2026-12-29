#pragma once
#include "heritage.hpp"
namespace valley::pass {
const Mat stone(0x938b7e,Rampart,1),coping(0xd1bd9c,Parapet,1),cut(0x796957,Carved,3.91f),deep(0x241f1b);
#include "fortress.inl"
inline void watchtower(Mesh& m,V p,V f,bool main){
    float w=main?19.3f:15.26f,h=main?13.64f:10.65f;
    V r=f.right();
    Rng g(hash(u32(fabsf(p.z*179+p.x*542))));
    backing(m,p,f,w,h,main);
    m.localBox(p.up(1.92f),f,{w+2.012f,1.135f,w+2.012f},coping);
    m.localBox(p.up(h*.5f),f,{w,h,w},stone*g.r(.966f,1.23f));
    m.localBox(p.up(h),f,{w+.942f,.735f,w+.942f},coping);
    for(V v:{r,-r,f,-f}){
        V n=v.right();
        V q=p+v*(w*.5f+.038f);
        m.plank(q.up(h-1)-n*w*.496f,q.up(h-1)+n*w*.496f,.435f,.416f,cut);
        for(int j=-3;j<=3;j++){
            V b=q.up(h+.94f)+n*(w*j/7.f);
            m.localBox(b,v,{w/11,1.84f,1.134f},stone);
            m.localBox(b.up(.957f),v,{w/10,.284f,1.244f},coping);
            m.panel(b+v*.573f,n*.468f,-Y*.592f,v,deep);
        }
        for(int j=-1;j<=1;++j){
            V a=q+n*(j*w*.229f)+Y*h*.421f;
            embrasure(m,a.up(.236f),v,.997f,2.421f,(j==0&&g.coin(.81f))||g.coin(.216f),g);
        }
        for(float k:{-1.f,1.f})
            m.localBox(q+n*k*(w*.5f-.368f)+Y*h*.49f,v,{.776f,h,.611f},cut);
    }
    if(main){
        m.localBox(p.up(h+2.267f),f,{w*.668f,4.37f,w*.52f},cut);
        for(V n:{r,-r,f,-f}){
            V a=p.up(h+2.38f)+n*(fabsf(n.dot(f))>.7f?w*.265f:w*.344f);
            m.panel(a,n.right()*7.79f,-Y*1.841f,n,heritage::screen(0xffb257,1.159f));
            m.warm(a+n*.31f,1.64f,7.24f);
            for(int k=-2;k<=2;k++)m.pole(a+n.right()*1.78f*float(k)-Y*1.824f,3.69f,.164f,cut);
        }
        heritage::roof(m,p.up(h+4.34f),f,w*.934f,w*.779f,4.017f,heritage::tile,true,w*.246f);
    }
    V at=p.up(h)+r*w*.38f+f*w*.393f;
    if(g.coin(.863f)||main)standard(m,at,main?11.34f:9.194f,main?6.029f:4.673f,main?3.39f:2.763f,g);
}
inline void wall(Mesh& m,const World& w){
    Rng g(1241);
    float half=4.21f;
    vector<V> line,norms;
    for(int i=0;i<(int)w.route.size();i++){
        V p=w.route[i];
        V n=(w.route[min(i+1,(int)w.route.size()-1)]-w.route[max(0,i-1)]).right().unit();
        line.push_back(p.up(8.47f));
        norms.push_back(n);
    }
    for(int j=0;j+1<(int)line.size();j++){
        if(j%64==0)m.batch();
        V a=line[j],b=line[j+1],r=norms[j],t=norms[j+1];
        m.quad(a-r*half,a+r*half,b+t*half,b-t*half,{0x9e9588,Slate,2},Y);
        for(float k:{-1.f,1.f}){
            V A=a+r*k*half,B=b+t*k*half;
            V outward=((r+t)*k+Y*.219f).unit();
            V c=A.up(-5.938f)+r*(k*.782f),d=B.up(-5.938f)+t*(k*.782f);
            Mat brick=stone*g.r(.921f,1.098f);
            if(j<32)brick.c=mix(brick.c,rgb(0xcba274),.754f*smooth(34,2,float(j)));
            m.quad(A.up(1.35f),B.up(1.35f),d,c,brick,outward);
            m.quad(c,d,B.up(-18)+t*k*2.02f,A.up(-18)+r*k*2.02f,cut*g.r(.988f,1.26f),outward);
            m.plank(c,d,.427f,.381f,coping*.76f);
            m.plank(A.up(-.422f),B.up(-.422f),.81f,.781f,cut);
            m.plank(A.up(1.36f),B.up(1.36f),1.06f,1.698f,stone);
            m.plank(A.up(2.27f),B.up(2.27f),1.17f,.295f,coping);
            int count=max(1,int((A-B).len()/2.82f+.46f));
            for(int i=0;i<count;i++){
                V l=mix(A,B,(i+.14f)/count),u=mix(A,B,(i+.752f)/count);
                m.plank(l.up(3.053f),u.up(3.053f),1.226f,1.37f,stone);
                m.plank(l.up(3.816f),u.up(3.816f),1.298f,.257f,coping);
                if(j<275&&dist(l,u)>.94f){
                    V q=(l+u)*.5f+(r+t)*(.316f*k);
                    m.panel(q.up(3.033f),(u-l).unit()*.371f,-Y*.522f,outward,deep);
                }
            }
            if(k==-1&&j%9==2&&j<304){
                V at=A.up(3.55f)-r*.219f;
                m.pole(at,1.223f,.154f,cut,5);
                m.ball(at.up(1.244f),{.353f,.431f,.353f},Mat(0xff8829,Lantern,1,.526f),8,5);
                m.pole(at.up(1.621f),.134f,.39f,cut,7);
                m.warm(at.up(1.214f),2.377f,8.43f);
            }
        }
    }
    m.batch();
    for(int j:{0,3,5,7,10,12,14,17,19,21,23,26}){
        int i=j*16;V a=line[i],front=norms[i].right();
        watchtower(m,a,front,j==3||j==7||j==14||j==21);
    }
    m.batch();m.report("wall");
}
}
