// Local axes run across the withers, upward and towards the muzzle.
// All the tack shares the shape and the random scale of its particular animal.
namespace caravan {
inline V closest(const Mesh& m,size_t first,size_t end,V want){
    V nearP=m.verts[first].pos;
    float error=(nearP-want).len();
    for(size_t i=first+1;i<end;i++){
        V p=m.verts[i].pos;
        float e=(p-want).len();
        if(e<error){nearP=p;error=e;}
    }
    return nearP;
}
inline V mount(V p){
    // The legs straddle the seat. Spread the hem but preserve the sole,
    // fold the elbows and let the rider lean very slightly into the reins.
    float u=fabsf(p.x), k=p.x<0?-1.f:1.f;
    float low=smooth(1.031f,.469f,p.y);
    float calf=smooth(.461f,.291f,p.y);
    float cuff=smooth(.239f,.302f,u)*smooth(1.362f,1.095f,p.y)*smooth(.769f,.924f,p.y);
    float angle=-1.202f*cuff;
    float y=1.169f+(p.y-1.169f)*cosf(angle)-(p.z+.052f)*sinf(angle);
    float z=-.052f+(p.y-1.169f)*sinf(angle)+(p.z+.052f)*cosf(angle);
    float knee=smooth(.04f,.271f,u);
    float x=mix(u,mix(u*1.997f,.525f+u-.181f,calf),low);
    y+=1.423f-.049f*low*knee+.127f*(1-knee)*low*(1-calf);
    x-=.086f*cuff*smooth(1.202f,.91f,p.y);
    z+=.148f*low+.123f*low*knee-.121f*calf+.073f*(p.y-.998f);
    return {k*x,y,z-.447f};
}
inline void traveler(Mesh& m,V a,V n,float s,V cheek[2],bool leader){
    auto& human=catalog::items[catalog::Herdsman];
    float unit=1.89f/human.dimensions.y;
    V cross=n.right();
    auto basis=[&](V q){return cross*q.x+Y*q.y+n*q.z;};
    auto loc=[&](V q){return a+basis(q)*s;};
    V tint=leader?rgb(0xffebbe):rgb(0xb9dafa);
    u32 first=u32(m.verts.size());
    V fingers[2]{};
    float best[2]={1,1};
    for(auto& v:human.points){
        V q=v.pos*unit;
        V pt=loc(mount(q));
        // Inverse-transpose of the local deformation, by oriented tangents.
        V t=(fabsf(v.n.y)>.83f?X:Y).cross(v.n).unit(),b=v.n.cross(t);
        auto diff=[&](V d){return mount(q+d*.004f)-mount(q-d*.004f);};
        V normal=diff(t).cross(diff(b)).unit();
        if(normal.dot(normal)<.2f)normal=v.n;
        float code=(128+roundf(31*sat(q.y/1.89f)))/255.f;
        m.vert(pt,basis(normal),Mat(tint,253,1,code),v.uv,.79f+.21f*smooth(.473f,1.097f,q.y));
        int side=q.x>0;
        float d=(q-V{side?.337f:-.337f,.918f,.076f}).len();
        if(d<best[side]){best[side]=d;fingers[side]=pt;}
    }
    for(u32 k:human.indices)m.indices.push_back(k+first);
    for(int i=0;i<2;i++){
        float k=i?1.f:-1.f;
        V guide=loc({k*.179f,2.401f,.289f});
        m.cable(fingers[i],guide,.073f*s,.014f*s,rope,6,5);
        m.cable(guide,cheek[i],.114f*s,.014f*s,rope,9,5);
        V stirrup=loc({k*.524f,1.438f,-.348f});
        m.ring(stirrup,cross,.117f*s,.017f*s,Mat(0xb0783e,Brass),12,4);
        m.tube(stirrup.up(.106f*s),loc({k*.399f,1.932f,-.416f}),.032f*s,rope,5);
    }
}

inline V camel(Mesh& m,const World& w,Rng& g,V a,V n,float s,int j,V& back){
    V side=n.right();
    auto at=[&](float x,float y,float z){return a+(side*x+Y*y+n*z)*s;};
    bool rider=j==0||j==6;
    size_t first=m.verts.size();
    float variant=g.r();
    V tint=mix(rgb(0xc38c61),rgb(0xffe5bf),variant);
    catalog::place(m,catalog::Bactrian,a,n,V{.923f,2.56f,3.27f}*s,tint,1.11f);
    size_t end=m.verts.size();
    // Fixed snapshots of different points on the pacing gait. Adapt the hoof
    // itself to the slope, letting the ankle meet the untilted upper leg.
    for(size_t i=first;i<end;i++){
        auto& v=m.verts[i];
        V q=(v.pos-a)/s;
        float u=q.dot(n),across=q.dot(side);
        float leg=smooth(1.054f,.051f,q.y);
        float shift=across>0?1.f:-1.f;
        float stride=.239f*sinf(2.701f*j+1.17f+(u<-.45f?.614f:0));
        v.pos+=n*(s*leg*shift*stride);
        v.pos.y+=(w.height(v.pos)-a.y-.047f)*smooth(1.31f,.13f,q.y);
    }
    for(float k:{1.f,-1.f})for(float l:{1.f,-1.f}){
        V sum{};float count=0;
        for(size_t i=first;i<end;i++){
            V p=m.verts[i].pos;
            if(p.y-w.height(p)<.048f&&k*(p-a).dot(side)>0&&((p-a).dot(n)+.45f*s)*l>0){
                sum+=p;count++;
            }
        }
        if(count<2)throw std::runtime_error("Missing foot contact");
        feet.push_back({sum/count,n,s});
    }
    // Halter passing under the chin and around the bridge of the nose.
    V cheek[2];
    Mat cord(0x652a12),bright(0xc88c43,Brass),strip(0x9c2c15,Braid,.36f,.68f);
    V top=at(0,2.295f,1.491f),chin=at(0,2.064f,1.494f),poll=at(0,2.462f,1.106f);
    Mat rug(g.coin()?0xb54428:0x245f62,Felt,.673f,.886f);
    bool roll=g.coin();
    for(int i=0;i<2;i++){
        float k=i?1.f:-1.f;
        V ring=at(k*.106f,2.178f,1.502f);
        V b=at(k*.178f,2.343f,1.153f);
        V upper=at(k*.09f,2.262f,1.49f),lower=at(k*.086f,2.088f,1.498f);
        for(auto [from,to]:{std::pair{top,upper},{upper,ring},{ring,lower},{lower,chin},{ring,b},{b,poll}})
            m.tube(from,to,.018f*s,cord,5,false);
        size_t hoop=m.verts.size();
        m.ring(ring,side,.032f*s,.011f*s,bright,8,4);
        cheek[i]=closest(m,hoop,m.verts.size(),ring-n*(.032f*s)+Y*(.016f*s));
        V strap=at(k*.235f,1.995f,.738f);
        m.tube(strap,at(k*.162f,1.814f,.961f),.023f*s,strip,5,false);
        m.tube(strap,at(k*.149f,2.121f,.605f),.023f*s,strip,5,false);
        m.tube(at(k*.162f,1.814f,.961f),at(0,1.692f,.994f),.023f*s,strip,5,false);
        // Woven seat cloth draped over the ribs, binding tape and tassels.
        constexpr float levels[][2]={{.071f,2.252f},{.213f,2.156f},{.344f,1.994f},{.447f,1.797f},{.484f,1.557f},{.46f,1.157f},{.451f,1.046f}};
        auto cloth=[&](int row,int col){
            float u=col*.125f;
            float x=levels[row][0]-(u-.5f)*(u-.5f)*.239f;
            return at(k*x,levels[row][1]+.042f*cosf(u*Tau),mix(-1.03f,.158f,u));
        };
        for(int l=0;l<6;l++)for(int z=0;z<8;z++){
            V q=cloth(l,z),u=cloth(l,z+1),v=cloth(l+1,z+1),t=cloth(l+1,z);
            V normal=(u-q).cross(t-q).unit()*k;
            bool border=l==5||z==0||z==7;
            float ya=border?0:l*.334f;
            m.face(q,u,v,t,normal,border?strip:rug,{z*.627f,ya},{(z+1)*.627f,ya+(border?1.f:.334f)});
            if(l==5){
                m.cone(t,t.up(-s*(z%2?.078f:.102f)),.009f*s,.024f*s,z%2?rug:Mat(0xc89544),4,false);
            }
        }
        if(!rider){
            field::put(m,field::Pannier,at(k*.489f,1.117f,-.438f),side*k,
                       V{.847f,.637f,.286f}*s,mix(rgb(0xc99d73),white,variant));
            V parcel=at(k*.477f,1.692f,-.433f);
            if(roll||i!=j%2)
                field::put(m,field::KitRoll,parcel,side*k,V{1.012f,.318f,.344f}*s,roll?rgb(0xffdda9):rgb(0xa5c7cf));
            for(float u:{-.717f,-.145f}){
                V v=at(k*.565f,1.726f,u);
                m.tube(v,at(k*.184f,2.124f,u),.027f*s,rope,5,false);
                m.tube(v,at(k*.614f,1.315f,u),.02f*s,rope,5,false);
            }
        }
    }
    V bell=at(0,1.672f,.995f);
    m.cone(bell,bell.up(-.15f*s),.038f*s,.082f*s,bright,9);
    m.orb(bell.up(-.154f*s),.037f*s,cord,8,4);
    m.ball(at(0,2.185f,-.453f),V{.336f,.104f,.363f}*s,rug,14,7,n);
    if(rider)traveler(m,a,n,s,cheek,j==0);
    else if(j%2==0)
        field::put(m,field::KitRoll,at(0,2.226f,-.465f),n,V{.994f,.281f,.317f}*s,rgb(0xf5d7b1));
    back=closest(m,first,end,at(-.304f,1.798f,-1.092f));
    m.tube(back,at(-.44f,1.76f,-.819f),.029f*s,cord,6);
    return closest(m,first,end,at(-.079f,2.152f,1.521f));
}
} // namespace caravan
