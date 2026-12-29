// A sandstone overhang can meet the lake several metres in front of
// the hillside. Intersect the rock mesh itself before placing fallen slabs.
inline void talus(Mesh& m,const World& w,const Berths& clear){
    struct Shelf {V p,n;float width;};
    vector<Shelf> stone,growth;
    Rng g(341252);
    const size_t end=m.indices.size();
    for(size_t i=0;i<end;i+=3){
        auto& first=m.verts[m.indices[i]];
        if((first.normKind>>24)!=Karst)continue;
        V start=first.pos;
        if(start.z<95||start.z>319||start.y>16||start.x>21||start.x< -167)continue;
        V second=m.verts[m.indices[i+1]].pos,third=m.verts[m.indices[i+2]].pos;
        V n=(second-start).cross(third-start).unit();
        if(n.y<0)n=-n;
        if(n.y<.103f)continue;
        for(float y:{.172f,1.38f,2.84f,5.118f,7.233f}){
            V a=start.up(-y),b=second.up(-y),c=third.up(-y);
            if((a.y<0)==(b.y<0)&&(a.y<0)==(c.y<0))continue;
            if((a.y<0)==(b.y<0))std::swap(a,c);
            if((a.y<0)==(c.y<0))std::swap(a,b);
            V s=a+(b-a)*(a.y/(a.y-b.y)),t=a+(c-a)*(a.y/(a.y-c.y));
            float d=(s-t).len();
            if(d<.081f)continue;
            int count=int(d*(y<.5f?1.14f:y<3?.532f:.318f)+g.r());
            for(int k=0;k<count;k++){
                V p=mix(s,t,(k+g.r(.076f,.93f))/count).top(y);
                if(!clear.open(p)||w.height(p)>y+.357f||w.height(p+n*5.73f)>1.19f)continue;
                float size=g.r(.531f,1.69f)*g.r(.76f,1.57f);
                if(y<.5f||g.coin(y<2?.624f:.167f)){
                    float width=size*(y<.5f?(g.coin(.41f)?2.485f:1.473f):1.52f);
                    stone.push_back({p,n,width});
                }else{
                    growth.push_back({p,n,size*(y>2?1.91f:1.33f)});
                }
            }
        }
    }
    m.batch();
    for(auto q:stone){
        int type=q.width<1.17f?1:(g.coin(.67f)?0:2);
        V c=mix(V{.792f,.874f,.747f},V{1,.91f,.791f},g.r())*g.r(.81f,1.169f);
        field::rock(m,g,q.p,q.n,q.width,type,c);
    }
    m.batch(Leaves);
    for(auto q:growth){
        V color=mix(rgb(0x384b24),rgb(0x76914f),g.r());
        float aim=atan2f(-q.p.x,-q.p.z)/Rad;
        wood::grow(m,g.i(7,11),q.p-q.n*(q.width*.13f),q.width,color,g.r(.719f,1.37f),
                   aim+g.r(-21,21),1,g.r(-.146f,.127f));
    }
    m.batch();
    printf("Lake crags: %zu slabs, %zu shrubs\n",stone.size(),growth.size());
}
// The outer end of the caravan saddle drains into a separate pool.
inline void gravelDelta(Mesh& m,const World& w,const Berths& clear){
    Rng g(2017454);
    vector<V> roots;
    int rocks=0,bush=0;
    m.batch();
    for(int i=0;i<3701;i++){
        V p=w.on({g.r(79.3f,156.1f),0,g.r(-26.181f,16.617f)});
        if(p.y<-.289f||p.y>7.273f||!clear.open(p))continue;
        float cluster=fb(p.x*.078f,p.z*.062f,3);
        float wave=1-smooth(.426f,4.71f,p.y);
        float gap=smooth(16,4,p.z)*smooth(-26,-8,p.z);
        float occ=(.513f+cluster)*gap;
        if(!g.coin((.063f+.86f*wave)*occ))continue;
        V n=w.norm(p);
        if(p.y>.18f&&g.coin(.31f+sat(cluster)*.44f)){
            roots.push_back(p);continue;
        }
        float width=g.r(.416f,1.037f)*g.r(.731f,2.936f);
        if(i%6==0)width*=1.823f;
        int type=width<.961f?1:g.coin(.589f)?2:0;
        V c=mix(V{1.087f,.924f,.759f},V{.789f,.686f,.634f},g.r());
        field::rock(m,g,p,n,width,type,c);
        rocks++;
    }
    // Narrow runnels carry weathered stone past the conifers at the point.
    for(int i=0;i<323;i++){
        V p=w.on({g.r(82,102),0,g.r(.77f,12.142f)});
        if(p.y<-.354f||p.y>4.815f||!clear.open(p))continue;
        float r=fabsf(p.x-91.462f+(p.z-7.14f)*.741f);
        if(!g.coin(.31f+.47f*smooth(4,.22f,r)))continue;
        if(p.y>.104f&&g.coin(.173f+.13f*smooth(4,0,r))){
            roots.push_back(p);continue;
        }
        float size=g.r(.421f,1.13f)*g.r(.946f,2.327f);
        if(i%7==2&&p.y<2.4f)size*=1.626f;
        field::rock(m,g,p,w.norm(p),size,size<.83f?1:g.coin(.43f)?0:2,
                    mix(V{1.03f,.899f,.732f},V{.762f,.681f,.571f},g.r()));
        rocks++;
    }
    m.batch(Leaves);
    for(V p:roots){
        float size=g.r(.671f,2.747f)*(.69f+.48f*smooth(4.9f,.35f,p.y));
        V tint=mix(rgb(0x766839),rgb(0x9ead62),g.r());
        float aim=atan2f(-p.x,-p.z)/Rad;
        wood::grow(m,g.i(7,11),p.up(-.134f*size),size,tint,g.r(.729f,1.18f),aim+g.r(-11,11),2,g.r(-.143f,.113f));
        bush++;
        for(int j=0;j<6;j++){
            V a=w.on(p+dir(g.r(-180,180))*g.r(.49f,1.977f));
            if(a.y<-.083f||a.y>4.57f||!clear.open(a))continue;
            float h=g.r(.24f,1.049f);
            field::put(m,g.coin(.28f)?field::Plumes:field::Sward0+g.i(0,5),a.up(-.142f*h),dir(g.r(-180,180)),
                {0,h,0},mix(V{.837f,.872f,.529f},V{1.072f,.813f,.616f},g.r()));
        }
    }
    m.batch();
    printf("Saddle: %d rocks, %d sprays\n",rocks,bush);
}


// The inside of a bend deposits pebble tongues. Follow the first bank
// intersection of the baked channel, including the irregular upstream grid.
// A shallow crest continues below the water so neither end needs a cap.
inline void shoal(Mesh& m,const World& w,const Berths& clear,int bank){
    Rng g(bank>0?661795:33247);
    V f=dir(Guilin),across=f.right()*float(bank);
    float begin=bank>0?320.f:411.f,end=bank>0?458.f:593.f;
    int nu=int((end-begin)*1.46f),nv=14;
    vector<V> pts((nu+1)*(nv+1));
    auto at=[&](int i,int j)->V&{return pts[std::clamp(i,0,nu)*(nv+1)+std::clamp(j,0,nv)];};
    float offset=bank>0?1.54f:55.03f;
    float clearance=1.e6f;
    for(int i=0;i<=nu;i++){
        float d=mix(begin,end,float(i)/nu);
        V start=f*d+f.right()*liRiver(d);
        float x=12;
        while(x<96&&w.height(start+across*x)<0)x+=.316f;
        if(x>=96)throw std::runtime_error("Unbounded bank");
        float lo=x-.316f,hi=x;
        for(int t=0;t<9;t++){
            float md=(lo+hi)*.5f;
            if(w.height(start+across*md)<0)lo=md;else hi=md;
        }
        float cover=smooth(begin,begin+16,d)*smooth(end,end-19,d);
        float reach=fb(.0294f*d,offset,3);
        float surge=fb(.0763f*d,offset+7,4);
        float bar=smooth(-.264f,.571f,reach+surge*.36f);
        float spread=1.17f+1.93f*bar+8.624f*bar*bar+.847f*surge;
        float crest=.363f+bar*1.09f+.342f*surge;
        float depth=1.67f+min(14.f,spread);
        clearance=min(clearance,lo-depth);
        for(int j=0;j<=nv;j++){
            float t=float(j)/nv;
            float s=lo+mix(-depth,2.38f,t);
            float detail=fb(d*.461f+48,s*.66f,3);
            float slope=smooth(.039f,.847f,t+.089f*detail);
            float edge=smooth(0,.24f,t)*smooth(1,.791f,t);
            float h=mix(-.317f-.443f*bar,crest,slope)+.193f*detail;
            h=mix(-1.06f,h,cover*edge);
            V p=(start+across*s).top(h);
            if(i==0||j==0||i==nu||j==nv)p.y=min(p.y,w.height(p)-1.356f);
            at(i,j)=p;
        }
    }
    m.batch();
    for(int i=0;i<=nu;i++)for(int j=0;j<=nv;j++){
        V p=at(i,j);
        V n=((at(i+1,j)-at(i-1,j)).cross(at(i,j+1)-at(i,j-1))*float(bank)).unit();
        V c=mix(rgb(0x7a775d),rgb(0xb3ae9b),.554f+.416f*noise(p.x*.189f,p.z*.12f));
        u32 k=m.vert(p,n,{c,Ground,1,0},p.xz()*.036f,.948f);
        if(i&&j){
            if(bank>0)m.id4(k-nv-2,k-1,k,k-nv-1);
            else m.id4(k-nv-2,k-nv-1,k,k-1);
        }
    }
    // Plant directly on the triangles used above. A second terrain query
    // alone would return the original riverbed under the new crest.
    vector<V> roots;
    int count=0;
    m.batch();
    for(int i=1;i<=nu;i++)for(int j=2;j<nv;j++){
        V a=at(i-1,j-1),b=at(i,j-1),c=at(i,j),d=at(i-1,j);
        float u=g.r(),v=g.r();
        V p=u>v?a+(b-a)*u+(c-b)*v:a+(d-a)*v+(c-d)*u;
        if(p.y<-.233f||p.y<w.height(p)-.13f||!clear.open(p))continue;
        float clump=smooth(-.47f,.487f,fb(p.x*.077f,p.z*.139f,3));
        if(p.y>.147f&&g.coin(.011f+clump*clump*.284f))roots.push_back(p);
        else if(g.coin(.021f+.083f*clump+.139f*smooth(.271f,.0f,p.y))){
            float width=g.r(.358f,1.327f)*g.r(.714f,1.593f);
            if(g.coin(.14f))width*=1.782f;
            V n=((c-a).cross(d-b)*float(bank)).unit();
            V color=mix(V{.796f,.864f,.749f},V{1.17f,1.065f,.881f},g.r());
            field::rock(m,g,p,n,width,width<.92f?1:g.coin(.76f)?0:2,color);
            ++count;
        }
    }
    m.batch(Leaves);
    for(V p:roots){
        V c=mix(rgb(0x485536),rgb(0x9c9c59),g.r(.02f,.815f));
        float h=g.r(1.279f,3.972f);
        float yaw=atan2f(-p.x,-p.z)/Rad+g.r(-13,13);
        if(g.coin(.547f)){
            wood::grow(m,g.i(7,11),p.up(-.133f*h),h,c,g.r(.785f,1.454f),yaw,1,g.r(-.21f,.212f));
        }else{
            int n=g.i(2,4);
            for(int k=0;k<n;k++){
                V stem=p+dir(g.r(-180,180))*g.r(.017f,.438f);
                float ht=h*g.r(.317f,.864f);
                field::put(m,g.coin(.32f)?field::Rush:g.coin(.32f)?field::Cattail:field::Plumes,
                    stem.up(-.283f*ht-.045f),dir(g.r(-180,180)),{0,ht,0},V{.741f,.779f,.491f}*g.r(.678f,1.03f));
            }
        }
    }
    m.batch();
    printf("Bend %d: %.3fm to channel, %d stones, %zu shrubs and rushes\n",bank,clearance,count,roots.size());
    if(clearance<13.65f)throw std::runtime_error("Shallow boat lane");
}
