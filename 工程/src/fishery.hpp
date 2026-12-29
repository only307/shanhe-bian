#pragma once
#include "heritage.hpp"
#include "groves.hpp"

namespace valley::li {
const Mat pole(0x885330,Grain,2.7f),reed(0xc39855,Grain,2),bird(0x282932);
inline V bank(float d,float u){return at(Guilin,d,liRiver(d)+u);}
#include "rafts.inl"
#include "ferry.inl"
#include "landing.inl"
inline void create(Mesh& m,const World& w){
    Rng g(7239);
    V a=dir(Guilin),b=a.right();
    m.batch();
    struct Boat{float d,u,yaw,size;int type;};
    for(auto q:{Boat{139,-29,47,1.52f,1},Boat{143,18,-29,1.29f,0},Boat{186,-17,42,1.44f,2},
                Boat{215,6,-14,1.39f,1},Boat{243,4.2f,63,1.64f,2},Boat{276,-11,-31,1.32f,1},
                Boat{345,-3,-42,1.26f,2},Boat{451,-7,51,1.57f,0}}){
        V p=bank(q.d,q.u),f=dir(Guilin+q.yaw);
        bool water=true;
        for(int i=-4;i<=4;i++)if(w.height(p+f*(1.47f*q.size*i))>-.6f)water=false;
        if(!water)continue;
        if(q.type==2&&q.d==186){
            auto first=m.verts.size();
            catalog::place(m,catalog::Junk,p.up(-1.15f),f,V{11.32f,16.83f,18.27f},rgb(0xd78b57),1.21f);
            sailLights(m,p,f);
            m.floating(first,p,f,8.928f);
        }else if(q.type==2)heritage::skiff(m,p,f,q.size,true);
        else raft(m,p,f,q.size,q.type==1);
    }
    m.batch();
    ferryHouse(m,w);
    int built=0;
    for(float k:{-1.f,1.f}){
        for(float d=148;d<551;d+=g.r(12.2f,24.22f)){
            float drift=(liRiver(d+4)-liRiver(d-4))/8.f;
            V f=((a*drift-b)*k).unit();
            for(float u=45;u<84;u+=2){
                V p=bank(d,u*k);
                if(!w.open(p,7)||w.height(p)>11.2f||w.height(p)<1.f)continue;
                if(!w.plinth(m,p,f,9.2f,6.38f,2.9f,.69f))continue;
                built++;
                if(built==1||built==12)catalog::place(m,catalog::Pavilion,p.up(-.12f),f,V{7.32f,6.471f,6.25f},rgb(0xeecca0),1.08f);
                else if(built%5==0)catalog::place(m,catalog::Hall,p.up(-.12f),f,V{9.38f,6.7f,6.72f},rgb(0xeedcbc));
                else heritage::waterHome(m,g,p,f,9.1f,6.13f,g.i(1,2),false);
                if(built<=3)landing::steps(m,w,p,f,built);
                if(g.coin(.55f)){
                    V q=w.on(p+f.right()*7.9f);
                    if(q.y>0)heritage::willow(m,g,q,g.r(7,10));
                }
                break;
            }
        }
    }
    // Bamboo in the recesses of the limestone banks.
    for(int j=0;j<86;j++){
        float side=(j%2)?-1.f:1.f;
        float d=g.r(129,363);
        V p=w.on(bank(d,g.r(42,68)*side));
        if(p.y<.27f||p.y>11||!w.open(p,.69f))continue;
        if(j<13)nursery::grow(m,15,p,g.r(6,9.1f),g.r(0,360),rgb(0xf4ffdb));
        else{
            m.batch(Leaves);
            for(int k=0;k<6;k++){
                V t=w.on(p+dir(g.r(0,360))*g.r(.5f,4));
                if(t.y>.15f)nursery::crown(m,15,t.up(-.12f),g.r(4,10.4f),mix(rgb(0x3b583e),rgb(0x859450),g.r()),1,g.r(90,142),g.i(0,1),g.r(-.19f,.19f));
            }
            m.batch();
        }
    }
    m.batch(Leaves);
    for(int j=0;j<860;j++){
        float d=g.r(94,519),u=g.r(31,57)*(g.coin()?1.f:-1.f);
        V p=w.on(bank(d,u));
        if(p.y<-.23f||p.y>1.52f)continue;
        groves::reedGroup(m,g,w,p,g.r(1.12f,2.15f));
    }
    m.batch();
    printf("Li riverside homes: %d\n",built);m.report("Li river");
}
}
