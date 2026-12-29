// Natural remnant of a jointed wall, inspired by Yuanjiajie. The abutments
// enter the cores of the two existing sandstone columns, well below their caps.
inline void rockSpan(Mesh& m,const Crag& a,const Crag& b){
    V left=a.crown.top(152.68f),right=b.crown.top(148.81f);
    V axis=(right-left).top(0).unit(),front=Y.cross(axis);
    const Mat stone(0x845838,Karst,1,2/255.f);
    const int N=184,H=40;
    auto profileAt=[&](int j,int k){
        float t=j/float(N),u=fabsf(2*t-1),angle=k*Tau/H;
        float z=sinf(angle),y=cosf(angle);
        float cut=1.f/powf(powf(fabsf(z),5)+powf(fabsf(y),5),.2f);
        y*=cut;z*=cut;
        float heel=smooth(.296f,.91f,u);
        float broken=fb(23.6f*t+1.3f*y,17+z*2.86f,4);
        float joint=1-smooth(.004f,.069f,fabsf(noise(t*36.11f+1,.09f*y)));
        float g=fb(t*9,3.1415f+z*.77f+y*.52f);
        float breadth=1.81f+5.79f*heel+.811f*g+.83f*broken-.26f*joint;
        float back=1.137f*noise(8.71f*t,47.4f)+.68f*sinf(t*14);
        float keystone=fabsf((t-.536f)*3.58f);
        float shoulders=powf(smooth(.166f,1.067f,keystone),2.22f);
        float foot=3.769f+1.86f*g+.674f*sinf(13.22f*t)+.766f*broken;
        foot+=19.67f*shoulders*(1-heel);
        foot-=.827f*joint*smooth(.46f,.08f,u);
        foot+=powf(heel,2.07f)*(47+16.633f*g);
        float base=1.95f*sinf(Pi*t)+.926f*noise(1.2f,t*16)+heel*3.118f;
        base+=.964f*noise(2.68f,t*35)+1.61f*shoulders*(1-heel);
        base+=.388f*broken-.29f*joint;
        return mix(left,right,t)+front*(back+z*breadth)+Y*(base-(1-y)*foot*.5f);
    };
    m.batch();
    for(int j=0;j<=N;j++)for(int k=0;k<=H;k++){
        V p=profileAt(j,k%H);
        V tangent=profileAt(j+1,k%H)-profileAt(j-1,k%H);
        V along=profileAt(j,(k+1)%H)-profileAt(j,(k+H-1)%H);
        V normal=tangent.cross(along).unit();
        float t=j/float(N);
        u32 i=m.vert(p,normal,stone,{t*2.67f,.39f+k/float(H)},sat(.648f+.296f*normal.y+.118f*noise(t*24,27)));
        if(j&&k)m.id4(i-H-2,i-H-1,i,i-1);
    }
    // Bracken and wind-swept pines find purchase on the wider shoulders.
    Rng g(276495);
    m.batch(Leaves);
    for(int j=21;j<N-22;j++){
        float heft=smooth(.136f,.814f,fabsf(j*2.f/N-1.f));
        if(g.coin(.44f*(1-heft)))continue;
        V p=profileAt(j,g.i(-4,5));
        float h=g.r(.654f,1.66f)*(1+heft*1.553f);
        V c=mix(rgb(0x1b3d2d),rgb(0x8e9e3f),g.r());
        nursery::crown(m,g.coin(.51f)?11:4,p.up(-h*.27f),h,c,g.r(.81f,1.44f),
            161.f+g.r(-17,17),g.i(0,1),g.r(-.14f,.139f));
    }
    for(int j:{46,52,73,108,124,131,137}){
        V p=profileAt(j,g.i(-3,3));
        oldPine(m,g,p,front,g.r(2.78f,5.94f));
    }
    m.batch();
}
// Isolated spires at the mouths of the two side gorges. The fractured
// buttresses step down towards a narrow saddle instead of forming a row.
inline void jointedWalls(Mesh& m,const World& w){
    Rng g(41464);
    struct Cap {float yaw,distance,h,w,lean;};
    for(auto site:{
        Cap{-40.31f,643,232,8.22f,1},Cap{-38.41f,671,202,10.f,-1},
        Cap{-35.43f,736,239,7.743f,1},Cap{-36.922f,726,214,6.649f,-1},
        Cap{-11.843f,616,144,8.41f,1},Cap{-13.181f,636,138,7.26f,1},
        Cap{-5.41f,688,246,8.31f,1},Cap{-4.09f,695,225,5.8f,1},
        Cap{-3.68f,677,208,6.11f,-1},Cap{-1.49f,814,224,7.82f,-1},
        Cap{-.054f,793,203,5.71f,1}}){
        V p=polar(site.yaw,site.distance,site.h);
        float width=site.w;
        if(w.height(p)<0)continue;
        rockFinger(m,g,w,{p,width,width*1.37f,false},1);
        V ridge=dir(51.69f+g.r(-11.82f,8.411f));
        for(int j=1;j<4;j++){
            V footing=p+ridge*(width*.684f*j*site.lean);
            float base=w.height(footing);
            if(base<1.f)continue;
            footing.y=mix(base,p.y,.91f-j*.13f+g.r(-.097f,.107f));
            rockFinger(m,g,w,{footing,width*.631f,width*.843f,false},0);
        }
    }
}
