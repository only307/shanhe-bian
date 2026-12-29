#pragma once
#include "city.hpp"
#include "waitan.hpp"
#include "groves.hpp"
namespace valley::shore {
const Mat rust(0x96362b,PaintedTruss),pale(0xe2ded2,Metal),slate(0x373644,Asphalt,3),
          rim(0x909097,Cement),dark(0x344451,Metal),iron(0x425154,Metal),
          lit=lamp(0xffb65e,2.162f),low=lamp(0xffaf69,1.039f),cold=lamp(0xe0edff,1.619f);
inline void light(Mesh& m,V p,float height,bool blue){
    m.cone(p.up(-.32f),p.up(height),.104f,.064f,iron,6,false);
    m.pole(p.up(height-.05f),.534f,.202f,blue?cold:lit,7);
    m.pole(p.up(height+.45f),.142f,.257f,dark,7);
    if(p.z< -195&&p.x<105)m.warm(p.up(height-.47f),2.173f,7.91f);
}
inline void ferry(Mesh& m,V a,V f,float sc,bool fishing=false){
    size_t start=m.verts.size();
    V r=f.right();
    a.y=.059f;
    auto p=[&](float u,float y,float d){return a+(r*u+Y*y+f*d)*sc;};
    float len=fishing?6.14f:8.03f;
    for(int i=0;i<14;i++){
        auto hull=[&](int j,float k,float h){
            float d=j/7.f-1;
            return p(k*(1-.847f*powf(fabsf(d),4.61f))*(1.131f+.237f*(h+.66f)),h+.415f*d*d,d*len);
        };
        for(float k:{-1.f,1.f}){
            V b=hull(i,k,1),c=hull(i+1,k,1);
            m.quad(hull(i,k,-1),hull(i+1,k,-1),c,b,fishing?dark:pale,r*k);
            m.tube(b,c,.052f*sc,rust,5,false);
        }
        m.quad(hull(i,1,1),hull(i+1,1,1),hull(i+1,-1,1),hull(i,-1,1),rim,Y);
    }
    m.localBox(p(0,1.81f,-1.08f),f,V{2.74f,1.62f,fishing?5.51f:9.83f}*sc,pale);
    for(float k:{-1.f,1.f}){
        int n=fishing?3:6;
        for(int j=0;j<n;j++){
            V b=p(k*1.38f,2.05f,-1.08f+(j-(n-1)*.5f)*1.594f);
            m.panel(b,f*1.299f*sc,-Y*.879f*sc,r*k,(j%3?low:dark));
        }
        m.orb(p(1.08f*k,1.37f,3.87f),.144f*sc,lamp(k<0?0xf33c19:0x56efb8,2.63f),6,4);
    }
    m.localBox(p(0,2.666f,-1.08f),f,V{3.084f,.219f,fishing?5.887f:10.226f}*sc,fishing?rust:dark);
    m.pole(p(0,2.72f,-2.05f),2.633f*sc,.074f*sc,iron,6);
    m.orb(p(0,5.419f,-2.05f),.144f*sc,lit,6,4);
    m.floating(start,a,f,len*sc);
}
inline void watercraft(Mesh& m,V a,V f,catalog::Model id,V size,float depth,V tint=white){
    size_t i=m.verts.size();
    catalog::place(m,id,a.top(-depth),f,size,tint,.98f);
    m.floating(i,a.top(.026f),f,size.z*.49f);
}
inline void avenue(Mesh& m,const World& w,V a,V b,float width,int count,bool lamps=true){
    V f=(b-a).unit(),side=f.right().unit();
    for(int i=0;i<count;i++){
        V p=mix(a,b,i/float(count)),q=mix(a,b,(i+1)/float(count));
        w.clear(p,width*.64f);
        m.plank(p.up(-.314f),q.up(-.314f),width,.618f,slate,side);
        for(float k:{-.5f,.5f}){
            V h=side*(k*width);
            m.quad(p+h,q+h,q+h-Y*7,p+h-Y*7,rim*.71f,side*k*2);
        }
        if(i==0||i==count-1){
            V t=i==0?p:q;
            m.localBox(t.up(-3.76f),f,{width,7.36f,.38f},rim);
        }
        V a1=mix(p,q,.268f),b1=mix(p,q,.739f);
        m.plank(a1,b1,.174f,.032f,pale,side);
        for(float k:{-1.f,1.f}){
            V d=side*(width*.5f*k);
            m.plank(p+d,q+d,.68f,.22f,rim,side);
            if(lamps&&i%4==1)light(m,p+d,5.27f,k>0);
        }
    }
}
#include "traffic.inl"
inline void crossing(Mesh& m,const World& w,V p,V f,float span,float width,bool steel){
    V side=f.right();
    float h=steel?5.4f:4.86f;
    auto at=[&](float u,float x,float y=0){return p+f*(u*span*.5f)+side*x+Y*(y+h*(1-u*u));};
    int n=40;
    for(int j=0;j<n;j++){
        float u=j*2.f/n-1,v=u+2.f/n;
        V a=at(u,0),b=at(v,0);
        w.clear(a,width*.55f);
        m.plank(a.up(-.689f),b.up(-.689f),width,1.39f,{0x3c3f4a,RiversideTarmac,4,steel?.86f:.16f},side);
        if(j%2==1)m.plank(a.up(.022f),b.up(.022f),.13f,.046f,pale,side);
        for(float k:{-1.f,1.f}){
            float x=width*.5f*k;
            V l=at(u,x),r=at(v,x);
            m.plank(l.up(-.41f),r.up(-.41f),.526f,1.564f,steel?rust:rim,side);
            m.plank(l.up(.376f),r.up(.376f),.389f,.093f,steel?lamp(0xffb568,.641f):lamp(0x8dcdff,.911f),side);
            V trim=side*(k*.292f);
            m.plank(l.up(-.939f)+trim,r.up(-.939f)+trim,.094f,.197f,steel?rust:iron,side);
            m.plank(l.up(-.592f)+trim,r.up(-.592f)+trim,.134f,.077f,steel?lamp(0xff9941,.681f):lamp(0x43bcff,.973f),side);
            if(j%2==0){
                m.localBox(l+trim-Y*.33f,f,{.123f,1.382f,.213f},steel?rust:rim);
                m.localBox(l+trim+Y*.13f,f,{.226f,.188f,.39f},steel?low:cold);
            }
            m.plank(l.up(1.089f),r.up(1.089f),.16f,.171f,pale,side);
            m.pole(l,1.13f,.081f,iron,5,false);
            if(j%6==1)light(m,l,4.81f,!steel);
            if(steel){
                auto bow=[&](float t){return at(t,x,20.69f*(1-t*t));};
                V c=bow(u),d=bow(v);
                m.plank(c,d,1.221f,.921f,rust,side);
                m.plank(c.up(.466f),d.up(.466f),.326f,.087f,lamp(0xff973e,1.493f),side);
                V ext=side*(k*.621f);
                m.plank(c+ext-Y*.283f,d+ext-Y*.283f,.173f,.211f,rust,side);
                m.plank(c+ext+Y*.236f,d+ext+Y*.236f,.119f,.097f,lamp(0xff7234,.693f),side);
                if(j%2==0){
                    m.localBox(c,f,{1.338f,1.073f,.361f},rust);
                    m.localBox(c.up(-.511f),f,{1.264f,.129f,.413f},lit);
                }
                if(j%2==0&&j>1)m.tube(l,c,.151f,iron,7,false);
                if(k>0&&j>4&&j<n-4&&j%4==0)m.tube(c,c-side*width,.237f,rust,6,false);
            }
        }
    }
    for(float k:{-1.f,1.f}){
        V a=at(k,0);
        m.localBox(a.up(-4.4f),f,{width+2,8.87f,8.31f},rim);
        if(steel)continue;
        V base=at(k*.502f,0);
        m.localBox(base.up(-8.4f),f,{width+2,15.35f,4.4f},Mat(0xa19b90,Quay,5));
        for(float y:{-.943f,-1.634f,-6.711f,-9.471f}){
            m.localBox(base.up(y),f,{width+2.37f,.181f,4.78f},steel?rust:iron);
        }
        m.localBox(base.up(-1.81f),f,{width+2.398f,.117f,4.813f},lamp(0x6ec8ff,1.439f));
        for(float j:{-1.f,1.f}){
            V b=base+side*width*.51f*j,top=base+side*width*.191f*j+Y*30.6f;
            m.plank(b.up(-1),top,1.341f,1.941f,pale,f);
            m.pole(top,3.619f,.622f,pale,7);
            m.orb(top.up(3.615f),.285f,lamp(0xf94622,3),6,4);
            for(int i=1;i<=6;i++)for(float l:{-1.f,1.f}){
                V a=at(k*.502f+i*l*.079f,width*.49f*j);
                m.tube(a,top.up(3-i*1.04f),.163f,Mat(0xc7c5b8,Metal,3,.22f),7,false);
            }
        }
    }
    vehicles(m,p,f,width,steel);
    m.batch();
}
#include "riverport.inl"
inline void farBank(Mesh& m,const World& w){
    m.batch();
    Rng g(620);
    for(int j=0;j<55;j++){
        float z=-307+3.37f*j;
        auto bank=[](float v){return V{riverbank(v)+2.62f,4.412f,v};};
        V a=bank(z),b=bank(z+3.37f);
        V end=X*6.359f;
        quaySection(m,j,a,b);
        m.quad(a,b,b+end,a+end,slate,Y);
        m.tube(a+X*1.17f,b+X*1.17f,.052f,pale,4,false);
        w.clear(a+X*3,3.6f);
        if(j%9==1){
            m.localBox(a.up(.586f)+X*2.733f,Z,{1.67f,1.12f,3.981f},g.coin()?rim:dark);
            m.localBox(a.up(1.339f)+X*2.733f,Z,{1.57f,.541f,2.501f},iron);
        }
        if(j%7==3){
            V t=a+X*5.47f;
            m.pole(t,5.43f,.133f,dark,7);
            m.tube(t.up(5.323f),t.up(5.323f)-X*1.57f,.084f,dark,6);
            m.ball(t.up(5.23f)-X*1.57f,{.612f,.182f,.231f},lit,9,5);
        }
    }
    m.batch();
    for(float z:{-264.f,-186.f}){
        V p{riverbank(z)-2.71f,.881f,z};
        for(int j=-4;j<=4;j++){
            m.box(p+Z*(1.311f*j),{3.16f,.246f,1.29f},heritage::timber);
            if(j%2==0)for(float k:{-1.f,1.f})m.pole(p+X*k*1.323f+Z*float(j)*1.311f-Y*4.28f,4.96f,.129f,heritage::timber,6);
        }
        portFurniture(m,p,z);
        V b=p+Z*4.4f,e{riverbank(z+6)+2.88f,4.4f,z+6};
        m.plank(b,e,1.57f,.29f,heritage::timber);
        for(float s:{-1.f,1.f}){
            m.tube(b+Z*s*.73f+Y*.675f,e+Z*s*.73f+Y*.675f,.044f,pale,5);
        }
        if(z< -200)watercraft(m,p-X*3.91f,Z,catalog::Angler,{3.24f,7.2f,10.28f},.925f);
        else watercraft(m,p-X*4.125f,-Z,catalog::Lobster,{3.11f,4.85f,7.29f},.912f,{.951f,.987f,.92f});
    }
    channelMarkers(m);
    heritage::skiff(m,{35,0,-269},dir(161),.778f);
    watercraft(m,{59,0,-182},dir(-7),catalog::Angler,{3.517f,7.26f,11.12f},.971f,{.853f,.923f,.966f});
    m.batch();
}
inline void create(Mesh& m,const World& w){
    farBank(m,w);
    Rng g(102856);
    V bridge{43,5.14f,-335};
    crossing(m,w,bridge,X,106,9.33f,true);
    avenue(m,w,{-5,4.22f,-295},{-5,5.14f,-335},7,11);
    avenue(m,w,{-132,5.14f,-335},{-10,5.14f,-335},9.33f,28);
    avenue(m,w,{96,5.14f,-335},{103,5.14f,-335},9.33f,2,false);
    // A short masonry tunnel at the eastern end of the red bridge. The
    // traffic loop wraps beyond a dark end wall, behind the recessed arch.
    V face{98.176f,5.114f,-335};
    Mat ashlar(0x817769,Quay,3.816f),voussoir(0xa39881,Carved,2.27f),soot(0x343333,Cement,2);
    V centre=face+Y*3.147f;
    float radius=5.253f,depth=2.781f;
    m.box(face+X*(depth+3.96f)+Y*2.742f,{7.85f,14.18f,17.7f},ashlar);
    m.box(face+X*depth+Y*4.061f,{.233f,8.42f,10.773f},Mat(0x12121a));
    for(float side:{-1.f,1.f}){
        V p=face+Z*(7.048f*side)+X*1.375f;
        m.box(p.up(.143f),{2.84f,6.21f,3.611f},ashlar);
        m.box(face+X*1.379f+Z*((radius-.016f)*side)+Y*1.53f,{2.793f,3.37f,.104f},soot);
        m.box(face+Z*(5.692f*side)-X*.144f+Y*1.371f,{.62f,3.661f,1.191f},voussoir);
        m.box(face+Z*(5.823f*side)-X*.185f+Y*3.131f,{.851f,.361f,1.657f},pale);
        m.box(face+Z*(5.041f*side)+X*.982f+Y*2.061f,{1.784f,.148f,.165f},lit);
        m.box(face+Z*(7.504f*side)-X*.092f+Y*2.091f,{.423f,5.273f,.362f},iron);
        m.box(face+Z*(7.504f*side)-X*.323f+Y*4.53f,{.36f,.828f,.513f},lit);
        m.warm(face+Z*(6.78f*side)-X*.66f+Y*4.296f,2.328f,5.73f);
        // Two wings step into the river embankment.
        V toe=face+Z*(8.21f*side)-X*.068f;
        V wing=toe+X*5.133f+Z*(5.797f*side);
        m.plank(toe.up(-1.481f),wing.up(-1.481f),1.03f,9.45f,ashlar);
        m.plank(toe.up(3.22f),wing.up(3.22f),1.279f,.271f,voussoir);
    }
    auto radial=[&](float angle){return Y*sinf(angle)+Z*cosf(angle);};
    for(int i=0;i<25;i++){
        float a=i*Pi/25,b=(i+1)*Pi/25;
        V p=centre+radial(a)*radius,q=centre+radial(b)*radius;
        V u=centre+radial(a)*8.86f,v=centre+radial(b)*8.86f;
        float extra=i==12?.277f:0;
        V s=p-X*(.435f+extra),t=q-X*(.435f+extra);
        V l=centre+radial(a+.0016f)*(6.271f+extra)-X*(.435f+extra);
        V k=centre+radial(b-.0016f)*(6.271f+extra)-X*(.435f+extra);
        m.quad(s,t,q+X*depth,p+X*depth,soot,-radial((a+b)*.5f));
        m.quad(p,q,v,u,ashlar,-X);
        m.quad(u,v,v+X*depth,u+X*depth,ashlar,radial((a+b)*.5f));
        m.quad(s,t,k,l,voussoir*(i%3?.942f:1.069f),-X);
        m.quad(l,k,k+X*.756f,l+X*.756f,voussoir,radial((a+b)*.5f));
    }
    m.box(face+Y*9.477f-X*.593f,{.427f,.73f,2.508f},iron);
    m.box(face+Y*9.477f-X*.836f,{.119f,.211f,1.98f},lit);
    for(float x:{-25.f,-48.f,-71.f}){
        avenue(m,w,{x,4.47f,-303},{x,5.09f,-330},5.16f,7,false);
    }
    watercraft(m,{43,0,-375},dir(192),catalog::Cutter,{5.23f,6.85f,23.9f},1.319f);
    // The second channel sweeps past farmland and the near bank of the city.
    V f=dir(City),s=f.right();
    auto q=[&](float x,float z,float h=0){return s*x+f*z+Y*h;};
    crossing(m,w,q(88,344,9.47f),s,118,8.4f,false);
    avenue(m,w,q(-92,344,4.92f),q(29,344,9.47f),8.39f,28);
    avenue(m,w,q(147,344,9.47f),q(187,344,9.82f),8.39f,10);
    for(float u:{-72.f,3.f,78.f})avenue(m,w,q(u,401,5.66f),q(u,566,5.59f),9,36);
    for(float d:{400.f,471.f,536.f})avenue(m,w,q(-155,d,5.72f),q(d>460?120.f:64.f,d,5.72f),7.1f,38);
    watercraft(m,q(42,250),dir(City+27),catalog::Cutter,{4.61f,5.86f,19.27f},1.09f);
    watercraft(m,q(35,307),dir(City+35),catalog::Steamer,{7.62f,7.78f,38.1f},1.536f,{1,.936f,.957f});
    ferry(m,q(185,501),dir(City+4),1.29f);
    m.batch();
    int homes=0;
    for(int j=0;j<5;j++){
        float d=420+j*32.6f;
        for(int i=-6;i<=5;i++){
            float u=24.8f*i+15;
            if(i>2&&j<2||g.coin(.198f)||i==5&&j<3)continue;
            float width=g.r(11.8f,16.8f),depth=g.r(16.7f,22.7f);
            V pt=q(u,d);
            if(w.height(pt)<1.02f||w.height(pt)>7.61f)continue;
            if(j<2){
                // Independent placement of the two riverfront rows. Keep
                // the sequence of the rows behind them unchanged.
                g.r();g.r();g.r();g.coin(.72f);++homes;continue;
            }
            pt+=f*(j==2?.966f:0);
            if(!w.plinth(m,pt,f,width,depth,4.32f,.47f))continue;
            float h=g.r(8,22)+j*2.6f;
            if(j>2&&g.coin(.38f))h*=1.361f;
            Mat wall(mix(rgb(0x554c50),rgb(0xc79975),g.r()),Cement);
            m.localBox(pt.up(h*.5f),f,{width-.074f,h,depth-.083f},wall);
            city::surface(m,pt,f,width,depth,h,wall.c,g.r(.224f,.691f),3.102f);
            city::quayBlock(m,pt,f,width,depth,h,wall.c,homes);
            m.localBox(pt.up(h+.126f),f,{width+.61f,.416f,depth+.5f},rim);
            if(homes%3==0){
                m.localBox(pt.up(h+1.224f),f,{width*.419f,2.037f,depth*.337f},wall);
                m.localBox(pt.up(h+2.273f),f,{width*.46f,.187f,depth*.36f},iron);
            }
            if(g.coin(.72f))m.plank(pt.up(h)+f.right()*width*.52f-f*depth*.52f,pt.up(h)-f.right()*width*.52f-f*depth*.52f,.117f,.282f,low);
            homes++;
        }
        m.batch();
    }
    waitan::riverside(m,w);
    printf("Quay lot sequence: %d\n",homes);m.report("harbour");
}
}
