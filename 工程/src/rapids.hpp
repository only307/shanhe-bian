#pragma once
#include "land.hpp"
#include "fieldwork.hpp"
#include "groves.hpp"
namespace valley::melt {
// Store streamwise travel time as a texture coordinate. With a constant
// temporal phase this yields a continuous flow of varying speed.
inline void create(Mesh& m,const World& w){
    struct Obstacle {float d,s,r;};
    vector<Obstacle> rapids;
    V f=dir(Pasture),r=f.right();
    auto point=[&](float d,float a){return f*d+r*(centre(d)+a);};
    m.batch();Rng g(994621);
    for(int i=0;i<129;i++){
        float d=g.r(376,531);
        float width=g.r(1.19f,5.62f)*(1+.34f*smooth(.21f,.64f,grade(d)));
        float a=(g.coin()?1:-1)*half(d)*g.r(.656f,1.861f);
        if(i<19){d=g.r(385,448);a=g.r(-3.9f,3.9f);width=g.r(1.64f,3.27f);}
        V q=w.on(point(d,a));
        if(fabsf(a)<half(d)*1.1f){
            q.y=max(q.y,level(d)-width*g.r(.042f,.224f));
            rapids.push_back({d,centre(d)+a,width*.5f});
        }
        field::rock(m,g,q,(Y+w.norm(q)).unit(),width,g.coin(.482f)?0:2,V{.72f,.783f,.842f});
    }
    for(int i=0;i<9;i++){
        float d=g.r(538,553),a=g.r(-7,7);
        V q=w.on(point(d,a));q.y=max(q.y,level(d)-.81f);
        field::rock(m,g,q,Y,g.r(3.6f,7.89f),0,V{.85f,.916f,.836f});
    }
    // Several exposed shelves split the cascade. Position each scanned
    // boulder relative to the local waterline instead of a fixed sea datum.
    for(int k=0;k<72;++k){
        float d=g.r(381,455),side=g.coin()?1.f:-1.f;
        float slot=half(d)*g.r(.86f,1.46f);
        V q=w.on(point(d,side*slot));
        float size=g.r(1.27f,5.84f);
        if(grade(d)>.356f)size*=1.216f;
        q.y=min(q.y,level(d)+g.r(.42f,1.53f));
        field::rock(m,g,q,(w.norm(q)+Y).unit(),size,0,V{.651f,.747f,.649f});
    }
    m.batch(Leaves);
    for(int k=0;k<237;k++){
        float d=g.r(372,511),side=g.coin()?1.f:-1.f;
        float edge=half(d)+g.r(2.64f,21.7f);
        float patch=fb(.101f*d,.089f*edge+side*32,4);
        if(patch<-.102f||d<389&&side<0&&edge<12)continue;
        V q=w.on(point(d,side*edge));
        if(q.y<level(d)+.34f||q.y<.16f||w.norm(q).y<.573f)continue;
        bool tall=g.coin(.37f*sat(patch+.62f));
        float height=tall?g.r(5.11f,11.81f):g.r(1.49f,4.84f);
        V tint=mix(rgb(0x294832),rgb(0x93a351),g.r());
        if(tall)groves::sapling(m,g,q.up(-.283f),height,tint*.784f,Fir,3,1.12f);
        else wood::grow(m,g.i(7,11),q.up(-height*.174f),height,tint,1.21f,g.r(-122,-102),g.i(0,1),g.r(-.154f,.154f));
    }
    m.batch(NoCast);
    constexpr int Nx=21,Nd=363;
    float flow=0;
    u32 first=(u32)m.verts.size();
    for(int j=0;j<Nd;j++){
        float d=373+j*.5f;
        float slope=grade(d);
        float bank=half(d),curve=centre(d);
        float turn=(centre(d+1)-centre(d-1))*.5f;
        float speed=(1.85f+4.91f*sqrtf(slope))*(.56f+2.46f/bank);
        flow+=.5f*sqrtf(1+turn*turn+slope*slope)/speed;
        float bend=centre(d-1)+centre(d+1)-2*curve;
        for(int i=0;i<Nx;i++){
            float side=2.f*i/(Nx-1)-1;
            float a=side*(bank+3.26f);
            V p=point(d,a);
            float current=fb(p.x*.304f,p.z*.424f,3);
            float fall=smooth(.044f,.627f,slope);
            float collision=0;
            for(auto rock:rapids){
                float ds=(a+curve)-rock.s;
                float dd=d-rock.d;
                float trail=gauss((dd+rock.r)/(rock.r*2.61f))*gauss(ds/(rock.r*1.161f));
                collision=max(collision,trail);
            }
            float freshet=fall*.66f+.13f*sat(fabsf(a)/bank)+.733f*collision+.19f*current;
            p.y=level(d)+(.074f+.253f*fall)*current+.13f*collision+std::clamp(-bend*a*.272f,-.235f,.235f);
            V n=(Y-f*slope+r*(bend*.273f)).unit();
            float shelter=smooth(.21f,2.24f,p.y-w.height(p));
            float opacity=smooth(.01f,1.3f,p.y)*smooth(552,537,d);
            V color{fall,sat(freshet),shelter};
            V2 uv={a*.137f+.036f*current,flow*.686f+.033f*a*turn+.084f*current};
            u32 v=m.vert(p,n,Mat(color,Rapids,1,opacity),uv);
            if(i&&j){m.id3(v-Nx-1,v-1,v-Nx);m.id3(v-1,v,v-Nx);}
        }
    }
    printf("Meltwater: %u vertices, %zu flow obstacles\n",(u32)m.verts.size()-first,rapids.size());
    m.batch();
}
}
