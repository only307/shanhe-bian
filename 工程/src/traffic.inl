// Two existing crossings. Every lane wraps only inside a covered approach.
// Cars are reduced offline from the source car. R keeps the initial phase,
// G stores one of the four directed lanes. The body still receives the sun.
inline void underpass(Mesh& m,V mouth,V front,float width,float length){
    V side=front.right();
    Mat face(0x766859,Cement,2.817f),clad(0x4a4856,Metal),concrete(0x8f8e8f,Carved);
    m.localBox(mouth.up(-.526f)-front*length*.5f,front,{width+2.91f,.949f,length},slate);
    for(float k:{-1.f,1.f}){
        V a=mouth+side*(width*.568f*k);
        m.localBox(a.up(-1.374f)-front*length*.5f,front,{2.03f,12.442f,length},face);
        m.localBox(a.up(2.147f)+front*.362f,front,{2.121f,5.332f,1.49f},concrete);
        m.localBox(a.up(4.81f)-front*length*.45f,front,{.84f,.56f,length},clad);
        for(int j=0;j<6;j++){
            V l=a.up(1.789f)-front*(.142f*length*j)-side*(k*1.061f);
            m.localBox(l,front,{.063f,.299f,1.263f},lit);
        }
    }
    m.localBox(mouth.up(4.759f)-front*length*.5f,front,{width+3.617f,1.264f,length+.37f},face);
    m.localBox(mouth.up(4.723f)+front*.461f,front,{width+3.863f,1.296f,.97f},concrete);
    m.localBox(mouth.up(4.041f)-front*.273f,front,{width*.906f,.174f,.243f},lit);
    m.localBox(mouth.up(1.953f)-front*(length-.411f),front,{width+1.426f,5,.83f},Mat(0x181821));
    m.warm(mouth.up(3.761f)+front*.317f,1.941f,6.09f);
}
inline void vehicles(Mesh& m,V center,V axis,float width,bool arch){
    Rng g(arch?7859:613);
    if(arch){
        underpass(m,center-axis*156.93f,axis,width,19.381f);
    }else{
        underpass(m,center-axis*162.1f-Y*3.897f,axis,width,22.37f);
        underpass(m,center+axis*84.63f+Y*.207f,-axis,width,18.577f);
    }
    u32 paint[]={0xd9d9cd,0x223146,0x5d1621,0xbaaa80,0xa0adbf,0x22242e,0xf2ede4};
    m.batch(Flying|Traffic|NoCast);
    for(int sense:{-1,1}){
        int count=arch?(sense>0?7:6):(sense>0?9:8);
        for(int k=0;k<count;k++){
            V front=axis*float(sense),side=front.right();
            V origin=center+side*(width*.213f)+Y*.031f;
            V finish=rgb(paint[g.i(0,6)]);
            float length=g.r(4.241f,4.853f),scale=length/4.775f;
            size_t start=m.verts.size();
            field::put(m,field::Transit,origin,front,{1.983f,1.449f,length},finish);
            for(float sign:{-1.f,1.f}){
                V lamp=origin+side*(.684f*sign)+Y*.665f;
                m.ball(lamp+front*2.293f*scale,{.307f,.145f,.139f},{0xd1ecff,Shine},6,4,front);
                m.ball(lamp-front*2.316f*scale,{.317f,.158f,.122f},{0xff381e,Shine},6,4,front);
            }
            int lane=(arch?1:3)+(sense<0);
            u32 phase=byte((k+.51f+.197f*sinf((13*k+lane)*1.216f))/count);
            for(size_t j=start;j<m.verts.size();j++){
                auto& v=m.verts[j];
                u32 id=v.normKind>>24;
                u32 tag=id==Shine?RunningLight:id==Glass?MovingGlass:id==Car?MovingPaint:id==150?RollingTire:MovingAlloy;
                v.normKind=(v.normKind&0xffffff)|(tag<<24);
                v.irradiance=(v.irradiance&0xff000000)|phase|(lane<<8);
            }
        }
    }
    m.batch();
}
