// Moon Spring Pavilion. See tools/gallery.mjs for the frame generator.
// Widths are scaled along the run. Columns retain circular sections.
namespace yuequan {
struct Member {int type;V center,size;};
struct Storey {float half,top;vector<Member> row;};
inline Storey levels[3];
inline void load(const std::filesystem::path& path){
    std::ifstream fd(path/L"timber.src");
    for(auto& k:levels){
        int n=0;fd>>k.half>>k.top>>n;
        if(!fd||n<10||n>100)throw std::runtime_error("Invalid gallery blueprint");
        k.row.resize(n);
        for(auto& a:k.row){
            auto& c=a.center;auto& d=a.size;
            fd>>a.type>>c.x>>c.y>>c.z>>d.x>>d.y>>d.z;
            if(!fd||a.type<0||a.type>5)throw std::runtime_error("Invalid gallery timber");
        }
    }
}
constexpr float tangent=.41421356237f,cosine=.92387953251f;
constexpr float angle=Oasis+180+4.817f;
const Mat adobe(0xc78e5f,Limewash,1.62f),soffit(0x68402b,Purlin,2.177f),
          frame(0x7f4226,OldTimber,.81f),oil(0x421f14,OldTimber,.606f),
          clay(0xb99368,RoofTile,1.673f,.863f),rim(0xb1906d,Carved,.827f),
          verdigris(0x52665a,Pewter),sunwash(0xc78944,OldTimber,.79f);
inline V axis(int k){return dir(angle+22.5f+45*k);}
inline void band(Mesh& m,V c,float radius,float bottom,float top,Mat mat,float lean=0){
    m.cone(c.up(bottom),c.up(top),(radius+lean)/cosine,radius/cosine,mat,8,true,angle*Rad,true);
}
inline void tiles(Mesh& m,V c,float base,float broad,float neck,float height,bool crown){
    float out=crown?1.f:.807f;
    for(int j=0;j<8;j++){
        V a=axis(j),along=a.right();
        // Each sector ends precisely on the two adjacent hip lines.
        auto pt=[&](float u,float t){
            float bend=powf(fabsf(u),3.46f);
            float spread=mix(broad,neck,t);
            float rise=height*(crown?(.266f*t+.734f*powf(max(0.f,t),2.318f)):(.421f*t+.579f*t*t));
            float up=out*bend*sq(1-t)+.089f*u*u*(1-t);
            return c+(a+along*(u*tangent))*spread+Y*(base+rise+up);
        };
        constexpr int width=16;
        int steps=crown?10:6;
        for(int i=0;i<=width;i++){
            float u=2.f*i/width-1;
            for(int k=0;k<=steps;k++){
                float t=float(k)/steps;
                V x=pt(u+.004f,t)-pt(u-.004f,t);
                V y=pt(u,t+.004f)-pt(u,t-.004f);
                V n=x.cross(y).unit();if(n.y<0)n=-n;
                V2 uv={u*mix(broad,neck,t)*tangent*.53f,t*(broad-neck)*.532f};
                u32 h=m.vert(pt(u,t),n,clay,uv,.956f);
                if(i&&k)m.id4(h-steps-2,h-1,h,h-steps-1);
            }
        }
        for(int i=0;i<width;i++){
            float u=2.f*i/width-1,v=2.f*(i+1)/width-1;
            V p=pt(u,0),q=pt(v,0),s=pt(u,.417f),t=pt(v,.417f);
            m.quad(p,p.up(-.171f),q.up(-.171f),q,rim,a);
            m.quad(p.up(-.169f),s.up(-.169f),t.up(-.169f),q.up(-.169f),soffit,-Y);
            m.plank(p.up(-.166f),q.up(-.166f),.109f,.148f,oil);
            if(a.dot(f)>.662f)continue;
            float center=(u+v)*.5f;
            V start=pt(center,0);
            V tail=pt(center,.503f);
            m.tube(start.up(-.207f)+a*.049f,tail.up(-.291f),.087f,frame,6);
            // Curved barrel caps project past the lower edge, leaving
            // narrow gaps over the rafter ends.
            for(float h:{u,center}){
                V b=pt(h,0),e=pt(h,.323f);
                m.tube(b+a*.116f,e,.073f,rim,6);
                m.tube(b+a*.079f,b+a*.136f,.09f,sunwash,6);
            }
        }
        V lip=pt(-1,0);
        V edge=(a-along*tangent).unit();
        V nose=lip+edge*.41f+Y*.481f;
        m.cone(lip-Y*.146f,nose,.195f,.122f,rim,7);
        for(int k=0;k<steps;k++){
            V p=pt(-1,float(k)/steps),q=pt(-1,float(k+1)/steps);
            m.plank(p.up(.071f),q.up(.071f),.303f,.352f,rim);
            m.tube(p.up(.234f),q.up(.234f),.089f,clay,6,false);
        }
        if(a.dot(f)<.32f){
            V bob=lip.up(-.538f)-edge*.089f;
            m.tube(lip,bob,.022f,oil,4);
            m.cone(bob.up(-.174f),bob,.119f,.063f,verdigris,8);
            m.orb(bob.up(-.211f),.046f,verdigris,6,4);
        }
    }
}
inline void railing(Mesh& m,V c,float radius){
    float w=radius*tangent;
    for(int j=0;j<8;j++){
        V a=axis(j),across=a.right();
        V front=c+a*radius;
        auto q=[&](float x,float y){return front+across*x+Y*y;};
        for(auto k:{.225f,.904f,1.305f}){
            m.plank(q(-w,k),q(w,k),.175f,.149f,k>1?sunwash:frame);
        }
        for(int k=0;k<4;k++){
            float left=w*(k*.5f-1),half=.25f*w;
            V foot=q(left,0);
            m.localBox(foot.up(.708f),a,{.168f,1.489f,.178f},frame);
            m.orb(foot.up(1.483f),.137f,sunwash,7,4);
            if(a.dot(f)>.531f)continue;
            V b=q(left+half,.56f);
            m.localBox(b,a,{half*1.316f,.1f,.097f},sunwash*.881f);
            for(float dir:{-1.f,1.f}){
                m.localBox(b+across*(dir*half*.58f)+Y*(dir*.142f),a,{.091f,.391f,.091f},sunwash*.894f);
                m.localBox(b+across*(dir*half*.326f)-Y*(dir*.147f),a,{.091f,.358f,.091f},frame);
            }
        }
    }
}
// The outer gallery is open. Recess the luminous screen doors to a
// smaller concentric octagon, behind the actual columns and handrails.
inline void loft(Mesh& m,V c,int storey,float y,float column,float height){
    const auto& plan=levels[storey];
    float width=column*tangent,sx=width/plan.half,sy=height/plan.top;
    float inner=column-1.62f;
    band(m,c,inner,y-.429f,y+height+.808f,oil);
    for(int j=0;j<8;j++){
        V a=axis(j),across=a.right();
        V front=c+a*column+Y*y;
        for(auto& k:plan.row){
            V g=k.center;
            bool corner=fabsf(g.x)>plan.half-.071f;
            if(corner&&g.x>0)continue;
            // The two halves of the corner bracket share one heel.
            V q=front+across*(g.x*sx)+Y*(g.y*sy)+a*g.z;
            if(k.type==0){
                float radial=corner?.237f:.159f;
                m.cone(q-Y*(g.y*sy+.038f),q+Y*(g.y*sy+.029f),radial,radial*.841f,frame,9,false);
                m.cone(q-Y*(g.y*sy+.021f),q-Y*(g.y*sy-.377f),radial*1.73f,radial*1.243f,rim,8);
                m.pole(q-Y*(g.y*sy-.401f),.108f,radial*1.09f,oil,8,false);
                continue;
            }
            V size=k.size*V{(k.type==2?1.f:sx),sy,1};
            Mat tint=k.type==2?sunwash*.817f:k.type==3?frame:k.type==4?sunwash:oil;
            m.localBox(q,a,size,tint);
            if(k.type==2){
                V b=corner?(a-across*tangent).unit():a;
                float tip=corner?2.44f:1.564f;
                m.plank(q.up(.087f)-b*.14f,q+b*tip+Y*(corner?1.122f:.601f),
                    corner?.262f:.146f,corner?.326f:.181f,soffit);
            }
        }
        V face=c+a*(inner+.027f)+Y*y;
        float half=inner*tangent;
        float warm=.638f+.373f*sinf(j*4.916f+storey*1.961f);
        m.panel(face.up(height*.456f),across*(half*1.944f),-Y*(height*.794f),a,adobe*.689f);
        for(int i=-2;i<=2;i++){
            float x=i*half*.377f;
            V door=face+across*x+a*.038f;
            float amount=(.796f+.241f*cosf((3.134f*storey+7.631f*j+.984f*i)))*warm;
            Mat lattice=heritage::screen((j+storey)%3?0xffb36e:0xffc886,.851f*amount);
            m.panel(door.up(.438f*height),across*(.338f*half),-Y*(height*.487f),a,lattice);
            m.panel(door.up(.743f*height),across*(.335f*half),-Y*(height*.089f),a,lattice*.772f);
            m.localBox(door.up(height*.122f),a,{half*.352f,height*.191f,.106f},frame);
            m.localBox(door-across*(half*.186f)+Y*(height*.4f),a,{.104f,height*.813f,.123f},oil);
        }
        m.plank(front-across*width+Y*height,front+across*width+Y*height,.514f,.255f,frame);
        if(a.dot(f)<.21f){
            V lamp=front+a*.249f+Y*(height-1.715f);
            for(float side:{-1.f,1.f}){
                V hook=lamp+across*(width*.687f*side);
                m.pole(hook,.616f,.026f,oil,5);
                m.ball(hook,V{.174f,.326f,.174f},Mat(0xff8639,Lantern,1,.097f),9,6);
                m.pole(hook.up(-.441f),.176f,.053f,verdigris,6);
                m.warm(hook,1.533f,3.715f);
            }
            m.warm(front.up(height*.422f)-a*.234f,1.731f+warm*1.084f,5.817f);
        }
    }
}

inline void apron(Mesh& m,V c,float y,float size){
    band(m,c,size-1.091f,y-3.77f,y-.47f,adobe,.07f);
    band(m,c,size-.881f,y-1.689f,y-1.505f,frame);
    band(m,c,size-.471f,y-.927f,y-.721f,soffit,.02f);
    for(int j=0;j<8;j++){
        V a=axis(j),along=a.right();
        V at=c+a*(size-.972f)+Y*(y-1.317f);
        for(int k=-2;k<=2;k++){
            V foot=at+along*(size*tangent*.341f*k);
            m.localBox(foot,a,{.191f,1.687f,.321f},frame);
            m.plank(foot.up(-.221f),foot+a*.787f+Y*.664f,.208f,.191f,oil);
        }
    }
    band(m,c,size,y-.716f,y-.126f,frame,.046f);
    band(m,c,size+.076f,y-.142f,y,rim);
    railing(m,c.up(y-.016f),size-.089f);
}
inline void pavilion(Mesh& m,V c){
    m.batch();
    band(m,c,10.28f,-1.961f,.557f,stone,1.013f);
    band(m,c,10.32f,.553f,.828f,rim);
    loft(m,c,0,.813f,8.39f,6.75f);
    tiles(m,c,7.326f,11.407f,6.511f,2.425f,false);
    apron(m,c,10.667f,9.564f);
    loft(m,c,1,10.658f,7.59f,6.472f);
    tiles(m,c,16.84f,10.523f,5.724f,2.217f,false);
    apron(m,c,20.083f,8.228f);
    loft(m,c,2,20.056f,6.17f,5.764f);
    tiles(m,c,25.614f,9.256f,5.341f,2.026f,false);
    band(m,c,6.194f,25.7f,29.357f,adobe);
    band(m,c,6.38f,27.23f,27.64f,frame);
    band(m,c,6.67f,28.303f,28.89f,soffit);
    for(int j=0;j<8;j++){
        V a=axis(j),along=a.right();
        for(int k=-2;k<=2;k++){
            V support=c+a*6.2f+along*(1.189f*k);
            m.localBox(support.up(27.7f),a,{.243f,2.543f,.51f},frame);
            m.plank(support.up(28.027f),support+a*1.54f+Y*(28.76f+.187f*abs(k)),.196f,.216f,frame);
        }
    }
    tiles(m,c,28.816f,8.336f,.24f,6.616f,true);
    Mat venerable(0xd5ac64,Pewter);
    m.cone(c.up(34.87f),c.up(36.174f),.762f,.378f,rim,13);
    m.cone(c.up(35.737f),c.up(37.924f),.377f,.179f,venerable,13);
    for(float y:{35.917f,36.169f,36.46f})m.ring(c.up(y),Y,.456f,.097f,rim,16,6);
    m.ball(c.up(37.096f),V{.461f,.706f,.461f},venerable,15,9);
    m.orb(c.up(37.918f),.244f,Mat(0xda9954,Gilt),10,7);
    m.batch();
}
}

