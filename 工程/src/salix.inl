// Eight distinct down-curving branch systems from TreeForge's willow
// growth habit. Bake all branches and tips in fixed world space.
namespace salix {
struct Joint { V p;float radius;int parent,level; };
static_assert(sizeof(Joint)==24);
inline std::array<vector<Joint>,8> stems;
inline void load(const std::filesystem::path& folder){
    std::ifstream stream(folder/L"salix.src",std::ios::binary);
    for(auto& s:stems){
        u32 n=0;
        if(!stream.read((char*)&n,4)||n<20||n>8000)throw std::runtime_error("Missing willow skeletons");
        s.resize(n);
        if(!stream.read((char*)s.data(),n*sizeof(Joint)))throw std::runtime_error("Truncated willow");
        for(int j=0;j<int(n);j++)if(s[j].parent>=j||(j>0&&s[j].parent<0)||s[j].level<0||s[j].level>3)
            throw std::runtime_error("Unattached willow shoot");
    }
}
struct Bench {V root;float height;};
inline vector<Bench> queue;
inline bool staging=false;
// The canal is straight at this point in the build. Rasterize the finished
// street blocks at 10 cm spacing before bending the whole quarter together.
struct RoofMap{
    static constexpr int W=2140,H=2810;
    vector<float> top;
    V forward=dir(Jiang),side=forward.right();
    V project(V p)const{return {p.dot(side)*10+1070,p.y,p.dot(forward)*10-1260};}
    float height(V p)const{
        V q=project(p);
        int x=int(q.x+.5f),y=int(q.z+.5f);
        if(x<0||y<0||x>=W||y>=H)return 0;
        return top[y*W+x];
    }
    RoofMap(const Mesh& m,size_t first):top(W*H,0){
        for(size_t i=first;i<m.indices.size();i+=3){
            auto& v=m.verts[m.indices[i]];
            u32 kind=v.normKind>>24;
            if(kind==Halo||kind==RippleLight||kind==107||(kind>=60&&kind<=91)||kind==176)continue;
            V a=project(v.pos),b=project(m.verts[m.indices[i+1]].pos),c=project(m.verts[m.indices[i+2]].pos);
            float det=(b.x-a.x)*(c.z-a.z)-(b.z-a.z)*(c.x-a.x);
            if(fabsf(det)<.00001f)continue;
            int x0=max(0,int(min({a.x,b.x,c.x}))),x1=min(W-1,int(max({a.x,b.x,c.x})));
            int y0=max(0,int(min({a.z,b.z,c.z}))),y1=min(H-1,int(max({a.z,b.z,c.z})));
            for(int y=y0;y<=y1;y++)for(int x=x0;x<=x1;x++){
                float t=((x-a.x)*(c.z-a.z)-(y-a.z)*(c.x-a.x))/det;
                float u=((y-a.z)*(b.x-a.x)-(x-a.x)*(b.z-a.z))/det;
                if(t>=-.0001f&&u>=-.0001f&&t+u<=1.0001f){
                    float& h=top[y*W+x];
                    h=max(h,a.y+(b.y-a.y)*t+(c.y-a.y)*u);
                }
            }
        }
    }
    bool plant(V target,const vector<V>& prior,V& selected)const{
        float best=-1e3f;
        for(int j=-17;j<=17;j++)for(int i=-17;i<=17;i++){
            V q=target+forward*(j*.29f)+side*(i*.29f);
            float radius=(q-target).len();
            if(radius>5.08f||fabsf(height(q)-q.y)>.094f)continue;
            bool occupied=false;
            float nearest=9;
            for(auto p:prior){float dx=(p-q).len();nearest=min(dx,nearest);if(dx<4.28f)occupied=true;}
            if(occupied)continue;
            float price=radius+.437f*max(7.2f-nearest,0.f);
            for(int k=0;k<12;k++){
                V a=dir(30.f*k);
                if(fabsf(height(q+a*.486f)-q.y)>.094f){occupied=true;break;}
                price+=max(0.f,height(q+a*1.37f)-q.y)*.067f;
                price+=max(0.f,height(q+a*2.64f)-q.y)*.038f;
            }
            if(!occupied&&-price>best){selected=q;best=-price;}
        }
        return best>-900;
    }
    // A willow overhangs open water. Against an occupied bank, gently
    // redirect its lower growth before it reaches a lintel or roof plane.
    V prune(V root,V p,float gap)const{
        V ray=(p-root).top(0);float len=ray.len();
        if(len<.094f)return p;
        V d=ray/len;
        float limit=len;
        for(float t=.22f;t<len+.49f;t+=.142f){
            V q=root+d*t;
            float obstacle=max({height(q),height(q+d.right()*.176f),height(q-d.right()*.176f)});
            if(obstacle<root.y+.21f||obstacle<p.y-gap)continue;
            limit=max(.11f,t-.354f);break;
        }
        return p-d*max(0.f,len-limit);
    }
};
inline void grow(Mesh& m,V p,float h,const RoofMap* roofs=nullptr){
    if(staging){queue.push_back({p,h});return;}
    Rng g(hash(u32(fabsf(p.x*3623+p.z*6211))));
    const auto& plant=stems[g.i(0,7)];
    bool near=p.xz().len()<249;
    float yaw=g.r(0,360);
    V f=dir(yaw),r=f.right();
    float span=g.r(.312f,.449f)*h;
    V lean=dir(g.r(0,360))*g.r(.011f,.073f);
    V tint=mix(rgb(0x86a08b),rgb(0xe1cb93),g.r(.072f,.96f));
    vector<V> q;
    q.reserve(plant.size());
    for(auto node:plant){
        float y=node.p.y;
        float height=y*.91f+.086f;
        if(node.level==0)height-=.094f*smooth(.22f,0,y);
        q.push_back(p+Y*(h*height)+(r*node.p.x+f*node.p.z)*span+lean*(h*height));
    }
    int lastFork=0;
    for(auto node:plant)if(node.level==1&&plant[node.parent].level==0)lastFork=max(lastFork,node.parent);
    if(roofs)for(auto& v:q)v=roofs->prune(p,v,.541f);
    // Keep the supporting boughs continuous, even at the lowest fork.
    m.batch();
    for(size_t j=1;j<plant.size();j++){
        auto& b=plant[j];auto& a=plant[b.parent];
        if(b.level==0&&int(j)>lastFork)continue;
        float rad=b.radius*h;
        if(b.level>=3||b.level==2&&(!near||rad<.044f))continue;
        float root=min(a.radius*h,rad*1.37f);
        Mat bark(mix(rgb(0x332b23),rgb(0x665240),g.r()),Bark,1.41f);
        m.cone(q[b.parent],q[j],root,rad*1.044f,bark,b.level==0?7:b.level==1?5:3,false);
    }
    m.batch(Leaves);
    float sight=atan2f(-p.x,-p.z)/Rad;
    for(size_t j=1;j<plant.size();j++){
        auto& b=plant[j];
        if(!b.level)continue;
        bool twig=b.level==3;
        V end=q[j],top=q[b.parent];
        V limb=end-top;
        V outside=(end-p).top(0);
        float z=outside.len()/span;
        float crown=(end.y-p.y)/h;
        if(b.level==1&&z<.084f&&crown<.827f)continue;
        if(crown<.082f)continue;
        if(twig&&g.coin(near?.214f:.327f))continue;
        float weight=sat(.38f*z+.81f*crown);
        V normal=(outside.unit()+Y*(.31f+.76f*crown)).unit();
        int count=twig||b.level==2?1:2;
        if(!near)count=1;
        for(int panel=0;panel<count;panel++){
            V width=dir(sight+g.r(-48,48)+panel*82).right();
            V n=(normal+width*g.r(-.37f,.37f)).unit();
            V axis=limb.unit();
            bool tassel=twig||g.coin(.36f);
            float size=h*(tassel?g.r(.142f,.281f):g.r(.122f,.199f));
            V origin=top+limb*g.r(.06f,.72f);
            V drift=(axis*(tassel?.33f:.46f)+outside.unit()*g.r(.03f,.21f)-Y*.882f).unit();
            float L=min(size,(origin.y-p.y-.164f)/max(.48f,-drift.y));
            if(L<.19f)continue;
            float w=L*(tassel?g.r(.238f,.472f):g.r(.711f,1.044f));
            width=width*(.5f*w);
            V tail=origin+drift*L;
            V center=mix(origin,tail,.52f)+outside.unit()*(L*.082f);
            // TWI in the source seasonal kit has two pendant shoots and
            // one spreading spray, each with its own alpha-tested silhouette.
            int slice=tassel?g.i(0,1):2;
            float ul=slice==0?.083f:slice==1?.491f:.503f;
            float ur=slice==0?.405f:slice==1?.729f:.984f;
            float vt=slice<2?.997f:.003f;
            float vb=slice==0?.299f:slice==1?.501f:.437f;
            if(g.coin())std::swap(ul,ur);
            float vm=(vt+vb)*.5f;
            float w0=.28f+.53f*smooth(0,.65f,z);
            float ao=.638f+.313f*weight;
            V colour=tint*(g.r(.839f,1.227f)*(.85f+.356f*weight));
            Mat leaf(colour,107,1,.21f+.49f*w0);
            Mat tip(colour,107,1,.86f+.14f*w0);
            u32 k=m.vert(origin-width*.91f,n,leaf,{ul,vt},ao);
            m.vert(origin+width*.91f,n,leaf,{ur,vt},ao);
            m.vert(center+width,n,tip,{ur,vm},ao);
            m.vert(center-width,n,tip,{ul,vm},ao);
            m.vert(tail+width*.919f,n,tip,{ur,vb},ao*.94f);
            m.vert(tail-width*.919f,n,tip,{ul,vb},ao*.94f);
            if(roofs)for(u32 t=k;t<k+6;t++)m.verts[t].pos=roofs->prune(p,m.verts[t].pos,.245f);
            m.id4(k,k+1,k+2,k+3);
            m.id4(k+3,k+2,k+4,k+5);
        }
    }
    m.batch();
}
inline void begin(){
    staging=true;
    queue.clear();
}
inline void place(Mesh& m,size_t first){
    staging=false;
    const RoofMap map(m,first);
    vector<V> prior;
    for(auto b:queue){
        V q;
        if(!map.plant(b.root,prior,q))continue;
        prior.push_back(q);
        grow(m,q,b.height,&map);
    }
    printf("Willows fitted to the stone banks: %zu of %zu\n",prior.size(),queue.size());
    queue.clear();
}
}

