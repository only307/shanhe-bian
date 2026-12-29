// Local building dimensions in metres. The two tiled slopes stop at the
// INSIDE of a raised end wall. Only a flush gable has an overhanging verge.
namespace canalroof {
enum Profile { Flush, Stair, Three, Lotus };
inline void oculus(Mesh& m,V c,V outer,float r,Rng& g){
    V side=outer.right();
    Mat trim=mix(rgb(0x413831),rgb(0x686051),g.r());
    trim.id=Carved;
    bool open=g.coin(.43f);
    Mat screen=open?Mat(0xffc279,Lattice,1,.217f):Mat(0x272021);
    for(int j=0;j<12;j++){
        auto ray=[&](int k){float a=k*(Tau/12);return Y*cosf(a)+side*sinf(a);};
        V a=c+ray(j)*r,b=c+ray(j+1)*r;
        m.quad(a,b,c+ray(j+1)*(r+.092f),c+ray(j)*(r+.092f),trim,outer);
        m.tri(c,a,b,screen,outer);
    }
    for(float s:{-.58f,0.f,.58f}){
        V a=c+outer*.036f+side*(s*r);
        float w=r*sqrtf(1-s*s);
        m.localBox(a,outer,{.061f,w*2,.06f},timber);
    }
    m.localBox(c+outer*.03f,outer,{2*r,.061f,.069f},timber);
    if(open)m.warm(c+outer*.271f,.33f,2.41f);
}
inline void house(Mesh& m,V p,V f,float w,float d,float h,float peak,Mat wall,Mat dark,bool rich,Rng& g){
    V r=f.right(),q=p.up(h);
    float choose=g.r();
    Profile form=!rich&&choose<.58f?Flush:choose<.321f?Flush:choose<.633f?Stair:choose<.837f?Three:Lotus;
    bool close=p.xz().len()<286;
    float depth=.5f*d,run=depth+g.r(.514f,.752f);
    float span=.5f*w+(form==Flush?.254f:-.039f);
    float pitch=peak*g.r(.96f,1.215f);
    float curve=g.r(.056f,.135f);
    float bend=g.r(.026f,.101f);
    float over=form==Flush?g.r(.037f,.15f):0;
    Mat charcoal(0x333432,OldTimber,1.97f);
    float stone=g.r(.861f,1.127f);
    Mat ridgeTile(rgb(0x585955)*stone,Carved,1.26f);
    Mat verge(rgb(0x3c4142)*stone,RoofTile,1.16f);
    dark.k=g.r(.716f,.997f);
    dark.c=dark.c*mix(V{.92f,.918f,.942f},V{1.16f,1.12f,1.063f},g.r());
    auto plane=[&](float t){
        return pitch*((1-t)-curve*4*t*(1-t))-.027f*t;
    };
    auto wing=[&](float t,float x){
        return plane(t)+sq(sq(x))*(bend*sq(1-t)+over*sq(t));
    };
    int bays=close?8:4;
    int courses=close?6:4;
    for(int side:{-1,1}){
        V outward=f*float(side);
        auto tilePoint=[&](float x,float t){return q+outward*(run*t)+r*(x*span)+Y*wing(t,x);};
        for(int j=0;j<bays;j++){
            float a=2.f*j/bays-1.f,b=2.f*(j+1)/bays-1.f;
            for(int k=0;k<courses;k++){
                float t=k/float(courses),s=(k+1)/float(courses);
                V A=tilePoint(a,t),B=tilePoint(b,t),C=tilePoint(b,s),D=tilePoint(a,s);
                V n=(B-A).cross(D-A).unit();
                if(n.y<0)n=-n;
                float u=span*.672f,v=run*.726f;
                m.face(A,B,C,D,n,dark,{u*(1+a),t*v},{u*(1+b),s*v});
                if(form==Flush&&j+1==bays)m.quad(B,C,C.up(-.16f),B.up(-.16f),verge,r);
                if(form==Flush&&j==0)m.quad(A,D,D.up(-.16f),A.up(-.16f),verge,-r);
            }
            V a0=tilePoint(a,1),b0=tilePoint(b,1);
            m.quad(a0,b0,b0.up(-.154f),a0.up(-.154f),verge,outward);
            m.quad(a0.up(-.154f),b0.up(-.154f),tilePoint(b,.773f).up(-.154f),tilePoint(a,.773f).up(-.154f),charcoal,-Y);
        }
        m.plank(q+outward*(depth+.09f)-r*span,q+outward*(depth+.09f)+r*span,.225f,.187f,charcoal);
        if(close){
            int n=int(2*span/.382f);
            for(int k=0;k<n;k++){
                float x=2*((k+.56f)/n)-1;
                V a=tilePoint(x,depth/run).up(-.176f),b=tilePoint(x,.991f).up(-.141f);
                m.plank(a,b,.078f,.10f,timber);
            }
        }
    }
    // Capped ridge. The last pair of barrel tiles projects a little above
    // the centre, catching a fine highlight on the houses by the water.
    auto fin=[&](float t){return q+r*(t*span)+Y*(pitch+.087f+bend*sq(sq(t)));};
    for(int j=0;j<bays;j++){
        float a=j*2.f/bays-1,b=(j+1)*2.f/bays-1;
        V A=fin(a),B=fin(b);
        m.plank(A,B,.262f,.231f,ridgeTile);
        if(close)m.tube(A.up(.116f),B.up(.116f),.083f,verge,5,false);
    }
    for(float s:{-1.f,1.f}){
        V outward=r*s,center=q+outward*(.5f*w+.017f);
        float thick=form==Flush?.121f:.241f;
        float edge=form==Flush?.041f:.102f;
        V line=center+outward*edge;
        auto piece=[&](float a,float b,float y,float z){
            V A=line+f*a,B=line+f*b;
            V C=B.up(z),D=A.up(y);
            V t=outward*thick;
            if(b-a>.0001f){
                m.quad(A.up(-.036f),B.up(-.036f),C,D,wall,outward);
                m.quad(A.up(-.014f)-t,B.up(-.014f)-t,C-t,D-t,wall,-outward);
            }else if(fabsf(z-y)>.0001f){
                m.quad(C,C-t,D-t,D,wall,f*(z>y?-1.f:1.f));return;
            }
            if(form!=Flush){
                V F=D-t*.5f,G=C-t*.5f;
                m.plank(F,G,thick+.107f,.128f,ridgeTile,outward);
                if(close)m.plank(F.up(.089f),G.up(.089f),thick+.186f,.093f,verge,outward);
            }
        };
        if(form==Stair||form==Three){
            int count=form==Stair?5:3;
            float step=d/count,prev=0;
            float slope=form==Stair?.377f:.554f;
            for(int j=0;j<count;j++){
                float a=-depth+j*step,b=a+step;
                float ht=pitch+slope+.171f-(abs(j-count/2)*step/d)*pitch*1.604f;
                if(j)piece(a,a,prev,ht);
                piece(a,b,ht,ht);
                if(close)for(float u:{a+.102f,b-.102f}){
                    V c=line-outward*(thick*.5f)+f*u;
                    m.localBox(c.up(ht+.158f),f,{thick+.13f,.239f,.154f},ridgeTile);
                }
                prev=ht;
            }
        }else{
            int n=form==Lotus?18:2*courses;
            auto cap=[&](float x){
                float a=fabsf(x),t=depth*a/run;
                float leaf=1-smooth(.0f,.37f,a);
                return form==Lotus?plane(t)+.424f+.32f*leaf+.473f*sq(smooth(.632f,1,a)):wing(t,1)-.033f;
            };
            for(int j=0;j<n;j++){
                float a=j*2.f/n-1,b=(j+1)*2.f/n-1;
                piece(a*depth,b*depth,cap(a),cap(b));
            }
        }
        for(float u:{-1.f,1.f}){
            float ht=form==Stair?pitch*(1-.4f*1.604f)+.548f:
                     form==Three?pitch*(1-1.604f/3)+.725f:plane(depth/run)+(form==Lotus?.897f:over);
            V a=line+f*(u*depth);
            m.quad(a,a.up(ht),a.up(ht)-outward*thick,a-outward*thick,wall,f*u);
        }
        if(close&&form!=Flush){
            if(g.coin(.62f))oculus(m,line.up(.54f*pitch)+outward*.028f,outward,min(.465f,pitch*.246f),g);
            else{
                for(float z:{-.141f,0.f,.141f})
                    m.localBox(line.up(.58f*pitch)+f*z,outward,{.078f,.39f,.067f},charcoal);
            }
        }
    }
}
}
