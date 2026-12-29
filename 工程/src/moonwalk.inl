// A continuous tiled walk shelters the shore. All dimensions in the
// crescent's local frame: d increases inland, u along the bank.
namespace moonwalk {
using namespace yuequan;
inline void paperLight(Mesh& m,V hook,float gap,float w,float energy,bool shade=false){
    V mid=hook.up(-gap);
    m.tube(hook,mid,.056f*w,oil,5);
    m.ball(mid,V{w,1.298f*w,w},Mat(shade?0xffb84e:0xff7939,Lantern,1,energy*.187f),12,8);
    for(float h:{-1.212f,1.12f})m.pole(mid.up(w*h-.111f*w),w*.167f,w*.551f,frame,9);
    m.pole(mid.up(-2.063f*w),.821f*w,.126f*w,red,5,false);
    m.warm(mid,1.139f*energy,1.81f+5.27f*w);
}
inline void canopy(Mesh& m,V c,V forward,float w,float depth,float rise,bool gable){
    V b=forward.right();
    float extension=min(depth*.423f,w*.316f);
    auto roof=[&](float x,float k,float front){
        float t=1-k;
        float width=w*.5f-extension*(gable?.577f:.94f)*k;
        float lift=rise*.317f*powf(fabsf(x),4.49f)*t*t;
        float crown=rise*(.607f*k+.393f*k*k);
        return c+forward*(front*(depth*.5f*t+lift*.341f))+b*(width*x)+Y*(crown+lift);
    };
    int runs=std::clamp(int(w*.72f),12,25);
    for(float front:{-1.f,1.f}){
        for(int i=0;i<runs;i++){
            float x=i*2.f/runs-1,y=(i+1)*2.f/runs-1;
            V a=roof(x,0,front),d=roof(y,0,front);
            m.plank(a.up(-.136f),d.up(-.136f),.174f,.282f,soffit);
            m.tube(a,d,.109f,rim,7,false);
            for(int k=0;k<5;k++){
                V p1=roof(x,k*.2f,front),p2=roof(y,k*.2f,front);
                V p3=roof(y,(k+1)*.2f,front),p4=roof(x,(k+1)*.2f,front);
                V n=(p2-p1).cross(p4-p1).unit();if(n.y<0)n=-n;
                m.face(p1,p2,p3,p4,n,clay*.803f,{x*w*.268f,k*.361f},{y*w*.268f,(k+1)*.361f});
                if(k<3)m.quad(p1.up(-.22f),p2.up(-.22f),p3.up(-.22f),p4.up(-.22f),soffit,-n);
            }
            if(front>0||gable){
                for(int h=0;h<5;h++){
                    float s=mix(x,y,(h+.5f)*.2f);
                    V a=roof(s,0,front);
                    m.tube(a+forward*(front*.077f),roof(s,.192f,front),.081f,rim,5,false);
                    m.tube(a.up(-.287f),roof(s,.349f,front).up(-.317f),.094f,frame,6,false);
                }
            }
        }
    }
    for(float x:{-1.f,1.f}){
        for(int k=0;k<5;k++){
            V a=roof(x,k*.2f,1),d=roof(x,k*.2f,-1);
            V g=roof(x,(k+1)*.2f,1),t=roof(x,(k+1)*.2f,-1);
            if(k==4)m.tri(a,d,t,clay,b*x);
            else m.quad(a,d,t,g,clay,(b*x+Y*.53f).unit());
            m.plank(a.up(.14f),g.up(.14f),.273f,.318f,rim);
            m.plank(d.up(.14f),t.up(.14f),.273f,.318f,rim);
        }
        V top=roof(x,1,1);
        m.tube(top,top.up(.51f)+b*(x*.186f),.213f,rim,7);
        m.cone(top.up(.462f)+b*(x*.176f),top.up(.991f)+b*(x*.414f),.217f,.039f,rim,7);
    }
    m.plank(roof(-1,1,1).up(.131f),roof(1,1,1).up(.131f),.372f,.415f,rim);
}
inline void arcade(Mesh& m,float from,float to,float y,int count){
    V center=p(274.274f,(from+to)*.5f,y);
    float w=to-from,span=w/count;
    m.localBox(center.up(.146f),f,{w,.341f,4.594f},adobe);
    canopy(m,center.up(4.164f),-f,w+1.253f,6.363f,1.992f,false);
    for(float edge:{1.f,-1.f}){
        V start=p(274.274f+edge*2.04f,from,y);
        for(float h:{.522f,1.38f,3.62f,4.115f}){
            float rise=h<2?.157f:.317f;
            m.plank(start.up(h),start.up(h)+r*w,.293f,rise,h<2?frame:oil);
        }
        for(int i=0;i<=count;i++){
            V support=start+r*(i*span);
            m.cone(support,support.up(4.347f),.186f,.151f,frame,9,false);
            m.pole(support,.583f,.298f,stone,8);
            m.localBox(support.up(3.93f),f,{.902f,.283f,.413f},sunwash);
            m.plank(support-f*.857f+Y*4.015f,support+f*1.14f+Y*4.015f,.251f,.237f,frame);
            if(i==count)continue;
            V q=support+r*(span*.5f);
            m.localBox(q.up(.731f),f,{span-.079f,.862f,.13f},frame*.733f);
            for(int j=0;j<5;j++)m.localBox(q.up(1.189f)+r*((j-2)*span*.177f),f,{.091f,.473f,.087f},sunwash);
            if(edge<0){
                float glow=.868f+.142f*sinf(from+i*7.813f);
                m.localBox(q.up(3.653f)-f*.307f,f,{.121f,.172f,.617f},soffit);
                paperLight(m,q.up(3.679f)-f*.58f,.749f,.308f,glow,i%3==0);
            }else if(i%3==1){
                // A distant lattice is partly visible between the pillars.
                m.panel(q.up(2.151f)+f*.063f,r*(span-.316f),-Y*2.653f,-f,heritage::screen(0xffb55c,.269f));
            }
        }
    }
}
inline void gate(Mesh& m,float y){
    V a=p(274.691f,-1,y);
    m.localBox(a.up(.13f),f,{9.67f,.295f,7.989f},rim);
    for(float k:{-1.f,1.f}){
        V jamb=a+r*(k*3.226f);
        m.localBox(jamb.up(2.641f),f,{2.666f,5.32f,5.711f},adobe);
        m.localBox(jamb.up(.587f),f,{2.824f,.971f,5.867f},stone);
        m.panel(jamb.up(2.487f)-f*2.869f,r*1.414f,-Y*2.359f,-f,heritage::screen(0xffac56,.641f));
        for(float t:{-1.f,1.f}){
            for(float u:{1.997f,4.432f}){
                V base=a+r*(k*u)+f*(t*3.079f);
                m.pole(base,5.918f,.217f,red,11);
                m.cone(base,base.up(.663f),.391f,.289f,stone,9);
                m.localBox(base.up(4.947f),f,{.486f,.383f,.558f},frame);
                m.localBox(base.up(5.324f),f,{1.124f,.39f,.273f},sunwash);
                m.localBox(base.up(5.627f),f,{.191f,.264f,1.983f},soffit);
            }
        }
        V door=a.up(2.021f)+r*(k*.912f)-f*2.41f;
        m.localBox(door,f,{1.803f,3.716f,.244f},frame);
        m.panel(door-f*.156f,r*1.46f,-Y*3.257f,-f,red);
        for(int j=0;j<4;j++){
            for(int n=0;n<3;n++)m.orb(door+r*((n-1)*.46f)+Y*((j-1.5f)*.858f)-f*.183f,
                .081f,Mat(0xe9ab5d,Pewter),6,4);
        }
        m.tube(a+r*(.294f*k)-f*2.508f+Y*2.123f,a+r*(.294f*k)-f*2.782f+Y*2.123f,.122f,verdigris,8);
        m.ring(a+r*(.294f*k)-f*2.723f+Y*1.969f,f,.179f,.04f,Mat(0xd49447,Pewter),11,5);
        V left=a+r*(k*3.176f)-f*4.037f;
        m.localBox(left.up(5.016f)+f*.527f,f,{.174f,.183f,1.194f},soffit);
        paperLight(m,left.up(5.014f),1.071f,.423f,1.173f);
    }
    m.localBox(a.up(4.692f),f,{9.244f,1.871f,6.458f},oil);
    m.localBox(a.up(5.479f),f,{9.636f,.299f,6.776f},frame);
    for(int j=-4;j<=4;++j){
        V position=a+r*(j*1.087f)-f*3.212f+Y*5.797f;
        m.localBox(position,f,{.317f,.326f,1.396f},sunwash);
    }
    m.localBox(a.up(4.53f)-f*3.476f,f,{4.446f,1.524f,.567f},oil);
    m.sign(a.up(4.514f)-f*3.783f,-f,4.218f,1.316f,29,.836f);
    canopy(m,a.up(5.87f),-f,12.551f,9.667f,3.416f,true);
}

inline void footpath(Mesh& m,const World& w){
    const Mat step(0xb6a088,Slate,2.947f),edge(0xceab79,Quay),aged(0x8b6549,Quay);
    auto landing=[&](float at,float y,float depth,float width){
        float base=min(-1.998f,w.height(p(at,-1))-3);
        m.localBox(p(at,-1,(y+base)*.5f-.116f),f,{width,y-base-.111f,depth},aged);
        m.localBox(p(at,-1,y-.129f),f,{width+.256f,.258f,depth+.079f},step);
    };
    auto rise=[&](float d0,float d1,float low,float high,float half,int steps){
        float td=(d1-d0)/steps,h=(high-low)/steps;
        for(int i=0;i<steps;i++){
            V a=p(d0+(i+.5f)*td,-1,low+(i+1)*h);
            for(int j=-1;j<=1;j++){
                V q=a+r*(j*(half*2/3.f));
                m.localBox(q.up(-.167f),f,{half*(2/3.f)-.002f,.334f,td+.009f},step*(.946f+.047f*cosf(j*3.62f+5.99f*i)));
                m.localBox(q.up(-.041f)-f*(td*.5f),f,{half*(2/3.f)-.017f,.083f,.084f},edge);
            }
        }
        V a=p(d0,-1,low),b=p(d1,-1,high);
        float emb=min(-1.74f,low-2.11f);
        for(float k:{-1.f,1.f}){
            V s=a+r*((half-.071f)*k),t=b+r*((half-.071f)*k);
            m.quad(s,t,t.top(emb),s.top(emb),aged,r*k);
            for(float h:{.103f,.721f,1.27f})
                m.plank(s.up(h),t.up(h),h<.2f?.486f:.214f,h<.2f?.497f:.145f,h<.2f?aged:edge);
            int count=steps/4;
            for(int i=0;i<=count;++i){
                V here=mix(s,t,i/float(count));
                m.localBox(here.up(.757f),f,{.308f,1.577f,.308f},edge);
                m.localBox(here.up(1.565f),f,{.406f,.176f,.406f},step);
                m.orb(here.up(1.764f),.198f,step,9,7);
                if(i<count){
                    for(int j=1;j<4;j++){
                        V q=mix(s,t,(i+.25f*j)/count);
                        m.localBox(q.up(.769f),f,{.122f,1.011f,.141f},aged);
                    }
                }
            }
            // Quay lanterns stand on their own stone pedestals.
            for(V q:{s,t}){
                V base=q+r*(.719f*k);
                float top=base.y+1.84f;
                V seat=w.on(base).up(-1.818f);
                m.localBox(mix(seat,base.up(.374f),.5f),f,{1.23f,base.y+.374f-seat.y,1.156f},aged);
                m.localBox(base.up(.452f),f,{1.354f,.249f,1.267f},step);
                m.localBox(base.up(.937f),f,{.741f,.956f,.791f},edge);
                m.localBox(base.up(1.369f),f,{1.073f,.164f,1.047f},frame);
                m.localBox(base.top(top),f,{.772f,.883f,.77f},heritage::screen(0xffbb5c,1.67f));
                for(float u:{-.388f,.388f})for(float v:{-.391f,.391f})
                    m.pole(base.up(1.361f)+r*u+f*v,1.093f,.043f,oil,5);
                m.cone(base.up(2.258f),base.up(2.738f),.976f,.161f,soffit,4,true,(Oasis+45)*Rad);
                m.orb(base.up(2.838f),.143f,stone,7,5);
                m.warm(base.top(top),2.484f,4.937f);
            }
        }
        m.quad(a-r*half-Y*.21f,b-r*half-Y*.21f,b+r*half-Y*.21f,a+r*half-Y*.21f,aged,Y);
    };
    rise(252.638f,257.938f,.698f,4.218f,2.827f,18);
    landing(259.423f,4.218f,3.136f,8.612f);
    rise(260.944f,270.986f,4.218f,8.761f,3.157f,24);
    landing(251.52f,.698f,2.463f,8.14f);
}
}

