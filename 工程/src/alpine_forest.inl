// Keep the same registration as the shore, cold slopes and satellite-derived
// vegetation. Never project from the observer. Canopies grow from the final
// height field. The cropped raster's outside border has no influence.
inline float mountainBand(V p){
    if(p.z<=378||p.z>=1230||p.x<=-111||p.x>=864)return 0;
    return smooth(-111,69,p.x)*smooth(864,657,p.x)*smooth(378,546,p.z)*smooth(1230,980,p.z)*
           smooth(518,632,p.xz().len())*smooth(2,24,p.y);
}
inline float planting(const World& w,V p){
    return World::sampleField(w.timber,p.z-288,p.x-384);
}
template<class Contact>
inline void upland(Mesh& m,const World& w,Contact& contact){
    int count=0;
    for(int j=0;j<7;j++)for(int i=0;i<9;i++){
        Rng g(754433+17*j+i);
        m.batch(Leaves);
        for(int u=0;u<2240;u++){
            V p=w.on({108.f*i+g.r(-116,-8),0,108.f*j+g.r(407,515)});
            float weight=mountainBand(p);
            if(weight<=.001f||p.y>143||p.y<4)continue;
            float cover=planting(w,p);
            float slope=smooth(.25f,.789f,w.norm(p).y);
            float variety=fb(.021f*p.x,.03f*p.z,4);
            float threshold=smooth(.052f,.851f,cover);
            float density=.031f+threshold*(.376f+.376f*variety);
            if(!g.coin(density*weight*slope)||!w.open(p,1.02f))continue;
            bool fir=g.coin(.81f-.16f*variety);
            bool low=g.coin(.252f);
            float height=g.r(4.89f,12.84f)*(low?.58f:1)*(.713f+.34f*cover)*(.85f+.15f*slope);
            float tone=sat(g.r(.14f,.98f)+.315f*variety);
            V color=mix(rgb(0x142f33),rgb(0x466447),tone);
            int kind=fir?(g.coin(.75f)?0:1):g.i(3,6);
            if(!fir)color=mix(rgb(0x2e4c29),rgb(0xb29b4e),tone);
            float yaw=atan2f(-p.x,-p.z)/Rad+g.r(-23,23);
            wood::grow(m,kind,p.up(-height*.072f),height,color*1.19f,
                       g.r(.836f,1.477f),yaw,g.i(0,1),g.r(-.135f,.135f));
            contact(p,height*.446f+.844f,.34f);
            count++;
        }
    }
    printf("Ranwu upper forest: %d\n",count);
}
