inline unsigned spatialCrowns=0;
// Near a switch in viewing direction, the eye can move more than 120 degrees
// around a tree. Reserve solid stems and three-dimensional sprays for this belt.
inline bool sprayTree(Mesh& m,V p,float h,V tint,float width,Rng& random){
    float east=smooth(24,49,p.x)*smooth(134,74,p.x);
    float water=smooth(-167,-84,p.z)*smooth(-31,-54,p.z);
    float west=smooth(15,29,-p.x)*smooth(-131,-61,p.x)*smooth(-217,-158,p.z)*smooth(-39,-76,p.z);
    float fit=sat(east*water+.66f*west);
    if(fit<.01f||h<4.1f||!random.coin(fit*(.333f+.341f*smooth(5,8,h))))return false;
    ++spatialCrowns;
    int slot=random.i(0,5);
    auto& plant=nursery::sprays[slot];
    int species=slot<2?slot:slot+1;
    V forward=dir(random.r(0,360)),side=forward.right();
    V start=p.up(-.036f*h);
    // The scanned leaves carry their own green. Compensate for it before
    // applying the amber, copper and moss colours of the river settlement.
    float red=sat((tint.x-tint.y+.087f)*3.4f+.12f);
    V baseTint=mix(V{.59f,.64f,.724f},tint*V{2.82f,1.948f,3.91f},.847f);
    float autumn=rand01(random.s^6317u)*.16f+red*.32f;
    baseTint=mix(baseTint,V{1.22f,.573f,.352f},autumn);
    float widthScale=width*random.r(.84f,1.06f)*(species==4?.716f:1);
    V wind=dir(random.r(-180,180))*random.r(-.09f,.09f);
    auto axis=[&](V u){return side*u.x+Y*u.y+forward*u.z;};
    for(auto* part:{&plant.stem,&plant.leaves}){
        bool leafy=part==&plant.leaves;
        u32 base=(u32)m.verts.size();
        for(auto& k:part->v){
            V v=k.p;
            v.x*=widthScale;v.z*=widthScale;
            V pt=start+(axis(v)+wind*v.y)*h,n=axis(k.n);
            float ao=.532f+.468f*smooth(.03f,.827f,v.y);
            if(leafy){
                V out=axis(V{v.x,(v.y-.576f)*.69f,v.z}).unit();
                n=(out*.71f+n*.34f+Y*.29f).unit();
                m.vert(pt,n,Mat(baseTint*k.c,100+species,1,sat(v.y)),k.uv,ao);
            }else m.vert(pt,n,Mat(k.c*1.23f,Bark,1.76f),k.uv,ao);
        }
        for(auto index:part->f)m.indices.push_back(base+index);
    }
    return true;
}
// The remaining, much smaller profiles bisect the arc occupied by the route.
// They are baked once. Nothing rotates or changes detail as the eye moves.
inline float balancedYaw(V p,float fallback){
    float w=smooth(-341,-245,p.z)*smooth(-14,-75,p.z)*smooth(256,109,fabsf(p.x));
    if(w<.001f)return fallback;
    V low=(V{0,5.875f,-220}-p).unit(),high=(V{0,59,0}-p).unit();
    V mid=(V{0,26.7f,-112}-p).unit();
    V v=(low+high+mid*.221f).unit();
    V a=mix(dir(fallback),v,w);
    return atan2f(a.x,a.z)/Rad;
}
