#pragma once
#include "eco.hpp"
#include "models.hpp"
#include "land.hpp"
#include "fieldwork.hpp"
#include "woodland.hpp"
namespace valley::heritage {
const Mat tile(0x404952,RoofTile,1.73f),ridge(0x635e54,Carved,4.2f),
    timber(0x623723,OldTimber),cinnabar(0x9e3924,OldTimber),lime(0xefe9d9,Limewash),rock(0x948e80,Quay,5.3f);
inline Mat screen(u32 c,float strength){return {c,Lattice,1,strength*.27f};}
inline void lanterns(Mesh& m,V a,V b,int count,float w=.26f){
    Mat mat(0xff5718,Lantern,1,.415f);
    for(int i=0;i<count;i++){
        V p=mix(a,b,(i+.5f)/count);
        m.ball(p,{w,w*1.247f,w},mat,8,6);
        m.pole(p.up(w),w*.91f,w*.093f,timber,4,false);
        m.pole(p.up(-w*1.137f),w*.23f,w*.49f,timber,6,false);
        m.pole(p.up(-w*1.962f),w*.934f,w*.081f,cinnabar,4,false);
        m.warm(p,1.16f,2.587f+5.71f*w);
    }
}
// Rectangular hip-and-gable roof. Corners rise, the eaves sag and the hip runs to a short ridge.
inline void roof(Mesh& m,V p,V f,float w,float d,float h,Mat tiles=tile,bool detail=true,float top=-1){
    V side=f.right();
    float r=top<0?max(.0f,(w-d)*.5f):top;
    auto surface=[&](int face,float s,float t){
        bool end=face%2==1;float k=face<2?1.f:-1.f;
        float bend=powf(fabsf(s),3.71f)*h*.277f;
        V lower=(end?side*(w*.5f*k)+f*(s*d*.5f):side*(w*s*.5f)+f*(d*k*.5f));
        V upper=side*(end?k*r:s*r);
        return p+mix(lower,upper,t)+Y*(h*(t*.63f+.37f*t*t)+bend*sq(1-t));
    };
    int n=detail?8:4,l=detail?3:2;
    for(int face=0;face<4;face++){
        for(int j=0;j<n;j++){
            float u=j*2.f/n-1,v=(j+1)*2.f/n-1;
            V e=surface(face,u,0),b=surface(face,v,0);
            m.quad(e,b,b.up(-h*.13f),e.up(-h*.13f),ridge);
            for(int z=0;z<l;z++){
                V a=surface(face,u,z/(float)l),q=surface(face,v,z/(float)l);
                V c=surface(face,v,(z+1)/(float)l),r0=surface(face,u,(z+1)/(float)l);
                V normal=(q-a).cross(r0-a).unit();
                if(normal.y<0)normal=-normal;
                m.quad(a,q,c,r0,tiles,normal);
                if(j==0&&detail)m.tube(a.up(.045f),r0.up(.045f),h*.052f,ridge,6,false);
            }
        }
    }
    if(r>.01f)m.plank(p.up(h)-side*(r+.17f),p.up(h)+side*(r+.17f),h*.125f,h*.16f,ridge);
}
inline void pagoda(Mesh& m,V p,V f,float scale,int floors=5,bool desert=false){
    float r=6.95f*scale,y=0;
    Mat tiles=desert?Mat(0x625644,RoofTile,1.741f):Mat(0x373c41,RoofTile,1.85f);
    m.cone(p.up(-1.86f*scale),p.up(.39f*scale),r*1.52f,r*1.39f,rock,8);
    y=.38f*scale;
    for(int l=0;l<floors;l++){
        float a=float(l)/floors,w=r*(1-.53f*a),h=scale*(l?3.437f:5.27f);
        V c=p.up(y);
        m.localBox(c.up(h*.477f),f,{w*1.39f,h,w*1.39f},desert?timber:lime);
        for(V n:{f,-f,f.right(),-f.right()}){
            V q=c+n*(w*.70f);
            m.panel(q.up(h*.55f),n.right()*(w*1.29f),-Y*(h*.66f),n,screen(0xffab4c,.768f+.124f*cosf(l*3.56f)));
            for(float x:{-.37f,.37f})m.warm(q+n*.49f+n.right()*(x*w)+Y*(h*.52f),1.42f,6.71f);
            for(int j=-2;j<=2;j++)m.pole(q+n.right()*(w*.312f*j)+n*.066f,h,.169f*scale,cinnabar,6);
            m.plank(q.up(h*.28f)-n.right()*w*.712f,q.up(h*.28f)+n.right()*w*.712f,.27f*scale,.214f*scale,timber);
            if(l==0||l==floors-1){
                m.orb(q+n.right()*w*.823f+n*(w*.22f)+Y*h*.777f,.298f*scale,lamp(0xff702e,1.66f),7,4);
            }
        }
        m.localBox(c.up(h-.118f*scale),f,{w*1.78f,.368f*scale,w*1.78f},timber);
        float lift=scale*(l==floors-1?4.36f:2.584f)*(1-.238f*a);
        float reach=desert?(2.873f-.186f*a):2.39f;
        if(desert){
            for(V side:{f,-f,f.right(),-f.right()}){
                V e=c.up(h-.36f)+side*w*.881f;
                m.plank(e-side.right()*w*.909f,e+side.right()*w*.909f,.421f,.413f,timber);
                for(int j=-3;j<=3;j++){
                    V q=e+side.right()*(j*.291f*w);
                    m.plank(q-side*(w*.128f)-Y*.341f,q+side*.276f*w+Y*.392f,.261f,.237f,timber);
                }
                V wick=e+side*w*.311f-Y*.65f;
                if(l%2==0)lanterns(m,wick-side.right()*w*1.45f,wick+side.right()*w*1.45f,3,.235f*scale);
            }
        }
        roof(m,c.up(h),f,w*reach,w*reach,lift*(desert?1.12f:1.f),tiles,true,0);
        y+=h+lift*(l==floors-1?1:.548f);
        if(l+1<floors){
            m.localBox(p.up(y),f,{w*1.78f,.345f*scale,w*1.78f},cinnabar);
            for(V n:{f,-f,f.right(),-f.right()}){
                V b=p.up(y+.57f*scale)+n*w*.83f;
                m.plank(b-n.right()*w*.849f,b+n.right()*w*.849f,.165f*scale,.115f*scale,timber);
                for(int j=-3;j<=3;j++)m.pole(b.up(-.562f*scale)+n.right()*(w*.26f*j),.718f*scale,.079f*scale,cinnabar,5,false);
            }
        }
    }
    m.cone(p.up(y),p.up(y+scale*5.62f),scale*.463f,.03f,timber,9);
    for(int k=0;k<5;k++)m.orb(p.up(y+(.6f+k*.76f)*scale),(.604f-.069f*k)*scale,{0xd5aa54,Gilt},8,4);
}
inline void hall(Mesh& m,V p,V f,float size,Mat tiles=tile){
    V q=f.right();
    m.localBox(p.up(-.44f*size),f,{18*size,1.1f*size,10.84f*size},rock);
    m.localBox(p.up(2.21f*size),f,{14*size,4.52f*size,6.67f*size},timber);
    for(float side:{1.f,-1.f}){
        V a=p+f*side*size*3.34f;
        V normal=f*side;
        float tone=.59f+.289f*cosf(p.x*.311f+p.z*.248f);
        m.localBox(a.up(3.491f*size),f,{14.171f*size,.271f*size,1.925f*size},timber);
        for(float h:{1.017f,3.433f,4.124f}){
            V beam=a.up(h*size)+normal*(.903f*size);
            m.localBox(beam,f,V{14.43f,h>2?.213f:.141f,.238f}*size,h>3?timber:cinnabar);
        }
        for(int k=-3;k<=3;k++){
            V b=a+q*size*(k*2.07f);
            V pillar=b+normal*(.86f*size);
            float lit=tone*(.892f+.29f*cosf(k*1.931f+p.x+p.z*.227f));
            m.panel(b.up(2.147f*size)+normal*(.031f*size),q*(size*1.804f),-Y*(size*2.199f),normal,
                screen(k%3?0xffb565:0xffcf8b,lit));
            m.localBox(b.up(.729f*size),f,V{1.829f,.571f,.127f}*size,timber*1.28f);
            m.localBox(b.up(2.217f*size)+normal*(.073f*size),f,V{.066f,2.294f,.089f}*size,timber);
            m.pole(pillar,4.551f*size,.164f*size,cinnabar);
            m.pole(pillar,.43f*size,.313f*size,rock);
            m.localBox(pillar.up(3.817f*size),f,V{.487f,.275f,.44f}*size,cinnabar);
            m.localBox(pillar.up(3.99f*size),f,V{.161f,.226f,1.917f}*size,timber);
            m.localBox(pillar.up(4.211f*size),f,V{.828f,.218f,.231f}*size,cinnabar);
        }
        for(int j=-2;j<=2;j+=2){
            V q0=a.up(3.162f*size)+q*(2.07f*j+.971f)*size+normal*1.211f*size;
            m.localBox(q0.up(.791f*size)-normal*(.184f*size),f,V{.123f,.163f,.794f}*size,timber);
            m.pole(q0,.769f*size,.028f*size,timber,5);
            lanterns(m,q0,q0,1,.218f*size);
        }
    }
    roof(m,p.up(size*4.27f),f,size*19.62f,size*11.92f,size*3.57f,tiles,true,size*5.37f);
}
#include "riverlife.inl"
#include "canalroof.inl"
#include "markethouse.inl"
inline void waterHome(Mesh& m,Rng& g,V p,V f,float w,float d,int floors,bool rich=true){
    Mat wall=mix(rgb(0xc3bca7),rgb(0xfffbe8),g.r());
    wall.id=Limewash;wall.s=3.814f;
    Mat dark=tile*g.r(.62f,1.18f);
    V r=f.right();
    float h=3.147f*floors+.24f;
    Rng items(hash(u32(fabsf(p.x*3922+p.z*6443))));
    bool rearAwning=rich&&items.coin(.74f);
    bool close=p.xz().len()<309;
    bool balcony=rich&&close&&floors>1&&items.coin(.64f);
    Rng frontage(hash(items.s+0x81c331));
    bool faces=rich&&close&&f.dot(-p.top(0).unit())>.471f;
    bool shop=faces&&w>5.86f&&frontage.coin(.794f);
    bool upper=rich&&close&&floors>1&&(faces||balcony)&&frontage.coin(.742f);
    m.localBox(p.up(h*.5f),f,{w,h,d},wall);
    m.localBox(p.up(.27f),f,{w+.131f,.662f,d+.112f},ridge);
    for(int k=0;k<floors;k++){
        V a=p.up(1.69f+k*3.147f)+f*(d*.5f+.064f);
        int bays=max(2,int(w/2.4f));
        float span=w/(bays+.32f);
        if(shop&&!k){
            bool open=frontage.coin(.834f);
            market::frontage(m,p+f*(d*.5f),f,w,bays,frontage,open);
        }
        for(int j=0;j<bays;j++){
            float x=(j-(bays-1)*.5f)*span;
            bool lit=g.coin(.619f);
            Mat tint=lit?screen(g.coin(.78f)?0xffaa53:0xffd58e,g.r(.56f,1.89f)):Mat(0x577383,Lattice,1,0);
            if(lit){
                float radius=g.r(3.61f,5.62f),intensity=g.r(.463f,1.036f);
                if(!shop||k)m.warm(a+r*x+f*.421f,intensity,radius);
            }
            if(shop&&!k)continue;
            if(upper&&k){
                market::upper(m,a+r*x,f,span,tint,frontage,balcony?.637f:.173f);
                continue;
            }
            m.localBox(a+r*x,f,{span*.706f,1.574f,.14f},timber);
            m.panel(a+r*x+f*.075f,r*(span*.58f),-Y*1.309f,f,tint);
            if(rich)for(int i=-1;i<=1;i++)m.localBox(a+r*(x+i*span*.184f)+f*.102f,f,{.069f,1.326f,.071f},timber);
        }
        V b=a-f*(d+.135f);
        for(int j=-1;j<=1;j++){
            bool lit=!g.coin();
            if(k==0&&j==0&&rearAwning)continue;
            V mid=b+r*(j*w*.275f);
            shutters(m,mid,-f,1.346f,1.436f,lit,screen(0xffbe66,items.r(.789f,1.18f)),rich&&close);
            if(lit)m.warm(mid-f*.316f,.73f,3.86f);
        }
        for(int side:{-1,1}){
            V n=r*float(side);
            V c=p.up(1.79f+k*3.147f)+n*(w*.5f+.02f);
            bool lit=rich&&g.coin(.492f);
            shutters(m,c,n,1.213f,1.271f,lit,screen(0xffb864,1.135f),rich&&close);
            if(k==0&&rich&&close&&items.coin(.48f)){
                V door=p+n*(.5f*w+.084f);
                float wide=min(d*.77f,4.59f);
                V lintel=door.up(2.735f);
                m.plank(lintel-f*(wide*.5f),lintel+f*(wide*.5f),.472f,.115f,tile);
                m.plank(lintel.up(-.128f)-f*(wide*.496f),lintel.up(-.128f)+f*(wide*.496f),.242f,.149f,timber);
                if(lit||items.coin(.52f)){
                    V light=lintel.up(-.47f)+n*.348f+f*(wide*.393f);
                    lanterns(m,light-f*.112f,light+f*.112f,1,.213f);
                }
                pot(m,items,door+n*.522f-f*(wide*.269f),items.r(1.17f,2.48f));
            }
            if(lit)m.warm(c+n*.291f,.655f,4.126f);
        }
    }
    if(rearAwning)porch(m,p-f*(d*.5f),-f,w,floors>1,items);
    if(rich&&close&&items.coin(.62f))
        pot(m,items,p-f*(.5f*d+.611f)+r*(.413f*w),items.r(1.147f,2.826f),items.coin(.31f));
    if(balcony){
        V c=p+Y*3.34f+f*(d*.5f+.623f);
        m.localBox(c,f,{w+.18f,.223f,1.391f},timber);
        for(float y:{.367f,.967f})m.localBox(c.up(y)+f*.596f,f,{w,.091f,.147f},timber);
        int bays=int(w/.412f);
        for(int i=0;i<=bays;i++){
            V q=c+r*((i/float(bays)-.5f)*w)+f*.596f;
            m.pole(q,.981f,i%4?.049f:.073f,cinnabar*.812f,5,false);
            if(i==0||i==bays)m.pole(q-Y*3.34f,6.47f,.127f,timber,7);
        }
    }
    if(g.coin(.64f)){
        V a=p.up(2.961f)+f*(d*.5f);
        m.localBox(a+f*.582f,f,{w+.342f,.171f,1.59f},dark);
        for(float s:{-1.f,1.f})m.pole(a+f*.917f+r*(s*w*.446f)-Y*2.96f,3.14f,.113f,timber);
        if(g.coin(.71f))lanterns(m,a.up(-.46f)+f*1.093f-r*w*.392f,a.up(-.46f)+f*1.08f+r*w*.392f,3,.222f);
    }
    float peak=g.r(1.28f,2.02f);
    canalroof::house(m,p,f,w,d,h,peak,wall,dark,rich,items);
}
inline void arch(Mesh& m,V p,V ax,float span,float width,float height,float landing=2.28f){
    V side=ax.right();float r=span*.5f;
    auto surface=[&](float s){return p+ax*(s*r)+Y*(landing+height*(1-s*s));};
    auto inside=[&](float s){return p+ax*(s*r)+Y*(-.23f+(landing+height-1.416f)*sqrtf(max(.0f,1-s*s)));};
    const int n=30;
    V left=side*(width*.5f);
    for(int i=0;i<n;i++){
        float a=2*i/(float)n-1,b=2*(i+1)/(float)n-1;
        V A=surface(a),B=surface(b),C=inside(b),D=inside(a);
        m.quad(A-left,B-left,B+left,A+left,rock,Y);
        m.quad(D-left,C-left,C+left,D+left,ridge,-Y);
        for(float k:{-1.f,1.f}){
            V l=left*k;
            m.quad(A+l,B+l,C+l,D+l,rock,side*k);
            V q=(l+side*k*.108f);
            m.quad(D+q,C+q,mix(C,B,.3f)+q,mix(D,A,.3f)+q,(i%2?rock*.77f:rock*.67f),side*k);
            m.plank(A+l+Y*.68f,B+l+Y*.68f,.234f,.201f,rock*1.26f);
            m.plank(A+l+Y*.184f,B+l+Y*.184f,.31f,.19f,rock*1.21f);
            if(i%2==0||i==n-1){
                m.pole(A+l,1.013f,.185f,rock,6);
                m.orb(A+l+Y*1.048f,.189f,rock*1.16f,8,6);
            }
            if(i==3||i==26){
                m.pole(A+l,2.591f,.087f,timber,6);
                V pos=A+l+side*(k*.476f)+Y*2.14f;
                m.tube(A+l+Y*2.562f,pos+Y*.421f,.051f,timber,6);
                m.ball(pos,{.328f,.433f,.328f},Mat(0xff6520,Lantern,1,.387f),9,6);
                m.warm(pos,2.04f,5.24f);
            }
        }
    }
    for(float s:{-1.f,1.f})
        m.localBox(p+ax*(s*(r-.447f))+Y*(landing*.5f),ax,{width+.283f,landing+1.17f,1.91f},ridge);
}
#include "lug.inl"
inline void skiff(Mesh& m,V p,V f,float s=1,bool sail=false){
    V r=f.right();
    size_t start=m.verts.size();
    p=p.up(.18f);
    auto local=[&](float x,float y,float z){return p+(r*x+Y*y+f*z)*s;};
    auto pt=[&](float t,float side,float h){
        float beam=1-.534f*sq(t)-.129f*sq(sq(t))-.069f*t;
        return local(side*beam,h+.49f*sq(t),5.4f*t);
    };
    Mat tan(0xcb9b58,OldTimber),lacquer(0x372828,OldTimber),deck(0x98603e,OldTimber,.721f);
    const int n=24;
    for(int i=0;i<n;i++){
        float a=2.f*i/n-1,b=2.f*(i+1)/n-1;
        for(float k:{-1.f,1.f}){
            auto strake=[&](float l,float h,float w,float v,Mat mat){
                V q=pt(a,k*w,l),t=pt(b,k*w,l),up=pt(a,k*v,h);
                V normal=(up-q).cross(t-q).unit()*k;
                m.face(q,t,pt(b,k*v,h),up,normal,mat,{a*1.4f,0},{b*1.4f,h-l});
            };
            strake(-.96f,-.462f,.416f,.853f,lacquer);
            strake(-.462f,.082f,.853f,.975f,timber);
            strake(.082f,.351f,.975f,1.017f,deck*.794f);
            for(float h:{.052f,.164f,.36f,.537f}){
                float width=h<.12f?.98f:1.01f;
                float radius=h<.24f?.024f:h>.4f?.036f:.061f;
                m.tube(pt(a,k*width,h),pt(b,k*width,h),radius*s,h>.51f?tan:(h>.13f?lacquer:timber),6,false);
            }
            if(i%2==0||i==n-1){
                float t=i==n-1?b:a;
                m.tube(pt(t,k,.287f),pt(t,k,.568f),.038f*s,timber,5);
            }
        }
        m.quad(pt(a,-.416f,-.96f),pt(b,-.416f,-.96f),pt(b,.416f,-.96f),pt(a,.416f,-.96f),lacquer,-Y);
        V normal=(Y-f*((a+b)*.49f/5.4f)).unit();
        for(int j=0;j<8;j++){
            float u=(j-4)*.254f,v=u+.254f;
            m.face(pt(a,u,.342f),pt(b,u,.342f),pt(b,v,.342f),pt(a,v,.342f),normal,
                   deck*(.773f+.12f*sinf(j*14.127f)),{a*1.714f,j*.127f},{b*1.714f,j*.127f+.125f});
        }
    }
    for(float side:{-1.f,1.f}){
        m.tube(pt(side,-1,.432f),pt(side,1,.432f),.11f*s,lacquer,7);
        auto transom=[&](float h,float l,float wa,float wb){
            m.quad(pt(side,-wa,h),pt(side,wa,h),pt(side,wb,l),pt(side,-wb,l),timber,f*side);
        };
        transom(.366f,.082f,1.017f,.975f);
        transom(.082f,-.462f,.975f,.853f);
        transom(-.462f,-.96f,.853f,.416f);
    }
    for(float z:{-3.439f,2.994f,4.147f}){
        float w=z>4?.991f:1.411f;
        for(float side:{-1.f,1.f}){
            V a=local(side*.29f*w,.346f+.016f*z*z,z);
            m.localBox(a.up(.082f*s),f,V{.143f,.235f,.418f}*s,timber);
        }
        m.localBox(local(0,.571f+.016f*z*z,z),f,V{w,.116f,.517f}*s,tan*.717f);
    }
    if(sail){
        lug(m,p,f,s);
    }else{
        m.localBox(p.up(.696f*s),f,V{1.721f,.608f,4.33f}*s,timber);
        for(float side:{-1.f,1.f}){
            for(int j=-2;j<=2;j++)
                m.pole(local(side*.912f,.519f,j*1.047f),1.073f*s,.066f*s,timber,6);
            m.pole(local(0,.48f,2.704f*side),1.47f*s,.055f*s,lacquer,6);
            V wick=local(.0f,1.746f,side*2.704f);
            m.ball(wick,V{.171f,.242f,.171f}*s,Mat(0xff6b29,Lantern,1,.467f),8,6);
            m.warm(wick,1.816f,3.98f);
            m.panel(local(side*.883f,1.187f,0),f*(4.115f*s),-Y*.605f*s,r*side,screen(0xffb351,1.191f));
            m.tube(local(side*.904f,.872f,-2.194f),local(side*.904f,.872f,2.194f),.076f*s,tan,6);
            V a=local(0,1.077f,side*2.151f);
            m.localBox(a,f,V{1.728f,.991f,.094f}*s,lacquer);
            m.panel(a+f*(.052f*s*side)+Y*.146f*s,r*(1.338f*s),-Y*.471f*s,f*side,screen(0xffad4e,.719f));
        }
        auto cabin=[&](float t,float z){
            return local(t*1.071f,1.561f+.535f*sqrtf(max(0.f,1-t*t)),z);
        };
        for(int i=-6;i<6;i++){
            float t=i/6.f,u=(i+1)/6.f;
            V n=(Y+r*t*1.31f).unit();
            m.quad(cabin(t,-2.374f),cabin(t,2.374f),cabin(u,2.374f),cabin(u,-2.374f),Mat(0x30343b,Canvas),n);
            for(float z:{-2.37f,-1.14f,.14f,1.24f,2.37f})
                m.tube(cabin(t,z),cabin(u,z),.047f*s,z*z<4?timber:tan,5,false);
        }
        m.tube(local(-1.882f,-.26f,-6.603f),local(.323f,1.282f,-2.461f),.059f*s,tan,6);
    }
    m.floating(start,p,f,5.33f*s);
}
#include "salix.inl"
inline void willow(Mesh& m,Rng& g,V p,float h){
    if(!salix::stems[0].empty()){
        g.s+=p.xz().len()<215?2:5; // retain the original lots and lamp sequence
        salix::grow(m,p,h);return;
    }
    if(nursery::ready){
        float y=atan2f(-p.x,-p.z)/Rad;
        if(p.xz().len()<215){
            nursery::grow(m,7,p,h*.96f,g.r(0,360),V{.96f,1,.94f},g.r(.72f,.88f));
        }else{
            m.batch(Leaves);
            nursery::crown(m,7,p,h,mix(rgb(0x50682e),rgb(0x909843),g.r()),g.r(.67f,.91f),y+g.r(-17,17),g.i(0,1),g.r(-.11f,.11f),-.17f);
            m.batch();
        }
        return;
    }
    V top=p+dir(g.r(0,360))*h*.11f+Y*(h*.772f);
    m.cone(p,top,h*.034f,h*.011f,Mat(0x5d4c37,Bark),6);
    for(int i=0;i<8;i++){
        V end=top+dir(45*i+g.r(-12,12))*h*.26f;
        m.cone(mix(p,top,.59f),end,h*.017f,h*.009f,timber,4,false);
    }
    m.batch(Leaves);
    V color=mix(rgb(0x546c35),rgb(0x909638),g.r());
    for(int i=0;i<19;i++){
        V end=top+dir(19*i+g.r(-7,7))*h*g.r(.13f,.394f);
        float size=g.r(.41f,.73f)*h;
        leafClump(m,g,end.up(-size*.244f),.31f*h,size,color,Canopy,2,.61f);
    }
    leafClump(m,g,top,.757f*h,.52f*h,color,Canopy,3,.58f);m.batch();
}
#include "quay.inl"
#include "banklife.inl"
inline void canalVillage(Mesh& m,const World& world){
    salix::begin();
    size_t bankFirst=m.indices.size();
    size_t start=m.verts.size(),firstLight=m.wicks.size(),firstHull=m.hulls.size();
    V f=dir(Jiang),s=f.right();
    auto p=[&](float d,float k,float y=0){return f*d+s*k+Y*y;};
    struct Lot{float d0,d1,x0,x1;};
    Rng g(2112);
    int id=0;
    for(Lot l: {Lot{145,198,-65,-12},Lot{155,197,11,62},
                Lot{216,264,-86,-3},Lot{218,258,18,86},
                Lot{282,337,-92,-13},Lot{275,327,12,93},Lot{352,387,-70,-9},Lot{351,391,8,67}}){
        float y=2.28f,dx=l.x1-l.x0,dz=l.d1-l.d0;
        V center=p(.5f*(l.d0+l.d1),.5f*(l.x0+l.x1));
        Rng blocks(213059+id*4);
        waterfront(m,blocks,center,f,dx,dz);
        shorelineDetails(m,id,l.d0,l.d1,l.x0,l.x1);
        if(id<=3){
            for(float k:{.094f,.353f,.811f}){
                V a=p(l.d0+blocks.r(2.12f,2.72f),l.x0+dx*k,y);
                pot(m,blocks,a,blocks.r(1.619f,3.846f),blocks.coin(.44f));
                pot(m,blocks,a+f*.71f+s*.696f,blocks.r(.75f,1.61f));
            }
        }
        if(id==0){
            waterLilies(m,blocks,p(141,-29),s,6.37f,2.67f,168);
            waterLilies(m,blocks,p(142,-16),s,4.34f,1.94f,113);
            waterLilies(m,blocks,p(155,-6.87f),f,4.17f,1.39f,79);
        }
        if(id==1){
            waterLilies(m,blocks,p(151,17),s,5.83f,2.21f,154);
            waterLilies(m,blocks,p(152,42),s,4.81f,2.62f,148);
            waterLilies(m,blocks,p(176,9.29f),f,3.18f,1.54f,64);
        }
        int cols=max(2,int((dx-4)/11.f)),rows=max(2,int((dz-4)/12.9f));float row=(dz-7)/rows,col=(dx-7)/cols;
        for(int j=0;j<rows;j++){
            for(int i=0;i<cols;i++){
                V q=p(l.d0+3.58f+(j+.5f)*row+g.r(-.448f,.451f),l.x0+3.59f+col*(i+.5f)+g.r(-.41f,.392f),y);
                bool temple=(id==5&&i==2&&j==2);
                if((id==1&&j==0&&i==0)||(id==4&&j==0&&i==cols-1)){
                    catalog::place(m,catalog::Pavilion,q,-f,V{7.61f,7.12f,7.74f},rgb(0xffe7c1),1.22f);
                    continue;
                }
                if(j>0&&((i+id*7+j*11)%13==2)){
                    catalog::place(m,catalog::Courtyard,q,-f,V{col-.51f,5.13f,row-.81f},rgb(0xf5eacc),1.16f);
                    continue;
                }
                if(temple){pagoda(m,q,-f,.846f,6);continue;}
                if((i==0||i==cols-1)&&j==1&&g.coin(.49f)){
                    willow(m,g,q,g.r(7,12));continue;
                }
                if(g.coin(.127f)){
                    shadeTree(m,g,q,g.r(6,11),forestColor(0,0,g),j);
                    continue;
                }
                V front=i==cols-1&&id%2==0?s:(i==0&&id%2==1)?-s:g.coin(.78f)?-f:f;
                bool swap=fabsf(front.dot(f))<.51f;
                waterHome(m,g,q,dir(atan2f(front.x,front.z)/Rad+g.r(-4,4)),(swap?row:col)-g.r(1.26f,2.41f),(swap?col:row)-g.r(1.53f,3.48f),g.coin(.62f)?2:1,id<6);
            }
            m.batch();
        }
        for(int k=0;k<3;k++){
            float z=g.r(l.d0+1,l.d1-1);
            float x=id%2?l.x0+1.3f:l.x1-1.3f;
            if(k==0){z=l.d0+1.37f;x=g.r(l.x0+1,l.x1-1);}
            if(id==0&&k==0)x=l.x1-3;
            if(id==1&&k==0)x=l.x0+11;
            if(id<2&&k==2)z=l.d1-2;
            if(fabsf(z-(id<2?172.f:id<4?235.f:305.f))>6)
                willow(m,g,p(z,x,y),g.r(6.84f,11.61f));
        }
        id++;m.batch();
    }
    arch(m,p(172,-.5f),s,23.83f,3.03f,4.98f);
    corridor(m,p(239.5f,7.5f),s,22.951f,4.196f);
    arch(m,p(303.4f,-.5f),s,27.61f,3.313f,5.706f);
    arch(m,p(207,-38),f,19.64f,3.16f,4.16f);
    arch(m,p(266.5f,47),f,18.09f,3.49f,4.19f);
    evening(m);
    salix::place(m,bankFirst);
     for(size_t k=start;k<m.verts.size();k++){
        auto& vert=m.verts[k];
        V& v=vert.pos;
        float along=f.dot(v);
        v+=s*canalOffset(along);
        V n=unpack(vert.normKind)*2-white;
        // Apply the inverse transpose of the canal bend, including the
        // sheared walls. Never bend the light volume independently.
        float gradient=.5f*(canalOffset(along+1)-canalOffset(along-1));
        n=(n-f*(gradient*n.dot(s))).unit();
        vert.normKind=pack(n*.5f+white*.5f,vert.normKind>>24);
    }
    for(size_t i=firstHull;i<m.hulls.size();i++){
        auto& hull=m.hulls[i];
        V end=hull.center+hull.halfAxis;
        hull.center+=s*canalOffset(f.dot(hull.center));
        hull.halfAxis=end+s*canalOffset(f.dot(end))-hull.center;
    }
    for(size_t i=firstLight;i<m.wicks.size();i++){
        auto& light=m.wicks[i];
        light.p+=s*canalOffset(f.dot(light.p));
    }
    m.batch();
    // Each hull is rigid. Use the tangent to orient it in the channel.
    auto berth=[&](float d,float k,float y=0){return p(d,k+canalOffset(d),y);};
    auto heading=[&](float d,V bow){
        float rate=.5f*(canalOffset(d+1)-canalOffset(d-1));
        return (bow+s*(f.dot(bow)*rate)).unit();
    };
    skiff(m,berth(136,1),heading(136,dir(Jiang+16)),1.16f);
    skiff(m,berth(139,-43),heading(139,dir(Jiang+85)),.912f);
    skiff(m,berth(163,6.3f),heading(163,dir(Jiang-6)),.778f);
    skiff(m,berth(274,-33),heading(274,dir(Jiang+73)),.914f);
    skiff(m,berth(193,-2),heading(193,dir(Jiang+5)),.844f);
    skiff(m,berth(207,36),s,.911f);
    {
        auto seed=m.verts.size();
        V direction=heading(119,dir(Jiang+51));
        catalog::place(m,catalog::Sampan,berth(119,14,-.39f),direction,V{6.15f,3.4f,10.98f},rgb(0xceb497),1.19f);
        m.floating(seed,berth(119,14),direction,5.42f);
    }
    skiff(m,berth(115,-15.91f),heading(115,dir(Jiang-4)),1.18f,true);
    m.batch();
    vector<V> occupied;
    for(int t=0;t<321;t++){
        float k=(t%2?1.f:-1.f)*g.r(103,169),d=g.r(242,545);
        V v=p(d,k+canalOffset(d)),front=dir(Jiang+g.r(126,223));
        float y=world.height(v);
        if(y<1.12f||y>20||world.norm(v).y<.94f)continue;
        bool clash=false;
        for(auto b:occupied)if(dist(b,v)<17)clash=true;
        if(clash)continue;
        float width=g.r(8,12),depth=g.r(9,11.8f);
        if(!world.plinth(m,v,front,width,depth,2.9f,1.03f))continue;
        occupied.push_back(v);
        waterHome(m,g,v,front,width,depth,g.i(1,2),false);
        if(g.coin(.59f)){
            V q=world.on(v+front.right()*8.4f);
            if(q.y>.02f)willow(m,g,q,g.r(7,10.3f));
        }
    }
    m.batch();m.report("canals");
}
}
