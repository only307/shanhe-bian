// Ten-centimetre variations in the cap, coping joints and algae line keep the
// long wall legible in the water's reflection. All rail openings face a ramp.
inline void quaySection(Mesh& m,int j,V a,V b){
    V tangent=(b-a).unit(),front=-tangent.right();
    Mat concrete(0x968975,Cement,2.51f),blued(0x424955,Metal),line(0x938776,Grain,1.12f);
    m.panel((a+b)*.5f-Y*3.38f,b-a,-Y*6.76f,front,Mat(0x90867b,Revetment,1,rand01(j+587)),
            {float(j),0},{j+1.f,2.0f});
    m.plank(a.up(-.154f),b.up(-.154f),.317f,.354f,concrete);
    m.plank(a+front*.03f-Y*.38f,b+front*.03f-Y*.38f,.213f,.084f,rim);
    if(j%3==1){
        m.plank(a+front*.074f-Y*.432f,a+front*.074f-Y*5.03f,.201f,.141f,concrete,tangent);
        m.tube(a.up(-.612f)+front*.07f,a.up(-.612f)+front*.178f,.088f,dark,7);
    }
    auto stage=[](float z){return min(fabsf(z+258),fabsf(z+180))<1.12f;};
    V edge=a,tail=b;
    for(int i=0;i<2;i++){
        V l=mix(edge,tail,i*.5f),r=mix(edge,tail,(i+1)*.5f);
        m.pole(l.up(-.15f),1.16f,.062f,dark,7);
        m.pole(l.up(.801f),.107f,.067f,pale,7);
        if(stage((l.z+r.z)*.5f))continue;
        m.tube(l.up(.96f),r.up(.96f),.046f,pale,5,false);
        m.tube(l.up(.585f),r.up(.585f),.028f,blued,5,false);
        m.tube(l.up(.228f),r.up(.228f),.028f,blued,5,false);
    }
    if(j==6||j==19||j==35||j==40){
        V p=mix(a,b,.51f)+front*.239f;
        field::put(m,field::Lifering,p.up(.109f),front,{0,.924f,0});
        for(float s:{-.239f,.239f})m.tube(p.up(.823f)+tangent*s,p.up(.965f)+tangent*s-front*.254f,.023f,dark,5);
    }
    if(j==8||j==17||j==26||j==32||j==43){
        V base=mix(a,b,.52f)+front*.366f;
        for(float s:{-.31f,.31f}){
            V p=base+tangent*s;
            m.pole(p.up(-4.65f),5.12f,.042f,pale,6);
            for(float h:{-3.67f,-2.19f,-.63f,.447f})
                m.tube(p.up(h),p.up(h)-front*.452f,.038f,iron,6,false);
        }
        for(int n=0;n<15;n++){
            V p=base.up(.221f-.309f*n);
            m.tube(p-tangent*.308f,p+tangent*.308f,.034f,pale,5,false);
        }
    }
    if(j>=6&&j<=43&&j%6!=1&&j%6!=3&&j%6!=4){
        V c=mix(a,b,.221f+.13f*rand01(123+j));
        float h=.513f+.319f*rand01(j+73);
        V centre=c.top(h)+front*.172f;
        field::put(m,field::TireFender,centre,front,{0,.834f,0});
        m.tube(c.up(-.762f),c.up(-.762f)+front*.142f,.098f,blued,7);
        for(float s:{-.172f,.172f})
            m.tube(c.up(-.761f)+front*.124f,centre.up(.735f)+tangent*s,.028f,line,6);
    }
}
inline void portFurniture(Mesh& m,V p,float z){
    Mat bollard(0x4a4c4d,Metal,1,.42f);
    for(int k=-2;k<=2;k++){
        V a=p-X*1.679f+Z*(2.152f*k);
        field::put(m,field::TireFender,a.up(-.69f),-X,{0,.749f,0});
        m.tube(a.up(-.032f),a.up(.106f)+X*.162f,.037f,bollard,6);
        if(k%2==0){
            a+=X*.449f;
            m.pole(a.up(.021f),.158f,.183f,dark,9);
            m.pole(a.up(.161f),.29f,.11f,bollard,10);
            m.pole(a.up(.407f),.081f,.149f,rust,10);
            m.cable(a.up(.347f),a-X*3.58f-Z*(k*.47f)+Y*.232f,.317f,.024f,Mat(0xa08b71,Grain),7,5);
        }
    }
    for(float s:{-1.f,1.f}){
        V a=p+Z*(5.333f*s)+X*1.193f;
        light(m,a,2.342f,z>-206&&s<0);
    }
}
inline void channelMarkers(Mesh& m){
    for(auto p:{V{48,-.48f,-243},V{66,-.48f,-212},V{38,-.48f,-152},V{53,-.48f,-311}}){
        size_t base=m.verts.size();
        field::put(m,field::Marker,p,dir(132+p.x*15),{0,2.133f,0});
        m.floating(base,p.top(0),Z,.513f);
    }
}
