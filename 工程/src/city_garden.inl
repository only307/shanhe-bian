// Reserve the paths before setting trees. Respect the rectangles of
// the four monuments, the original towers and the measured infill blocks.
inline bool available(float u,float d,float margin){
    if(sq(u-U)+sq(d-D)<sq(29.35f+margin)||fabsf(u-U)<3.6f&&fabsf(d-D)<36.f
       ||fabsf(d-D)<3.51f&&fabsf(u-U)<34.61f)return false;
    float x=u*cityScale,z=d*cityScale,b=margin*cityScale;
    for(const auto& rect:streets::taken)
        if(x>=rect.x0-b&&x<=rect.x1+b&&z>=rect.z0-b&&z<=rect.z1+b)return false;
    return true;
}
inline void gardens(Mesh& m,const World& w){
    auto seat=[&](float u,float d){
        V q=p(u,d);
        return q.top(w.height(q*cityScale)/(.916f*cityScale));
    };
    // Keep the packing test reproducible from the emitted geometry and
    // the same setback rectangles used for both sets of buildings.
    std::ofstream parcels(streets::logPath.parent_path()/L"streetlots.csv");
    parcels.precision(10);
    parcels<<"u0,d0,u1,d1\n";
    for(const auto& a:streets::taken)
        parcels<<a.x0<<','<<a.z0<<','<<a.x1<<','<<a.z1<<'\n';
    int count=0;
    for(int block=-4;block<4;block++){
        Rng g(hash(217342u+block));
        struct Planting{V q;float height;};
        vector<Planting> trees;
        m.batch(Downtown);
        for(int j=0;j<72;j++)for(int i=0;i<11;i++){
            float u=55*block+5*i+g.r(.627f,4.371f);
            float d=pearl(u)+74.23f+j*5.431f+g.r(0,2.772f);
            if(d>807||fabsf(u)>d*.492f||!available(u,d,1.773f))continue;
            V q=seat(u,d);
            if(q.y<.46f||q.y>14.5f||w.norm(q*cityScale).y<.632f)continue;
            float w0=fb(u*.063f,d*.081f,4);
            float edge=smooth(138,85,d-pearl(u));
            float gap=smooth(11,71,fabsf(u));
            float chance=.418f+.31f*edge+.269f*w0+.152f*gap;
            if(!g.coin(chance))continue;
            bool lamp=g.coin(.18f);
            float h=g.r(3.416f,7.926f)*(1.1f+.34f*w0);
            bool tree=available(u,d,h*.266f);
            h*=tree?1:.422f;
            trees.push_back({q,h});
            if(h>3.451f)m.cone(q.up(-.693f),q.up(h*.663f),.145f,.073f,box,4,false);
            if(lamp&&available(u-1.18f,d,1.094f)){
                V a=seat(u-1.18f,d);
                m.pole(a.up(-.766f),4.57f,.076f,paint,5,false);
                m.pole(a.up(3.791f),.284f,.163f,w0>0?strip:whiteLine,6);
                if(w0>.32f)m.warm(a.up(3.524f),1.671f,5.02f);
            }
            if(d>548||q.y>4.34f||!available(u,d,2.122f))continue;
            // A small stone well and coping, embedded in the actual slope.
            m.localBox(q.up(-.271f),f,{2.314f,.984f,2.066f},granite);
            m.localBox(q.up(.253f),f,{2.394f,.141f,2.16f},limestone);
            m.localBox(q.up(.325f),f,{2.124f,.178f,1.897f},leaf);
        }
        m.batch(Leaves|Downtown);
        for(auto tree:trees){
            V q=tree.q;
            float h=tree.height,angle=atan2f(-q.x,-q.z)/Rad;
            V hue=mix(rgb(0x2d4d45),rgb(0x8e994e),g.r());
            if(g.coin(.13f))hue=mix(hue,rgb(0xb47933),.691f);
            int kind=g.coin(.38f)?6:g.coin(.63f)?5:3;
            wood::grow(m,kind,q.up(-.19f),h,hue,g.r(.758f,1.043f),angle+g.r(-11,11),g.i(0,1),g.r(-.064f,.064f));
            count++;
        }
    }
    m.batch(Downtown);
    // The steep western end of the embankment rises out of the paving.
    // Inspired by the planted terraces along the upper section of the bank.
    for(int k=-2;k<=3;k++){
        V a0=p(-143.16f+5.711f*k,403.61f+1.88f*k);
        float u=a0.dot(s),d=a0.dot(f);
        if(!available(u,d,2.22f))continue;
        V b=seat(u,d);
        if(b.y<4.47f)continue;
        V n=(s+f*.313f).unit();
        V side=n.right();
        m.localBox(b.up(-.366f),n,{3.14f,1.811f,5.742f},granite);
        m.localBox(b.up(.537f),n,{3.28f,.188f,5.767f},limestone);
        m.localBox(b.up(.947f),n,{2.934f,.689f,5.59f},leaf);
        m.plank(b+side*1.68f-n*2.59f+Y*.23f,b+side*1.68f+n*2.59f+Y*.23f,.12f,.132f,strip);
        m.batch(Leaves|Downtown);
        for(float t:{-1.f,1.f}){
            V a=b+n*t*1.28f;
            wood::grow(m,(k%2?3:6),a.up(.677f),5.193f+.49f*t,rgb(t>0?0x896034:0x618346),.849f,
                       atan2f(-a.x,-a.z)/Rad,k%2?1:0);
        }
        m.batch(Downtown);
    }
    printf("City street trees %d\n",count);
}
