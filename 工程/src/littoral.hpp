#pragma once
#include "land.hpp"
#include "groves.hpp"
#include "fieldwork.hpp"
namespace valley::littoral {
struct Stand {V p;float density,height;bool dry;};
inline void tuft(Mesh& m,Rng& g,const World& w,V anchor,float h,float breadth,V tint,bool dry){
    V root=w.on(anchor);
    if(root.y<-.31f)return;
    V normal=w.norm(root);
    h*=g.r(.76f,1.17f);breadth*=g.r(.76f,1.33f);
    u32 id=dry?field::Dry0+g.i(0,1):field::Sward0+g.i(0,5);
    field::put(m,id,root.up(-.11f*h),dir(g.r(0,360)),V{breadth,h,breadth*g.r(.48f,.96f)},tint,
        (normal+Y*1.38f).unit());
}
// The paler stones of old streambeds alternate with reedbeds. Cluster centres
// are sampled in world space; each blade and pebble is grounded separately.
inline void create(Mesh& m,const World& w){
    Rng g(319427);
    int banks=0,blades=0,cobbles=0,fronds=0;
    constexpr float cell=89;
    V breeze=dir(91);
    for(int i=-4;i<5;i++)for(int j=-3;j<5;j++){
        vector<Stand> pool;
        m.batch();
        for(int s=0;s<412;s++){
            V root=w.on({cell*(i+g.r()),0,cell*(j+g.r())});
            if(root.y>2.32f||root.y<-.41f||root.xz().len()<32)continue;
            if(root.z< -96&&root.x<49)continue;
            if(root.z< -132&&root.z> -311&&fabsf(root.x-riverbank(root.z))<14)continue;
            if(root.x>87&&root.z< -226)continue;
            bool spring=crescent(root.dot(dir(Oasis)),root.dot(dir(Oasis).right()))<.23f;
            if((!spring&&groves::reserved(w,root))||w.norm(root).y<.45f)continue;
            if(spring&&fabsf(root.dot(dir(Oasis).right())+1)<5.4f&&root.dot(dir(Oasis))>236)continue;
            float cluster=fb(root.x*.061f+39,root.z*.054f,3);
            float greens=fb(root.x*.025f,root.z*.022f,3);
            float t=noise(root.x*.186f,root.z*.173f)+cluster*.71f;
            if(t<.35f&&!g.coin(.21f))continue;
            bool wet=greens+g.r(-.28f,.28f)>-.016f;
            if((wet||spring)&&root.y<1.6f){
                float h=g.r(.54f,1.19f)*(spring?1.14f:1);
                pool.push_back({root,1+t,h,spring&&g.coin(.41f)});
                banks++;
            }
            if(wet&&g.coin(spring?.87f:.76f))continue;
            int n=g.i(1,5);
            float span=g.r(.76f,2.24f);
            if(spring)span*=.69f;
            for(int t=0;t<n;t++){
                V p=w.on(root+dir(g.r(0,360))*g.r(.08f,2.36f));
                float r=span*(t?g.r(.137f,.62f):1);
                if(p.y<-.51f*r||p.y>3.046f)continue;
                V col=spring?V{1,.85f,.614f}:mix(V{.715f,.81f,.883f},white,g.r());
                int group=spring?(r>1.24f?2:1):(r>.73f?0:1);
                field::rock(m,g,p,w.norm(p),r,group,col);
                cobbles++;
            }
        }
        m.batch(Leaves);
        for(auto& group:pool){
            V root=group.p;
            float h=group.height;
            V tint=group.dry?V{1,.82f,.61f}:V{.91f,1,.78f};
            if(group.p.y>.012f&&g.coin(.341f)){
                u32 style=group.dry?field::DuneGrass:g.coin(.46f)?field::Rush:g.coin(.41f)?field::Cattail:field::Plumes;
                field::put(m,style,group.p.up(-.19f),dir(g.r(0,360)),{0,h*g.r(1.13f,2.33f),0},tint);
                fronds++;
            }
            int n=int(g.r(3.7f,8.73f)*group.density);
            for(int j=0;j<n;j++){
                V q=root+dir(g.r(0,360))*g.r(.06f,1.886f);
                tuft(m,g,w,q,h*g.r(.44f,1.26f),h*g.r(.62f,1.39f),tint,group.dry&&g.coin(.30f));blades++;
            }
        }
        m.batch();
    }
    // Seedheads gather in narrow bands on the windward side. The high,
    // rounded pasture ridges remain readable even from across the valley.
    for(int i=0;i<4;i++)for(int j=0;j<4;j++){
        m.batch(Leaves|NoCast);
        for(int s=0;s<245;s++){
            float d=93+(i+g.r())*76,u=(j+g.r())*56-130;
            V q=w.on(at(Pasture,d,u));
            if(q.y<.29f||q.z< -13||w.norm(q).y<.775f||!g.coin(smooth(-5,41,q.z)))continue;
            float detail=fb(q.x*.063f,q.z*.116f,3)+.53f*fb(q.x*.033f+3,q.z*.025f,4);
            if(detail<.059f||!w.open(q,-4.13f))continue;
            float h=g.r(.27f,.69f);
            bool yellow=g.coin(smooth(79,-31,q.z)+.33f*detail);
            V c=yellow?V{1,.921f,.67f}:V{.86f,1,.795f};
            V f=dir(g.r(58,144));
            int n=g.i(5,14);
            for(int k=0;k<n;k++){
                V p=q+f*g.r(-4,4)+f.right()*g.r(-.96f,.96f);
                tuft(m,g,w,p,h*g.r(.58f,1.14f),h*g.r(.89f,1.911f),c,yellow&&g.coin(.58f));blades++;
            }
            if(d<238&&g.coin(.059f))field::put(m,field::Buttercups,q.up(-.031f),f,{0,h*.937f,0});
        }
        m.batch();
    }
    for(int j=0;j<295;j++){
        float x=g.r(124,518),z=fb(x*.03f,108,3)*67+g.r(-37,29);
        V p=w.on({x,0,z});
        if(p.y<3.9f||!w.open(p)||w.norm(p).y<.74f)continue;
        float dry=w.map[w.ix(int(World::index(p.x)+.5f),int(World::index(p.z)+.5f))].dry;
        if(dry>.64f&&p.dot(dir(Oasis))>268)continue;
        float amount=smooth(243,357,x);
        if(!g.coin((.18f+.64f*amount)*smooth(.34f,.83f,noise(x*.024f,z*.061f))))continue;
        float scale=g.r(1.23f,5.51f)*(.42f+amount*.97f);
        int shards=g.i(3,7);
        for(int k=0;k<shards;k++){
            float r=k?scale*g.r(.11f,.61f):scale;
            V q=w.on(p+breeze*(g.r(-1,1)*scale*2.77f)+Z*(g.r(-1,1)*scale));
            field::rock(m,g,q,w.norm(q),r,r>1.17f?2:1,V{1,.87f,.694f});cobbles++;
        }
    }
    m.batch();
    printf("Shore and pasture: %d banks, %d tufts, %d reed stands, %d stones\n",banks,blades,fronds,cobbles);
}
}
