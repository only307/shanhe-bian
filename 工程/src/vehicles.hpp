#pragma once
#include "mesh.hpp"
namespace valley {
inline void autoMobile(Mesh& m,V centre,V forward,u32 paint,int variant){
    Frame f(centre,forward);
    bool van=variant==1,compact=variant==2;
    float w=van?.812f:compact?.806f:.904f,l=van?1.94f:compact?1.83f:2.25f;
    float top=van?1.94f:compact?1.54f:1.44f;
    Mat body(paint,Car),black(0x1c2027),rubber(0x202227,Plaster),chrome(0xb0b3b3,Metal,2,.91f),
        window(0x1b3547,Glass),red(0xb51b1c,Car),lens(0xd2dce2,Car);
    auto box=[&](float x,float y,float z,float a,float b,float c,Mat mat){m.localBox(f.p(x,y,z),forward,{a,b,c},mat);};
    // Cross-sections are radiused at the sills, shoulder and roof.
    struct Section {float q,w,y,width,top;};
    vector<Section> slices;
    if(van){
        slices={{-1,.88f,.87f,.81f,1.76f},{-.961f,.985f,.94f,.90f,1.9f},{-.84f,1,.95f,.91f,top},
          {-.29f,1,.956f,.91f,top},{.27f,1,.94f,.91f,top},{.56f,1,.93f,.89f,1.88f},
          {.835f,.99f,.902f,.94f,1.06f},{.956f,.91f,.834f,.86f,.935f},{1,.811f,.68f,.78f,.78f}};
    }else{
        float rear=compact?-.89f:-.71f;
        slices={{-1,.77f,.681f,.69f,.84f},{-.948f,.957f,.85f,.84f,.98f},{rear,1,.916f,.91f,1.035f},
          {compact?-.58f:-.386f,1,.91f,.774f,top-.063f},{-.18f,1,.894f,.805f,top},
          {.188f,1,.87f,.79f,top-.04f},{.55f,1,.828f,.92f,.965f},{.79f,.96f,.76f,.87f,.845f},
          {.954f,.86f,.642f,.79f,.74f},{1,.70f,.558f,.674f,.66f}};
    }
    u32 base=(u32)m.verts.size();
    for(auto s:slices){
        V2 pts[]={{.776f,.183f},{.924f,.256f},{.991f,.4f},{1,s.y-.07f},{.98f,s.y},
                  {s.width/s.w+.023f,s.top-.072f},{s.width/s.w,s.top-.033f},{s.width/s.w*.85f,s.top},{0,s.top+.014f}};
        for(int j=0;j<17;j++){
            int idx=j<9?j:16-j;float sign=j>8?-1.f:1.f;
            V2 p=pts[idx];
            V2 delta=pts[min(8,idx+1)]-pts[max(0,idx-1)];
            V n=(f.side*(sign*delta.y)+Y*(-delta.x)+forward*(powf(fabsf(s.q),12)*s.q)).unit();
            m.vert(f.p(sign*p.x*s.w*w,p.y,s.q*l),n,body,{j/16.f,s.q});
        }
    }
    for(int i=1;i<(int)slices.size();i++)for(int j=1;j<17;j++){
        u32 a=base+i*17+j;
        Mat pane=window;
        bool glass=van?(j==5||j==12)&&i>=2&&i<=6:(j==5||j==12)&&i>=3&&i<=6;
        m.id4(a-18,a-17,a,a-1);
        if(glass){
            V n=f.side*(j==5?1.f:-1.f);
            V a0=m.verts[a-18].pos,a1=m.verts[a-17].pos,a2=m.verts[a].pos,a3=m.verts[a-1].pos;
            V v[]={a0,a1,a2,a3};
            V c=(a0+a1+a2+a3)*.25f;
            m.quad(a0+n*.008f,a1+n*.008f,a2+n*.008f,a3+n*.008f,black,n);
            for(V& p:v)p=mix(c,p,.91f)+n*.016f;
            m.quad(v[0],v[1],v[2],v[3],pane,(n+Y*.19f).unit());
            m.tube(a0+n*.019f,a3+n*.019f,.012f,chrome,6,false);
        }
    }
    // Front and rear glass sit above the painted sections.
    auto windshield=[&](Section a,Section b,float side){
        V na=forward*side;
        V va=f.p(0,a.top+.035f,a.q*l),vb=f.p(0,b.top+.036f,b.q*l);
        V A=f.side*(a.width*w*.92f),B=f.side*(b.width*w*.92f);
        V n=(na*fabsf(b.top-a.top)+Y*(fabsf(a.q-b.q)*l)).unit();
        m.quad(va-A,va+A,vb+B,vb-B,black,n);
        V mid=(va+vb)*.5f;
        m.quad(mix(mid,va-A,.92f)+n*.012f,mix(mid,va+A,.92f)+n*.012f,
               mix(mid,vb+B,.92f)+n*.012f,mix(mid,vb-B,.92f)+n*.012f,window,n);
        for(float u:{-.73f,.05f})m.tube(va+A*u+n*.027f,va+A*(u+.68f)+n*.027f+Y*.027f,.009f,black,5);
    };
    windshield(slices[6],slices[5],1);
    if(!van)windshield(slices[2],slices[3],-1);
    for(int s:{-1,1}){
        int o=s>0?(int)slices.size()-1:0;
        V c=f.p(0,.421f,s*l);
        for(int j=1;j<17;j++)m.tri(c,m.verts[base+17*o+j-1].pos,m.verts[base+17*o+j].pos,body,forward*float(s));
        box(0,.318f,s*(l-.087f),w*1.68f,.229f,.237f,body);
        box(0,.233f,s*(l-.06f),w*1.51f,.058f,.214f,black);
        box(0,.459f,s*(l+.025f),.335f,.166f,.018f,black);
        m.sign(f.p(0,.46f,s*(l+.036f)),forward*float(s),.322f,.15f,centre.z<-240?6:centre.z<-224?42:centre.z<-211?7:centre.z<-194?43:44);
        float height=s==1?(van?.638f:.54f):.7f;
        for(float k:{-1.f,1.f}){
            V p=f.p(k*.569f,height,s*(l-.018f));
            m.ball(p,{.196f,.089f,.087f},s>0?lens:red,14,7,forward);
            for(int b=0;b<2;b++)m.ball(p+f.side*(b*.114f-.06f)+forward*(s*.077f),
               {.046f,.046f,.011f},s>0?Mat(0xdde5e0,Metal):Mat(0xf85239,Car),10,6,forward);
            m.ball(p+f.side*k*.142f+forward*float(s)*.05f,{.051f,.059f,.018f},{0xe98a37,Car},8,5,forward);
        }
        if(s>0){
            box(0,.568f,l+.005f,.708f,.155f,.044f,black);
            for(int i=0;i<5;i++)box(0,.502f+i*.029f,l+.028f,.678f,.011f,.008f,chrome);
            m.orb(f.p(0,.58f,l+.043f),.049f,chrome,10,6);
        }else{
            if(van)box(0,1.339f,-l-.018f,1.18f,.712f,.034f,window);
            box(0,.78f,-l-.011f,.72f,.037f,.048f,chrome);
            box(0,.714f,-l-.037f,.199f,.031f,.025f,black);
            m.tube(f.p(.43f,.188f,-l-.08f),f.p(.43f,.188f,-l+.26f),.047f,chrome,10);
            m.tube(f.p(.43f,.188f,-l-.082f),f.p(.43f,.188f,-l-.079f),.037f,black,10);
        }
    }
    box(0,.186f,0,1.41f,.12f,2*l-.29f,black);
    for(float k:{-1.f,1.f}){
        V side=f.side*k;
        float tz=van?.697f:.623f;
        for(float a:{-1.f,1.f}){
            V c=f.p(k*(w-.015f),.311f,a*tz*l);
            m.tube(c-side*.118f,c+side*.059f,.327f,black,28);
            m.ring(c+side*.044f,side,.246f,.072f,rubber,28,9);
            m.tube(c+side*.076f,c+side*.101f,.192f,chrome,24);
            m.tube(c+side*.101f,c+side*.103f,.149f,black,24);
            for(int j=0;j<7;j++){
                V u=forward*sinf(Tau*j/7)+Y*cosf(Tau*j/7);
                m.tube(c+side*.105f,c+side*.104f+u*.169f,.016f,chrome,5);
            }
            m.orb(c+side*.106f,.047f,chrome,9,5);
            V last=c+side*.059f-forward*.36f;
            for(int j=1;j<=14;j++){
                V q=c+side*.059f-forward*(cosf(j*Pi/14)*.36f)+Y*(sinf(j*Pi/14)*.36f);
                m.tube(last,q,.024f,black,6,false);last=q;
            }
        }
        box(k*(w+.007f),.289f,0,.054f,.073f,2*tz*l-.65f,body);
        for(float d:{-.926f,.045f,.842f}){
            box(k*(w+.009f),.557f,d,.009f,.52f,.009f,black);
            if(d<.5f)box(k*(w+.016f),.748f,d+.18f,.029f,.035f,.164f,chrome);
        }
        V mirror=f.p(k*(w+.125f),.937f,.90f);
        m.tube(mirror,f.p(k*(w-.03f),.859f,.898f),.033f,black);
        m.ball(mirror,{.137f,.077f,.079f},body,14,7,forward);
        m.ball(mirror-forward*.043f,{.112f,.059f,.058f},chrome,12,6,forward);
    }
    m.block(centre.x-w-.16f,centre.x+w+.16f,centre.z-l-.11f,centre.z+l+.11f);
}
inline void bicycle(Mesh& m,V p,V d,u32 paint){
    Mat rubber(0x27252b),rim(0xa5a39c,Metal),body(paint,Car),dark(0x473830,Grain);
    V side=d.right();
    for(float k:{-.52f,.52f}){
        V c=p.up(.333f)+d*k;
        m.ring(c,side,.319f,.022f,rubber,28,6);
        m.ring(c,side,.293f,.013f,rim,28,4);
        m.tube(c-side*.072f,c+side*.072f,.027f,rim,8);
        for(int j=0;j<16;j++){
            float a=j*Tau/16;
            m.tube(c+side*((j%2)*.054f-.027f),c+(d*cosf(a)+Y*sinf(a))*.301f,.0033f,rim,3,false);
        }
    }
    V c=p.up(.32f),back=c-d*.52f,front=c+d*.52f,stem=p.up(.896f)-d*.14f,head=p.up(.931f)+d*.326f;
    for(float s:{-1.f,1.f}){
        m.tube(back+side*s*.045f,stem,.013f,body,6);
        m.tube(back+side*s*.045f,c,.013f,body,6);
        m.tube(front+side*s*.045f,head,.016f,body,6);
    }
    m.tube(c,head.up(-.088f),.028f,body);
    m.tube(stem.up(-.09f),head.up(-.08f),.021f,body);
    m.tube(c,stem,.017f,rim);m.ball(stem,{.099f,.037f,.155f},dark,10,5,d);
    m.tube(head,head.up(.17f),.017f,rim);
    m.tube(head.up(.17f)+side*.31f,head.up(.17f)-side*.31f,.018f,rubber);
    m.ring(c+side*.083f,side,.09f,.013f,rim);
    m.tube(c+side*.09f,back,.012f,rim);
    m.tube(c.up(-.04f),p+side*.26f,.011f,rim);
    // Basket ribs, headlamp, pedals, mudguards, rack and reflector.
    auto pos=[&](float x,float y,float z){return p+side*x+Y*y+d*z;};
    for(float f:{-1.f,1.f}){
        V a=pos(.135f*f,.337f+.119f*f,.088f*f);
        m.tube(c+side*(f*.077f),a,.013f,rim,6);
        m.localBox(a+side*(.029f*f),d,{.107f,.029f,.072f},rubber);
        m.tube(back+side*(.071f*f),pos(.068f*f,.721f,-.659f),.008f,rim,5);
        m.tube(pos(.07f*f,.723f,-.74f),pos(.07f*f,.723f,-.214f),.0085f,rim,5);
        m.tube(head.up(.168f)+side*(f*.22f),pos(f*.237f,1.122f,.184f),.019f,dark);
        V o=c+d*(f*.52f);
        for(int k=-6;k<6;k++){
            auto arch=[&](int j){float r=j*.178f;return o+Y*(.366f*cosf(r))+d*(.366f*sinf(r));};
            m.plank(arch(k),arch(k+1),.054f,.008f,body,side);
        }
    }
    for(int i=0;i<4;i++)m.tube(pos(-.075f,.72f,-.348f-i*.121f),pos(.075f,.72f,-.348f-i*.121f),.007f,rim,5);
    m.localBox(pos(0,.693f,-.75f),d,{.057f,.046f,.023f},{0xb32010,Car});
    m.tube(pos(0,.774f,.479f),pos(0,.774f,.611f),.047f,rim,12);
    m.tube(pos(0,.774f,.61f),pos(0,.774f,.638f),.04f,Mat(0xe0ded7,Glass),12);
    if(p.z<-211||paint!=0x53958a){
        for(int j=0;j<=4;j++){
            float y=.833f+j*.055f,w=.124f+.012f*j,l=.107f+.011f*j;
            for(float f:{-1.f,1.f}){
                m.tube(pos(f*w,y,.551f-l),pos(f*w,y,.551f+l),j==4?.007f:.0044f,rim,4,false);
                m.tube(pos(-w,y,.551f+f*l),pos(w,y,.551f+f*l),j==4?.007f:.0044f,rim,4,false);
            }
        }
        for(int j=-3;j<=3;j++)for(float f:{-1.f,1.f}){
            m.tube(pos(.124f*f,.832f,.551f+j*.0356f),pos(.172f*f,1.053f,.551f+j*.0503f),.0043f,rim,4,false);
            m.tube(pos(.0413f*j,.832f,.551f+f*.107f),pos(.0573f*j,1.053f,.551f+f*.151f),.0043f,rim,4,false);
        }
        m.localBox(pos(0,.83f,.551f),d,{.252f,.016f,.211f},rim);
        m.tube(pos(0,.82f,.546f),pos(0,.817f,.366f),.018f,body,5);
    }
    m.block(p.x-.357f,p.x+.357f,p.z-.893f,p.z+.893f);
}
}
