// The small set of bend poses is consumed by the baker only. The runtime
// still receives one mesh per animal. Preserve the source UVs at seams.
struct Pose { V position,normal; };
struct Gestures {
    vector<Pose> keys[catalog::Count];
    void read(const std::filesystem::path& folder){
        std::ifstream in(folder/L"pose.src",std::ios::binary);
        for(auto id:{catalog::Sheep,catalog::Suffolk,catalog::Bay,catalog::Appaloosa,catalog::Yak}){
            u32 h[3];
            if(!in.read((char*)h,12)||h[0]!=id||h[1]!=catalog::items[id].points.size()||h[2]!=13)
                throw std::runtime_error("Invalid pasture pose");
            auto& dst=keys[id];dst.resize(h[1]*13);
            if(!in.read((char*)dst.data(),dst.size()*sizeof(Pose)))
                throw std::runtime_error("Truncated pasture pose");
        }
    }
};
inline Gestures gestures;

inline void grazer(Mesh& m,Rng& g,const World& w,V p,V f,float sc,bool equine){
    bool yak=equine&&g.coin(.18f);
    auto id=yak?catalog::Yak:equine?(g.coin(.25f)?catalog::Appaloosa:catalog::Bay):
                   (g.coin(.47f)?catalog::Sheep:catalog::Suffolk);
    float h=(equine?2.19f:1.016f)*sc;
    float depth=sc*(equine?2.63f:1.37f);
    V tint=equine?mix(rgb(0x633e28),rgb(0xf3d3ac),g.r()):mix(rgb(0xdbc8a7),rgb(0xfffeee),g.r());
    if(yak)tint=rgb(0xf3e1b8);
    float grazing=g.coin(equine?.37f:.57f)?g.r(.861f,1.073f):g.r(-.02f,.266f);
    u32 phase=1+u32(126*g.r());
    size_t first=m.verts.size();
    catalog::place(m,id,p,f,V{0,h,depth},tint,1.18f);
    auto dim=catalog::items[id].dimensions;
    flock.push_back({p,f,.5f*h*dim.x/dim.y,.5f*depth,h});
    auto frame=12*sat(grazing);
    int index=min(11,int(frame));
    float t=frame-index;
    auto count=m.verts.size()-first;
    const Pose* a=gestures.keys[id].data()+index*count;
    const Pose* b=a+count;
    V side=f.right();
    auto transform=[&](V v){return side*v.x+Y*v.y+f*v.z;};
    float grade=w.height(p+f*(h*(equine?.549f:.611f)))-p.y;
    // Carry the neck up the local slope. Leave a small clearance above the
    // ground for bobbing, even on a change of gradient beside a tussock.
    for(size_t j=0;j<count;j++){
        Vertex& v=m.verts[first+j];
        V rest=gestures.keys[id][j].position;
        float neck=smooth(.05f,.411f,rest.z)*smooth(.348f,.665f,rest.y);
        V q=mix(a[j].position,b[j].position,t);
        V n=transform(mix(a[j].normal,b[j].normal,t)).unit();
        v.pos=p+transform(q*h);
        float floor=w.height(v.pos);
        v.pos.y+=(floor-p.y-.041f)*smooth(.61f,.03f,rest.y);
        v.pos.y+=grade*neck*smooth(.56f,.92f,grazing);
        if(rest.y>.32f)v.pos.y=max(floor+.064f,v.pos.y);
        v.normKind=pack(n*.5f+white*.5f,130+id);
        // Atlas texels lie strictly inside (0,1). Store phase and weight
        // in independent integer channels. This leaves all bake lighting intact.
        if(min(v.tex.x,v.tex.y)<=.00002f||max(v.tex.x,v.tex.y)>=.99998f)
            throw std::runtime_error("Pose UV outside padded atlas");
        v.tex.x+=float(phase);
        v.tex.y+=roundf(127*neck*(equine?1.f:.81f));
    }
}
