#pragma once
#include "heritage.hpp"
namespace valley::city {
const Mat alloy(0xa1a5ad,Metal,2,.85f),steel(0x4e5b6d,Metal),navy(0x354660,Glass),porphyry(0x993746,Metal),
    ceramic(0xaca49a,Plaster),sandstone(0xd2bda0,Scree,6),lit=lamp(0xffb548,1.412f);
inline V p(float u,float d,float h=0){return at(City,d,u,h);}
inline const V f=dir(City),s=f.right();
inline void surface(Mesh& m,V pt,V facing,float w,float d,float h,V color,float power,float cell=2.6f,u32 style=Windows){
    V c=pt.up(h*.5f),side=facing.right();
    for(V n:{facing,-facing,side,-side}){
        bool along=fabsf(n.dot(facing))>.5f;
        float length=along?w:d;
        // Distinct suites along adjacent wings. Align floors around each
        // setback of Jin Mao without restarting the same three lit rooms.
        V corner=c+n*(.5f*(along?d:w));
        float u=float(hash(u32(fabsf(corner.x*694+corner.z*775+29*n.x)))%387);
        float v=style==Glint?roundf(pt.y*.499f):0.f;
        float rows=roundf(h/cell),cols=roundf(length/(cell*.73f));
        if(style==Glint)
            m.panel(corner,n.right()*length,-Y*h,n,Mat(color,style,cell,power),{u,v+rows},{u+cols,v});
        else m.panel(corner,n.right()*length,-Y*h,n,Mat(color,style,cell,power),{u,0},{u+cols,rows});
    }
    m.panel(pt.up(h),side*w,facing*d,Y,steel);
}
#include "lantern_tower.inl"
inline void twisting(Mesh& m,V base){
    constexpr int N=24,L=36;
    auto pt=[&](int i,int j){
        float h=(float)j/L,a=i*Tau/N;
        float r=(1+.109f*cosf(3*a))*(26.9f-10.8f*h+.925f*cosf(h*Tau));
        float q=a+h*2.0809f;
        return base+V{r*cosf(q),h*295,r*sinf(q)};
    };
    for(int j=0;j<L;j++){
        float h=j/(float)L;
        for(int k=0;k<N;k++){
            V a=pt(k,j),b=pt(k+1,j),c=pt(k+1,j+1),d=pt(k,j+1);
            V n=(b-a).cross(d-a).unit();
            if(n.dot(a-base)<0)n=-n;
            V col=mix(rgb(0x354968),rgb(0x719bb1),h);
            m.face(a,b,c,d,n,Mat(col,Curtain,2.16f,.473f),{k*3.f,j*4.f},{k*3.f+3,j*4.f+4});
            if(k%2==0)m.tube(a+n*.186f,d+n*.186f,.19f,alloy,5,false);
            if(k%8==1)m.tube(a+n*.37f,d+n*.37f,.338f,lamp(0x59b8ff,1.27f),5,false);
            if(j%4==0)m.tube(a+n*.15f,b+n*.15f,.354f,steel,6,false);
            if(j>33)m.tube(a+n*.36f,b+n*.36f,.356f,lamp(0x7edaff,1.6f),6,false);
            if(j==L-1){
                float rise=6+4.51f*cosf(Tau*k/N+.72f);
                float rise2=6+4.51f*cosf(Tau*(k+1)/N+.72f);
                m.quad(d,c,c.up(rise2),d.up(rise),navy,n);
                m.tube(d.up(rise),c.up(rise2),.758f,lamp(0xfed171,1.7f),6);
            }
        }
    }
    m.orb(base.up(306.34f),.514f,Mat(0xff4542,Beacons),7,4);
}
inline void financial(Mesh& m,V base){
    V front=dir(City+13),side=front.right();
    float w=21,h=241,d=22;
    V col=rgb(0x355787);
    for(float k:{1.f,-1.f}){
        V p0=base+side*w*k;
        m.tube(p0,p0.up(h),.552f,lamp(0x579fff,1.04f),6);
        for(float a:{-1.f,1.f}){
            V u=base+side*w*a+front*k*d*.5f;
            m.tube(u,u.up(h),.534f,lamp(0x59b9ff,1.42f),6);
            m.tube(u.up(151),u.up(207)-side*a*9.221f,.728f,alloy,5);
        }
        V n=front*k;
        V low=base+n*d*.5f;
        m.face(low-side*w,low+side*w,low.up(207)+side*w,low.up(207)-side*w,n,Mat(col,Crown,2.38f,.293f),{0,0},{25,99});
    }
    for(float k:{1.f,-1.f}){
        V left=base+side*w*k;
        V a=left.up(207),b=left.up(h);
        for(float sign:{-1.f,1.f}){
            V v=front*(d*.5f*sign);
            m.face(a+v,b+v,b-side*k*2.23f+v,a-side*k*11.9f+v,front*sign,
                   Mat(0x406588,Crown,2,.392f),{0,0},{15,5});
            if(sign<0){
                V l=a-side*k*11.9f,u=b-side*k*2.23f;
                m.face(l-v,u-v,u+v,l+v,(-side*k+Y*.289f).unit(),Mat(0x6594b4,Crown,2,.172f),{0,0},{17,9});
                m.panel(l.up(-.251f),front*d,-Y*.476f,-side*k,alloy);
            }
            m.tube(b-side*k*2.23f+v,a-side*k*11.9f+v,.737f,lamp(0x89caff,1.16f),6);
        }
        m.panel(left.up(h*.5f),front*d,-Y*h,side*k,Mat(col,Crown,2,.338f),{0,0},{12,106});
    }
    surface(m,base.up(237.77f),front,w*2+.58f,d+.517f,6.322f,rgb(0x5d7fa7),.657f,2.01f,Crown);
    m.localBox(base.up(237.762f),front,{w*2+.41f,.157f,d+.634f},steel);
    m.localBox(base.up(206.939f),front,{w*2+.126f,.243f,d+.071f},alloy);
    for(float k:{-1.f,1.f}){
        V q=base.up(244.23f)+side*(w*.827f*k);
        m.pole(q,2.72f,.186f,alloy,6);
        m.orb(q.up(2.791f),.354f,Mat(0xff4332,Beacons),8,6);
    }
    for(float y:{206.f,238.f,244.f})m.localBox(base.up(y),front,{w*2+1.289f,.364f,d+1.45f},Mat(0x70c6ff,Ribbon,1,.621f));
}
inline void pagodaTower(Mesh& m,V base){
    V z=dir(City+32);float y=0;
    const Mat gold(0xffc373,Ribbon,1,.647f),bronze(0x836849,Metal),ashes(0x5a5557,Metal);
    // Each existing setback carries four glazed bays with double piers.
    for(int j=0;j<10;j++){
        float w=34-2.041f*j,h=j==0?53.64f:20.013f-j*1.16f;
        V a=base.up(y);
        surface(m,a,z,w,w,h,rgb(0x65564a),.441f,2,Glint);
        m.localBox(a.up(h-.244f),z,{w+.436f,.593f,w+.436f},ashes);
        m.localBox(a.up(h+.116f),z,{w+.296f,.173f,w+.296f},gold);
        for(int k=0;k<4;k++){
            V n=dir(City+32+90.f*k),s=n.right();
            V wing=a+n*w*.471f;
            float width=w*.355f,depth=w*.374f;
            surface(m,wing,n,width,depth,h,rgb(0x595861),.361f,2.111f,Glint);
            m.localBox(wing.up(h-.149f),n,{width+.433f,.421f,depth+.487f},alloy);
            m.localBox(wing.up(h+.153f),n,{width+.25f,.237f,depth+.252f},gold);
            for(float side:{-1.f,1.f}){
                V b=wing+n*(.5f*depth)+s*(width*.48f*side);
                m.pole(b,h+.411f,.241f,bronze,6);
                m.pole(b+n*.223f,h+.377f,.104f,gold,5);
                V c=a+n*w*.503f+s*(w*.443f*side);
                m.localBox(c.up(h*.5f),n,{.597f,h+.547f,.373f},bronze);
                m.pole(c+n*.179f,h+.454f,.106f,gold,5);
            }
            int floors=max(2,int(h/2.36f));
            for(int l=1;l<floors;l++){
                V b=wing+n*(depth*.503f)+Y*(h*l/floors);
                m.localBox(b,n,{width,.127f,.327f},l%4?ashes:bronze);
            }
        }
        y+=h;
    }
    V peak=base.up(y);
    m.cone(peak,peak.up(16.961f),7.412f,1.64f,Mat(0x6b5550,Glint,1.878f,.44f),16);
    for(int j=0;j<10;j++){
        float r=8.271f-.62f*j;
        m.ring(peak.up(1.747f*j),Y,r,j%3?.138f:.178f,j%3?alloy:gold,16,4);
    }
    for(int j=0;j<8;j++)
        m.tube(peak+dir(45.f*j)*8.761f,peak.up(20.28f)+dir(45.f*j)*.61f,.201f,gold,5);
    m.cone(peak.up(14),peak.up(29),1.161f,.143f,bronze,8);
    m.orb(peak.up(29),.431f,{0xff4542,Beacons},8,5);
}
#include "embassy.inl"
inline void office(Mesh& m,Rng& g,V q,V angle,float width,float depth,float h,int kind){
    V color=mix(rgb(0x263a55),rgb(0x82776c),g.r());
    if(kind==0)color=mix(rgb(0x29527a),rgb(0x68859e),g.r());
    float energy=g.r(.065f,.57f);
    Rng detail(hash(u32(fabsf(3918*q.x+457*q.z))));
    Mat bands=detail.coin(.59f)?lamp(detail.coin()?0xf4af6d:0xfeca93,detail.r(.44f,1.626f)):lamp(detail.coin()?0x79a4ff:0x4dddff,detail.r(.763f,1.572f));
    highrise(m,q,angle,width,depth,h,color,energy,g.r(2.13f,3.2f),kind,bands,detail);
    if(kind==0||kind==2){
        surface(m,q.up(h),angle,.78f*width,.77f*depth,h*.144f,color*.82f,energy,2.342f);
        h*=1.144f;
    }
    Mat light=lamp(g.coin()?0xffad64:0x74c8ff,g.r(.46f,1.38f));
    if(kind!=3&&kind!=1&&kind!=4){
        m.localBox(q.up(h),angle,{width*.789f,.673f,depth*.793f},steel);
        for(V n:{angle,-angle,angle.right(),-angle.right()}){
            float span=fabsf(n.dot(angle))>.5f?width:depth,perp=span==width?depth:width;
            m.plank(q.up(h)+n*(perp*.395f+.064f)-n.right()*(span*.397f),q.up(h)+n*(perp*.395f+.064f)+n.right()*(span*.397f),.25f,.55f,light);
        }
        if(g.coin(.44f)){
            V c=q+angle.right()*(width*.39f)-angle*(depth*.39f);
            m.pole(c,h,.267f,light,5);
        }
    }
    if(g.coin(.58f))m.localBox(q.up(h+1.76f),angle,{width*.38f,3.567f,depth*.527f},ceramic);
    if(g.coin(.17f))m.pole(q.up(h),7.947f,.174f,alloy,5);
}
inline void embankment(Mesh& m,const World& land){
    Rng g(312);
    for(int shore:{-1,1}){
        float k=(float)shore;
        int lo=shore>0?-20:-9,hi=shore>0?21:15;
        for(int j=lo;j<hi;++j){
            float a=j*12.4f,b=a+12.4f;
            auto bank=[&](float t){return p(t,pearl(t)+k*57,4.45f);};
            V start=bank(a),end=bank(b);
            m.quad(start,end,end.up(-7.2f),start.up(-7.2f),{0x827669,Quay,6},(end-start).right().unit()*k);
            m.quad(start,end,end+f*15*k,start+f*15*k,{0x8f8172,Paving,7},Y);
            V backA=start+f*(15*k),backB=end+f*(15*k);
            m.quad(backA,backB,backB.up(-8.32f),backA.up(-8.32f),{0x857867,Quay,6},-(end-start).right().unit()*k);
            m.tube(start,end,.28f,lit,6,false);
            for(int h=0;h<2;h++){
                V t=mix(start,end,.24f+h*.5f)+f*3*k;
                m.pole(t,3.87f,.14f,steel,6);
                m.orb(t.up(3.866f),.347f,lamp(0xffc279,2.56f),7,4);
                m.warm(t.up(2.961f),1.682f,6.496f);
            }
            V q=mix(start,end,.5f)+f*8.6f*k;
            if(g.coin(.71f)){
                m.pole(q,3.29f,.184f,steel,6);
                m.batch(Leaves);
                float aim=atan2f(-q.x,-q.z)/Rad;
                wood::grow(m,g.coin(.31f)?6:3,q.up(-.134f),g.r(5.741f,7.162f),rgb(0x536e43),.796f,aim+g.r(-8,8),1);
                m.batch(Downtown);
            }
        }
    }
    // Low neoclassical blocks on the near bank leave room for the towers behind.
    for(int j=-4;j<=5;j++){
        if(j==0||j==2||j==5)continue;
        float u=j*24.6f+22;
        float d=pearl(u)-82.65f;
        V a=p(u,d,1.67f),b=p(u+9,d+pearl(u+9)-pearl(u),1.67f);
        V n=-(b-a).unit().right();
        float h=g.r(7,11);
        for(float t:{-1.f,0.f,1.f})m.warm(a+n*7.51f+n.right()*(6.271f*t)+Y*.62f*h,1.996f,7.41f);
        surface(m,a,n,19.86f,14.1f,h,rgb(0xcab492),.29f,2.143f,Bund);
        for(int k=-4;k<=4;k++)m.pole(a-n*7.226f+n.right()*float(k)*2.11f,h+.17f,.424f,sandstone,6);
        for(float y:{h,h*.42f}){
            m.localBox(a.up(y),n,{20.41f,.584f,14.67f},sandstone);
            for(auto k:{-1.f,1.f})m.localBox(a.up(y+.332f)+n*k*7.341f,n,{20.486f,.236f,.238f},lit);
        }
        if(j==-2||j==4){
            m.localBox(a.up(h+3),n,{8.81f,6.9f,6.512f},sandstone);
            m.orb(a.up(h+6.64f),3.13f,Mat(0x4e806c,Metal),10,6);
            m.pole(a.up(h+8),6,.223f,lit,6);
        }
    }
    // The channel shallows near both ends of the bend. Use surveyed
    // moorings here, with an explicit lane on either side of the centre.
    struct Ferry{float u,lane,length;catalog::Model type;};
    for(auto barge:{Ferry{-86,19,14.26f,catalog::Cutter},Ferry{-64,-11,18.36f,catalog::Steamer},
                    Ferry{21,-11,14.83f,catalog::Cutter},Ferry{110,-14,19.02f,catalog::Steamer},
                    Ferry{141,21,13.44f,catalog::Cutter}}){
        float u=barge.u;
        V a=p(u,pearl(u)+barge.lane,0),side=(p(u+5,pearl(u+5))-p(u-5,pearl(u-5))).unit();
        if(barge.lane>0)side=-side;
        auto start=m.verts.size();
        float len=barge.length;
        bool ferry=barge.type==catalog::Steamer;
        V extent=ferry?V{len*.206f,len*.224f,len}:V{len*.241f,len*.292f,len};
        catalog::place(m,barge.type,a.up(ferry?-.72f:-.55f),side,extent,white);
        m.floating(start,a*cityScale,side,.49f*len*cityScale);
    }
    m.batch();
}
#include "estuary.inl"
#include "pearl_walk.inl"
inline void create(Mesh& m,const World& land){
    Rng g(7035);
    size_t first=m.verts.size(),firstLight=m.wicks.size();
    m.batch();
    V tv=p(-78,438,2.8f),a=p(27,646,2.7f),b=p(113,632,2.34f),c=p(-23,555,2.46f);
    m.batch(PearlTower);lanternTower(m,tv);
    m.batch(ShanghaiTower);twisting(m,a);
    m.batch(FinancialCentre);financial(m,b);
    m.batch(Jinmao);pagodaTower(m,c);
    m.batch(Downtown);
    for(auto x:{tv,a,b,c}){
        streets::reserve(x,f,66,66);
        // The riverside corner of the tower lot extends over the embankment.
        // Keep the finished pavement at the same height but close its apron
        // all the way down to the rendered channel.
        float apron=dist(x,tv)<1?5.33f:0.f;
        m.localBox(x.up(-apron*.5f),f,{61.f,3.52f+apron,59.1f},sandstone);
        m.localBox(x.up(2.69f),f,{53.842f,2.538f,49.f},navy);
    }
    m.batch(Downtown);
    for(int j=0;j<21;j++){
        float d=421+j*44.12f;
        for(int k=-14;k<=14;k++){
            float u=k*40.41f+g.r(-7.51f,7.35f);
            float r=d+g.r(-5.7f,5.8f);
            V q=p(u,r);
            float ang=atan2f(fabsf(u),r)/Rad;
            if(ang>g.r(18,27)||r<pearl(u)+82.46f)continue;
            float h0=land.height(q*cityScale)/cityScale;
            if(h0<1||h0>26||g.coin(.116f))continue;
            if(min(min(dist(q,a),dist(q,b)),min(dist(q,c),dist(q,tv)))<52)continue;
            float h=g.r(18,102)*(1.1f+.24f*sinf(j*.81f))*mix(1.f,.324f,smooth(9,25,ang));
            if(j<3)h*=.38f;
            if(j>4&&g.coin(.27f))h*=1.65f;
            int style=g.i(0,4);
            float depth=g.r(17,29),width=g.r(16,28);
            V face=dir(City+g.r(-16,16));
            float low=h0,high=h0;
            for(float i:{-.51f,.51f})for(float k:{-.51f,.51f}){
                V v=(q+face*(depth*i)+face.right()*(width*k))*cityScale;
                float z=land.height(v)/cityScale;
                low=min(low,z);high=max(high,z);
            }
            if(low<.17f||high-low>5.34f||high>14.5f)continue;
            streets::reserve(q,face,width,depth);
            size_t tower=m.verts.size();
            V at=q.top(low/.916f-1);
            office(m,g,at,face,width,depth,h,g.i(0,1)?style:(style+2)%5);
            streets::terrace(m,tower,at,width,depth);
        }
        m.batch(Downtown);
    }
    embankment(m,land);
    for(size_t i=first;i<m.verts.size();i++){
        auto& v=m.verts[i].pos;
        v=V{v.x*cityScale,v.y*cityScale*.916f,v.z*cityScale};
    }
    for(size_t i=firstLight;i<m.wicks.size();i++){
        auto& lamp=m.wicks[i];
        lamp.p=lamp.p*V{cityScale,cityScale*.916f,cityScale};
        lamp.radius*=cityScale;
    }
    streets::add(m,land);
    pearlwalk::build(m,land);
    m.report("Shanghai");
}
}
