// A small second-level circular promenade among the existing tower sites.
// Horizontal distances here are in the historical city block units. Only
// its own geometry is scaled at the end, as for the original tower meshes.
namespace pearlwalk {
inline const Mat granite(0xa3a29c,Quay,3.8f),limestone(0xd6d5ce,Carved,2.71f);
inline const Mat strip(0xffbd78,Ribbon,1,.812f),whiteLine(0xbcd3fe,Ribbon,1,.573f);
inline const Mat paint(0xd8d1c2,Metal),blue(0x364868,Metal),tarmac(0x4b505f,Paving,4);
inline const Mat box(0x553435,OldTimber),panel(0x424c67,WindowLit,1,.914f);
inline const Mat grass(0x57723e),leaf(0x3b694e),petal(0x9c3d39);
constexpr int sectors=108;
constexpr float U=-37,D=493,R=24.08f,B=2.31f,F=2.74f,deck=9.846f;
inline V radial(float deg){return dir(City+deg);}
inline V pt(int k,float radius,float y){return p(U,D,y)+radial(k*(360.f/sectors))*radius;}

// Split the rim at the four access bridges.
inline bool access(int i){
    int r=i%27;
    return r>=25||r<2;
}
inline void spans(Mesh& m){
    for(int i=0;i<sectors;i++){
        auto a=[i](float r,float y){return pt(i,r,y);};
        auto b=[i](float r,float y){return pt(i+1,r,y);};
        m.quad(a(R-B,deck),b(R-B,deck),b(R+B,deck),a(R+B,deck),granite,Y);
        m.quad(a(R-B,deck-.946f),b(R-B,deck-.946f),b(R+B,deck-.946f),a(R+B,deck-.946f),blue,-Y);
        for(float k:{-1.f,1.f}){
            float edge=R+B*k;
            V norm=radial((i+.5f)*360/sectors)*k;
            m.quad(a(edge,deck),b(edge,deck),b(edge,deck-.724f),a(edge,deck-.724f),limestone,norm);
            m.quad(a(edge,deck-.724f),b(edge,deck-.724f),b(edge,deck-.946f),a(edge,deck-.946f),blue,norm);
            float lip=edge+k*.031f;
            m.quad(a(lip,deck-.542f),b(lip,deck-.542f),b(lip,deck-.751f),a(lip,deck-.751f),strip,norm);
            if(k>0&&access(i))continue;
            m.tube(a(edge,deck+.722f),b(edge,deck+.722f),.061f,k>0?paint:alloy,4,false);
            m.tube(a(edge,deck+.423f),b(edge,deck+.423f),.033f,steel,4,false);
            m.pole(a(edge,deck-.083f),.846f,.049f,steel,5,false);
            if(k>0){
                m.plank(a(edge,deck+.19f),b(edge,deck+.19f),.482f,.36f,box);
                m.plank(a(edge,deck+.411f),b(edge,deck+.411f),.447f,.126f,i%8<5?leaf:petal);
            }
        }
        if(i%6==0){
            V base=a(R,F);
            m.pole(base.up(-.346f),.798f,.769f,granite,12);
            m.cone(base,a(R,deck-1.28f),.548f,.383f,paint,10);
            for(float t:{-1.f,1.f})
                m.cone(a(R,deck-3.94f),a(R+1.59f*t,deck-.554f),.346f,.261f,paint,7);
            m.pole(a(R,deck-1.6f),.922f,.674f,blue,9);
        }
        if(i%9==3){
            V wick=a(R-B,deck+2.949f);
            m.pole(a(R-B,deck),3.17f,.092f,steel,6);
            m.pole(wick.up(-.385f),.692f,.144f,whiteLine,7);
            m.warm(wick,1.12f,4.1f);
        }
    }
}
inline void entries(Mesh& m){
    for(int j=0;j<4;j++){
        V n=radial(90.f*j),side=n.right();
        V q=p(U,D,deck)+n*(R+B-.239f);
        float length=j==0?3.531f:j==1?2.528f:j==2?6.519f:3.298f;
        V b=q+n*length,centre=(q+b)*.5f;
        m.localBox(centre.up(-.41f),n,{5.178f,.802f,length+.129f},limestone);
        for(float k:{-1.f,1.f}){
            V offset=side*k*2.549f;
            m.plank(q+offset-Y*.591f,b+offset-Y*.591f,.176f,.214f,strip);
            m.plank(q+offset+Y*.652f,b+offset+Y*.652f,.126f,.138f,paint);
            for(int i=0;i<3;i++)
                m.pole(mix(q,b,i*.5f)+offset,.71f,.063f,steel,5,false);
        }
        // The enclosed lift core doubles as the outer pier. The southern
        // leg opens towards the promenade, the other three onto sidewalks.
        V foot=b.top(1.12f);
        m.localBox(foot.up(.82f),n,{4.49f,2.536f,4.347f},granite);
        surface(m,foot.up(1.445f),n,3.823f,3.611f,9.832f,rgb(0x6496ab),.976f,3.2f,WindowLit);
        m.localBox(foot.up(11.369f),n,{4.33f,.374f,4.18f},paint);
        m.localBox(foot.up(11.186f),n,{4.034f,.169f,3.899f},whiteLine);
        for(float sign:{-1.f,1.f}){
            V front=foot+side*(1.836f*sign);
            m.pole(front+n*1.813f,11.272f,.144f,alloy,7,false);
            m.pole(front-n*1.813f,11.272f,.144f,alloy,7,false);
        }
    }
}

inline void circle(Mesh& m){
    V a=p(U,D,F);
    m.pole(a.up(-2.62f),2.62f,R+B+.2f,tarmac,96);
    m.pole(a.up(-.01f),.386f,16.604f,limestone,72);
    m.pole(a.up(.18f),.281f,16.11f,grass,72);
    m.pole(a.up(.4f),.585f,8.115f,leaf,48);
    m.pole(a.up(.901f),.674f,5.816f,limestone,36);
    m.pole(a.up(1.55f),.037f,5.613f,Mat(0x5590af,Metal),36);
    for(int i=0;i<sectors;++i){
        for(float r:{16.846f,19.421f,22.874f})if(i%3||r!=19.421f)
            m.quad(pt(i,r,F+.023f),pt(i+1,r,F+.023f),pt(i+1,r+.134f,F+.023f),pt(i,r+.134f,F+.023f),paint,Y);
        if(i%3==0){
            V q=pt(i,14.841f,F);
            m.ball(q.up(.512f),{1.28f,.861f,1.316f},i%12?leaf:petal,7,4);
            if(i%9==0)m.pole(pt(i,16.26f,F+.344f),.128f,.131f,strip,7,false);
        }
    }
    spans(m);
    entries(m);
}
inline void pavilion(Mesh& m,V c){
    // Keep the original three legs. A low, glazed hall wraps the centre
    // shafts. Slender roof fins direct the eye up the tapered supports.
    V b=c.top(6.761f);
    m.pole(b.up(-1.47f),1.91f,17.719f,granite,64);
    m.pole(b.up(.422f),.566f,17.13f,limestone,64);
    gallery(m,b.up(.961f),15.972f,5.057f,54,2,.862f);
    m.pole(b.up(3.112f),.352f,16.2f,paint,54);
    m.pole(b.up(5.831f),.62f,17.826f,blue,64);
    m.pole(b.up(6.429f),.175f,17.861f,strip,64);
    m.cone(b.up(6.588f),b.up(8.594f),17.813f,10.48f,steel,64);
    m.pole(b.up(8.263f),.47f,10.816f,alloy,54);
    for(int j=0;j<36;j++){
        V radial=dir(10.f*j);
        V a=b+radial*16.858f;
        m.pole(a.up(.53f),5.665f,.163f,paint,6,false);
        m.tube(b.up(6.62f)+radial*17.762f,b.up(8.649f)+radial*10.588f,.123f,j%3?paint:whiteLine,4,false);
        if(j%3==0){
            m.warm(a.up(3.524f)+radial,3.16f,7.27f);
            m.pole(a.up(2.717f)+radial*.224f,1.415f,.127f,strip,6);
        }
    }
    for(int j=0;j<3;j++){
        V n=dir(City+j*120+24);
        V a=b+n*25.15f;
        m.pole(a.up(-2.757f),3.140f,4.022f,granite,24);
        m.pole(a.up(.371f),.213f,4.12f,whiteLine,24);
        m.pole(a.up(.564f),1.52f,3.687f,blue,24);
        for(float t:{-1.f,1.f}){
            V start=c+n*27.31f,head=c.up(40)+n*6.63f;
            V r=n.right()*t;
            m.tube(mix(start,head,.149f)+r*2.879f,
                   mix(start,head,.956f)+r*2.126f,.087f,paint,6,false);
            m.tube(mix(start,head,.166f)+r*2.93f,
                   mix(start,head,.318f)+r*2.837f,.105f,strip,6,false);
        }
    }
}


#include "city_garden.inl"
inline void build(Mesh& m,const World& w){
    m.batch(Downtown);
    size_t lower=m.verts.size(),firstLight=m.wicks.size();
    gardens(m,w);
    circle(m);
    pavilion(m,p(-78,438,2.8f));
    m.batch(Leaves);
    Rng g(71131);
    for(int j=0;j<21;j++){
        V q=p(U,D,F+.28f)+dir(j*360.f/21)*g.r(10.51f,12.93f);
        float angle=atan2f(-q.x,-q.z)/Rad;
        wood::grow(m,g.coin()?5:3,q,g.r(3.11f,6.164f),mix(rgb(0x355537),rgb(0x99a758),g.r()),1.093f,angle,1);
    }
    m.batch(Downtown);
    for(size_t i=lower;i<m.verts.size();i++){
        auto& q=m.verts[i].pos;
        q=q*V{cityScale,cityScale*.916f,cityScale};
    }
    for(size_t i=firstLight;i<m.wicks.size();i++){
        auto& lamp=m.wicks[i];
        lamp.p=lamp.p*V{cityScale,cityScale*.916f,cityScale};
        lamp.radius*=cityScale;
    }
    m.batch();
}
}
