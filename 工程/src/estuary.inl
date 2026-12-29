// Figshare CMAB v7, Zhang, Zhao & Long. See raw/data/huangpu/source.json.
// The historic embankment and the four focal towers retain their old sites.
namespace streets {
struct Rectangle {
    float x0=1.e8f,z0=1.e8f,x1=-1.e8f,z1=-1.e8f;
    void include(float x,float z){x0=min(x0,x);x1=max(x1,x);z0=min(z0,z);z1=max(z1,z);}
    bool touches(Rectangle b,float gap)const{
        return !(x1+gap<b.x0||x0-gap>b.x1||z1+gap<b.z0||z0-gap>b.z1);
    }
};
struct Block {
    u32 id,type,year;
    float u,d,height,area;
    vector<V2> walls;
    vector<u32> faces;
};
inline vector<Block> source;
inline vector<Rectangle> taken;
inline std::filesystem::path logPath;
inline void load(const std::filesystem::path& folder){
    logPath=folder/L"estuary.csv";
    std::ifstream file(folder/L"blocks.src",std::ios::binary);
    auto get=[&](void* out,size_t n){
        if(!file.read(static_cast<char*>(out),n))throw std::runtime_error("Neighbourhood footprints incomplete");
    };
    u32 count;get(&count,4);if(count>20000)throw std::runtime_error("Lot count");
    source.resize(count);
    for(auto& b:source){
        u32 q[5];get(q,sizeof(q));
        if(q[3]<3||q[3]>64||q[4]>189||q[4]%3)throw std::runtime_error("Roof geometry");
        b.id=q[0];b.type=q[1];b.year=q[2];
        float v[4];get(v,sizeof(v));
        b.u=v[0];b.d=v[1];b.height=v[2];b.area=v[3];
        b.walls.resize(q[3]);b.faces.resize(q[4]);
        get(b.walls.data(),q[3]*sizeof(V2));get(b.faces.data(),q[4]*sizeof(u32));
        for(auto i:b.faces)if(i>=q[3])throw std::runtime_error("Roof point");
    }
    std::sort(source.begin(),source.end(),[](auto& a,auto& b){return a.height>b.height||(a.height==b.height&&a.id<b.id);});
    taken.clear();
}
inline void reserve(V q,V front,float width,float depth){
    Rectangle r;
    for(float i:{-.527f,.527f})for(float j:{-.527f,.527f}){
        V corner=(q+front*(i*depth)+front.right()*(j*width))*cityScale;
        r.include(corner.dot(s),corner.dot(f));
    }
    taken.push_back(r);
}
inline bool urban(V pt){
    V2 c{pt.dot(s),pt.dot(f)};
    if(c.y<611||c.y>2470||fabsf(c.x)>1090)return false;
    for(auto& r:taken)if(c.x>r.x0-1.87f&&c.y>r.z0-1.87f&&c.x<r.x1+1.87f&&c.y<r.z1+1.87f)return true;
    return false;
}
// Preserve each procedural lot and the sequence of all the other towers.
// Heights alone taper towards the saddles and the foreground riverbank.
inline void terrace(Mesh& m,size_t begin,V origin,float width,float depth){
    V site=origin*cityScale;
    float d=site.xz().len();
    float angle=atan2f(site.dot(s),site.dot(f))/Rad;
    float base=origin.y*cityScale*.916f;
    float top=base;
    for(size_t k=begin;k<m.verts.size();k++)top=max(top,m.verts[k].pos.y*cityScale*.916f);
    float trim=196-101*smooth(13.7f,21.4f,fabsf(angle));
    trim+=(rand01(u32(fabsf(site.x*365+site.z*79)))-.5f)*48;
    if(angle>13.4f){
        float cap=242-142*smooth(13.43f,20.38f,angle);
        trim=cap+(rand01(u32(fabsf(site.x*365+site.z*79)))-.5f)*74;
    }
    float limit=min(top,trim+max(0.f,d-1573)*.033f);
    if(d>1320&&angle>-14.56f&&angle<14.83f)limit=top;
    auto corridor=[&](float bearing,float radius,float dist,float elevation){
        float pad=.62f*max(width,depth)*cityScale*57.296f/d;
        float window=smooth(radius+pad+.72f,radius+.2f*pad,fabsf(angle-bearing));
        if(d<dist&&window>0){
            float gate=59.125f+d*tanf(elevation*Rad);
            limit=mix(limit,min(gate,limit),window);
        }
    };
    corridor(10.13f,2.16f,1143,2.284f);
    corridor(2.39f,2.31f,1121,2.77f);
    corridor(-2.37f,2.36f,965,1.03f);
    float ratio=std::clamp((limit-base)/max(1.f,top-base),.385f,1.f);
    if(ratio>=.9999f)return;
    // Keep storey spacing nearly constant; lock division to complete floors
    // on each ribbon of glass to avoid clipped rows at mechanical setbacks.
    for(size_t k=begin;k<m.verts.size();k++){
        auto& v=m.verts[k];
        v.pos.y=origin.y+(v.pos.y-origin.y)*ratio;
        if((v.normKind>>24)==Windows&&v.tex.y>0)v.tex.y=max(1.f,roundf(v.tex.y*ratio));
    }
}
inline void add(Mesh& m,const World& w){
    std::ofstream log(logPath);
    log<<"block,side,u,d,minGround,maxGround,height,azimuth,levels,material,vertices,roof\n";
    int accepted=0,residential=0,corner=0;
    // Building groups are split by bearing. Turning never changes the map.
    for(int group=-5;group<=5;group++){
        m.batch(Downtown);
        for(auto& b:source){
            float bearing=atan2f(b.u,b.d)/Rad;
            if(int(bearing/6.6f)!=group)continue;
            Rectangle rect;
            float floor=w.height(p(b.u,b.d)),base=floor;
            bool good=true;
            V2 prev=b.walls.back();
            for(V2 a:b.walls){
                rect.include(a.x,a.y);
                int steps=1+int((a-prev).len()/6.18f);
                for(int j=0;j<steps;j++){
                    V2 t=mix(a,prev,float(j)/steps);
                    float y=w.height(p(t.x,t.y));
                    floor=min(floor,y);base=max(base,y);
                    if(t.y<cityScale*(pearl(t.x/cityScale)+74.7f))good=false;
                }
                prev=a;
            }
            if(!good||floor<.48f||base>36||base-floor>min(7.43f,.26f*b.height+.27f))continue;
            for(auto& r:taken)if(r.touches(rect,1.126f)){good=false;break;}
            if(!good)continue;
            Rng rng(hash(b.id^13569117));
            float rise=b.height*mix(1.07f,.633f,smooth(15.9f,30.21f,fabsf(bearing)));
            rise*=mix(.96f,1.37f,smooth(64,115,b.height));
            bool homes=b.type==0;
            float story=homes?2.93f:3.528f;
            int floors=max(2,int(.5f+rise/story));
            float bottom=floor-.36f;
            float top=bottom+story*floors;
            if(top-base<4)continue;
            taken.push_back(rect);
            float recent=b.year>1970?smooth(1981,2017,float(b.year)):rng.r();
            V body=mix(rgb(0x866456),rgb(0xc1b4a2),sat(.626f*recent+rng.r(-.103f,.586f)));
            if(rng.coin(.173f))body=mix(rgb(0x5c5753),rgb(0x969fad),rng.r());
            V glazing=mix(rgb(0x2f425d),rgb(0x657b89),rng.r());
            bool glass=b.type==1||b.height>52&&rng.coin(.52f);
            float level=rng.r(.079f,.472f);
            Mat wall(glass?glazing:body,glass?Windows:Estuary,1,level);
            Mat roof(mix(rgb(0x555965),rgb(0x868379),rng.r()),Plaster,4.4f);
            if(homes&&b.year<1996&&rng.coin(.46f))roof=Mat(0x764f47,Plaster,5);
            int it=0;
            float longest=0;
            V terrace;
            for(V2 a:b.walls){
                V start=p(prev.x,prev.y,bottom),end=p(a.x,a.y,bottom);
                V side=end-start;
                float length=side.len();
                V face=side.right().unit();
                if(length>.045f){
                    float panes=max(1.f,roundf(length/(glass?1.795f:homes?3.463f:2.631f)));
                    m.face(start.top(top),end.top(top),end,start,face,wall,{0,0},{panes,float(floors)});
                    if(length>longest){longest=length;terrace=face;}
                    if(length>8.31f&&b.d<1397&&face.dot(-f)>-.32f){
                        m.plank(start.top(top)+face*.041f,end.top(top)+face*.041f,.232f,.451f,roof);
                    }
                    it++;
                }
                prev=a;
            }
            u32 cap=u32(m.verts.size());
            for(V2 a:b.walls)m.vert(p(a.x,a.y,top),Y,roof,a*.21f);
            for(auto index:b.faces)m.indices.push_back(cap+index);
            // A narrow rooftop core must fit entirely inside the footprint.
            V2 center{b.u,b.d};
            float inset=1.e7f;
            for(V2 a:b.walls){
                V2 edge=a-prev;
                V2 at=prev+edge*sat((center-prev).dot(edge)/max(.0001f,edge.dot(edge)));
                inset=min(inset,(at-center).len());prev=a;
            }
            if(inset>1.731f&&floors>4){
                float w0=min(6.2f,inset*1.219f),h=rng.r(1.23f,3.713f);
                V vent=p(b.u,b.d,top);
                m.localBox(vent.up(.5f*h),terrace,{w0,h,w0*.714f},roof*1.248f);
                if(floors>15&&rng.coin(.38f))m.orb(vent.up(h+.28f),.28f,lamp(0xff3917,2.891f),5,3);
            }
            accepted++;residential+=homes;corner+=it;
            log<<b.id<<','<<(group<0?-1:1)<<','<<b.u<<','<<b.d<<','<<floor<<','<<base<<','<<top-bottom<<','<<bearing<<','<<floors<<','<<wall.id<<','<<it<<','<<top<<'\n';
        }
    }
    m.batch();
    printf("River blocks: %d sites, %d residential, %d wall segments\n",accepted,residential,corner);
}
}
