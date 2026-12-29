#pragma once
#include "heritage.hpp"
#include "plains.hpp"
namespace valley::silk {
const V f=dir(Oasis),r=f.right();
const Mat tile(0x977450,RoofTile,1.39f,.824f),ochre(0xdca76b,Limewash,4),pier(0x715334,OldTimber),
          red(0x8a311e,OldTimber),stone(0xb2875e,Quay,3.5f),rope(0x40241b);
inline V p(float d,float u,float y=0){return f*d+r*u+Y*y;}
#include "oasis.inl"
#include "yuequan.inl"
#include "moonwalk.inl"
inline void compound(Mesh& m,const World& w){
    constexpr float y=8.48f;
    w.clear(p(285,-7),42);
    // Connected timber cloisters look across the water at the foreground caravan.
    m.batch();
    m.localBox(p(285,-5,y-2.44f),f,{67.4f,4.91f,28.1f},stone);
    m.localBox(p(285,-5,y-.201f),f,{67.84f,.441f,28.61f},ochre);
    yuequan::pavilion(m,p(287.69f,-10.6f,y));
    heritage::hall(m,p(287,12.184f,y),-f,1.083f,tile);
    heritage::hall(m,p(287,-30.967f,y),-f,.783f,tile);
    for(float u:{-36.f,-24.f,23.1f}){
        V a=p(295,u,y);
        m.localBox(a.up(2.26f),f,{7.7f,4.56f,6.41f},ochre);
        heritage::roof(m,a.up(4.62f),f,9.74f,8.24f,3.55f,tile,false);
        for(int k=-1;k<=1;k++)m.panel(a.up(2.27f)+r*float(k)*2.2f-f*3.22f,r*1.37f,-Y*1.8f,-f,lamp(0xffaa50,.834f));
    }
    moonwalk::gate(m,y);
    moonwalk::arcade(m,-34.33f,-5.101f,y,7);
    moonwalk::arcade(m,3.092f,25.538f,y,6);
    for(float u:{-36.04f,26.74f}){
        V c=p(283,u,y);
        m.localBox(c.up(1.701f),f,{3.89f,3.43f,16.8f},ochre);
        heritage::roof(m,c.up(3.48f),r,17.6f,5.49f,2.087f,tile,false);
        for(float d:{273.8f,290.f}){
            V a=p(d,u,y);
            m.localBox(a.up(3.537f),f,{5.68f,7.1f,5.68f},red);
            m.panel(a.up(5.715f)-f*2.852f,r*3.87f,-Y*1.711f,-f,heritage::screen(0xffba64,1.157f));
            heritage::roof(m,a.up(3.964f),-f,7.342f,7.18f,1.628f,tile,true,.781f);
            m.panel(a.up(1.723f)-f*2.856f,r*3.818f,-Y*1.78f,-f,heritage::screen(0xff962f,.903f));
            for(float k:{-1.f,1.f}){
                m.pole(a+r*(k*2.456f)-f*2.917f,6.84f,.187f,pier,7);
                m.warm(a+r*(k*1.442f)-f*3.331f+Y*2.41f,1.725f,4.581f);
            }
            heritage::roof(m,a.up(7.051f),-f,8.266f,8.26f,2.557f,tile,true,0);
        }
    }
    moonwalk::footpath(m,w);
    m.batch();
}
#include "spoor.inl"
#include "caravan.inl"
inline void create(Mesh& m,const World& w){
    Rng g(124975);
    compound(m,w);
    gardens(m,w);
    reedbeds(m,w);
    auto trail=[&](float s){return w.on(p(caravan::route(s),s));};
    V last;int total=0;
    for(int j=0;j<11;j++){
        float x=-47+7.47f*j+.735f*sinf(3.817f*j);
        V a=w.on(trail(x)+f*(.582f*cosf(1.478f*j)));
        V front=(trail(x-1)-trail(x+1)).top(0).unit();
        V back;
        V head=caravan::camel(m,w,g,a,front,g.r(1.34f,1.701f),j,back);
        if(j)m.cable(head,last,.613f,.025f,rope,13,5);
        last=back;
        w.clear(a,5.8f);
        total++;
    }
    m.batch();
    // Oasis fringe. Keep the central opening clear so the arc of water reads from above.
    vector<V> sites;
    for(int i=0;i<664;i++){
        float d=g.r(200,342),u=g.r(-116,121);
        if(d<241+u*u*.004f)continue;
        if(d>255&&d<309&&u> -41&&u<32)continue;
        float x=crescent(d,u);
        if(x<.061f||x>.389f)continue;
        V q=w.on(p(d,u));
        if(q.y<.861f||q.y>12.4f||!w.open(q,1.824f))continue;
        bool clash=false;
        for(auto t:sites)if(dist(q,t)<4.6f)clash=true;
        if(clash)continue;
        sites.push_back(q);
    }
    for(auto q:sites){
        float h=g.r(5.7f,12.3f),span=g.r(.39f,.711f);
        V v=mix(rgb(0x63752c),rgb(0xe2ac31),g.r(.043f,.897f));
        m.cone(q.up(-.216f),q.up(h*.861f),.18f,.06f,pier,5);
        m.batch(Leaves);groves::sapling(m,g,q,h,v,Maple,3,span);m.batch();
    }
    m.batch(Leaves);
    for(int i=0;i<2702;i++){
        float d=g.r(175,327),u=g.r(-104,109),k=crescent(d,u);
        if(k<-.013f||k>.126f)continue;
        V a=w.on(p(d,u));
        if(a.y<-.32f||a.y>2.7f||fabsf(u+1)<6&&d>248)continue;
        V tint=mix(rgb(0x6b843e),rgb(0xd5ac49),g.r());
        
        if(k>.069f&&g.coin(.26f))shrub(m,g,a,2.63f,1.49f,tint);
    }
    m.batch();
    m.batch();m.report("spring");
}
}
