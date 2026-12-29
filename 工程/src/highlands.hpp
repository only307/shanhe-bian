#pragma once
#include "heritage.hpp"
#include "groves.hpp"
#include "models.hpp"

namespace valley::high {
const Mat chalk(0xf6ebd4,Plaster,3.1f),ox(0xa73328,Plaster,3.4f),
          umber(0x412821,Grain,2),gilt(0xfbc052,Gilt,2,.57f),
          parapet(0x7c271d,Plaster),rock(0x796656,Scree,4.8f),shade(0x262029);
inline void stupa(Mesh& m,V p,V f,float s){
    for(int j=0;j<4;j++){
        float w=s*(3.6f-.45f*j);
        m.localBox(p.up((j*.437f+.149f)*s),f,{w,.461f*s,w},chalk);
    }
    auto under=[&](float y){return p.up(s*y);};
    m.localBox(under(1.527f),f,{2.315f*s,.344f*s,2.315f*s},ox);
    m.cone(under(1.61f),under(1.88f),1.21f*s,.932f*s,chalk,20);
    m.cone(under(1.88f),under(2.811f),.931f*s,1.267f*s,chalk,24);
    m.cone(under(2.811f),under(3.21f),1.269f*s,1.172f*s,chalk,24);
    m.cone(under(3.21f),under(3.535f),1.173f*s,.716f*s,chalk,24);
    m.localBox(under(3.597f),f,{1.59f*s,.198f*s,1.59f*s},ox);
    for(V face:{f,-f,f.right(),-f.right()}){
        m.localBox(under(2.612f)+face*(1.19f*s),face,{.554f*s,.914f*s,.216f*s},gilt);
        m.panel(under(2.634f)+face*(1.318f*s),face.right()*(.335f*s),-Y*(.622f*s),face,umber);
        m.orb(under(2.543f)+face*(1.333f*s),.092f*s,gilt,8,5);
    }
    m.cone(under(3.737f),under(5.31f),.649f*s,.134f*s,gilt,14);
    for(int i=0;i<9;++i)m.pole(under(3.713f+i*.19f),.071f*s,(.766f-i*.067f)*s,umber,14);
    m.pole(under(5.31f),.14f*s,.472f*s,gilt,12);
    m.orb(under(5.633f),.191f*s,gilt,11,7);
    m.cone(under(5.731f),under(6.129f),.167f*s,.02f*s,gilt,9);
}
inline void flagline(Mesh& m,V a,V b,int count,float size){
    u32 colors[]={0x314992,0xfff3d9,0xd63420,0x329572,0xffc33a};
    auto t=[&](float f){return mix(a,b,f)-Y*(size*6.27f*f*(1-f));};
    for(int j=0;j<count;j++){
        V p=t(j/(float)count),q=t((j+1)/(float)count);
        V down=(dir(125+19.f*j)*.22f-Y)*size;
        m.tube(p,q,.026f,umber,3,false);
        p=mix(p,q,.081f);q=mix(q,p,.14f);
        V n=((b-a).right()+Y*.48f).unit();if(n.z>0)n=-n;
        m.face(p,q,q+down,p+down,n,Mat(colors[j%5],Flag),{0,0},{1,1});
    }
}
inline void block(Mesh& m,V p,V f,float w,float d,int floors,bool main,bool crown,float skirt=5){
    V r=f.right();
    float h=3.36f*floors+.91f;
    Mat wall=main?ox:chalk;
    m.localBox(p.up(-skirt*.5f),f,{w+.17f,skirt+.01f,d+.17f},chalk*.79f);
    m.localBox(p.up(h*.5f),f,{w,h,d},wall);
    m.localBox(p.up(h-.267f),f,{w+.62f,.89f,d+.62f},parapet);
    m.localBox(p.up(h+.278f),f,{w+.901f,.246f,d+.901f},umber);
    m.localBox(p.up(h+.464f),f,{w+.71f,.165f,d+.71f},chalk);
    for(V a:{f,r,-r,-f}){
        V u=a.right();
        float width=fabsf(f.dot(a))>.5f?w:d,length=width==w?d:w;
        V here=p+a*(length*.5f+.078f);
        int n=max(1,int(width/2.87f));
        float step=width/n;
        for(int j=0;j<n;j++)for(int k=0;k<floors;k++){
            V c=here+u*(step*(j-(n-1)*.5f))+Y*(1.93f+k*3.36f);
            bool center=main&&abs(2*j-n+1)<4;
            bool lit=center?j!=1:(j*3+k*5+int(floorf(p.z))+790)%7<2;
            m.localBox(c,a,{1.61f,2.04f,.196f},umber);
            m.localBox(c.up(-.741f),a,{1.79f,.522f,.243f},umber);
            m.panel(c+a*.143f,u*1.211f,-Y*1.467f,a,lit?lamp(0xffaa59,.871f):shade);
            m.localBox(c+a*.175f,a,{.09f,1.544f,.085f},umber);
            m.localBox(c.up(.193f)+a*.187f,a,{1.24f,.101f,.091f},umber);
            m.localBox(c.up(.993f),a,{2.13f,.236f,.553f},main?chalk:parapet);
            m.localBox(c.up(.771f),a,{1.817f,.148f,.39f},chalk);
            if(lit)m.warm(c+a*.944f,.618f,5.81f);
        }
        m.plank(here.up(h-.331f)-u*width*.49f,here.up(h-.331f)+u*width*.49f,.198f,.142f,gilt);
    }
    if(!crown)return;
    V q=p.up(h+.57f);
    m.localBox(q.up(1.44f),f,{w*.81f,3,d*.81f},ox);
    for(float k:{-.386f,.386f}){
        V c=q+r*(w*k);
        m.localBox(c.up(1.41f),f,{1.63f,3.51f,d*.91f},chalk);
        for(float a:{-.41f,.41f})m.pole(c+f*(d*a),7.24f,.164f,gilt,7);
    }
    m.panel(q.up(1.65f)+f*d*.412f,r*(w*.56f),-Y*1.66f,f,lamp(0xffb345,.948f));
    for(int i=-3;i<=3;i++)m.pole(q+f*d*.42f+r*float(i)*.094f*w,2.88f,.171f,umber,5);
    heritage::roof(m,q.up(3),f,w*.92f,d*.99f,3.66f,gilt,true,w*.209f);
    m.orb(q.up(7.16f),.665f,gilt,9,6);
    m.pole(q.up(6.57f),2.64f,.174f,gilt,7);
}
#include "gilding.inl"
#include "lamasery.inl"
#include "sunsteps.inl"
inline void monastery(Mesh& m,const World& w){
    V p=at(Xizang,269,-77,22.73f);
    V f=-dir(14),r=f.right();
    w.clear(p,41.f);w.clear(p+f*25,26);
    auto q=[&](float x,float z,float y=0){return p+r*x+f*z+Y*y;};
    m.batch();
    terraces(m,p,f);
    V last=pilgrimRoad(m,w,p,f);
    approach(m,w,p,f,last);
    for(auto c:{V{-25,0,13},V{23,0,11},V{17,0,11},V{-11,0,14}})stupa(m,q(c.x,c.z,.241f),f,1.139f);
    V a=q(-26,13,.31f),b=q(24,14,.31f);
    m.pole(q(2.8f,23.06f,4.18f),1.69f,.111f,umber,6);
    for(auto v:{a,b})m.pole(v,13.8f,.141f,umber,6);
    flagline(m,a.up(13.6f),q(-1,4,19),20,1.069f);
    flagline(m,b.up(13.6f),q(-1,4,19),20,1.069f);
    flagline(m,a.up(10),q(2.8f,23.06f,5.72f),26,.80f);
    flagline(m,b.up(11),q(2.8f,23.06f,5.72f),21,.739f);
    alpineGarden(m,w,p,f);
    m.batch();m.report("monastery");
}
}
