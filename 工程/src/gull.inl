// Original river gull, unit span. The shoulder, covert and primary surfaces
// are lofts in the local frame (right, up, forward). The shoulder sits inside
// the thorax at all joint angles, including the downstroke.
inline void gull(Mesh& m,V p,float span,float orbit,float wing,bool grey){
    const size_t first=m.verts.size();
    auto tint=[&](u32 c){return Mat(c,Bird,1,orbit);};
    const Mat snow=tint(grey?0xd3cdc4:0xf3f2e9), mantle=tint(grey?0x867b6e:0xa6aeb6),
        band=tint(grey?0x625958:0x494b56),bill=tint(grey?0x63514a:0xe9ae45);
    auto at=[&](V q){return p+q*span;};
    // Elliptical rings from the undertail through the throat to the bill.
    struct Ring {float z,h,w,r;};
    constexpr Ring section[]={
        {-.153f,.013f,.003f,.004f},{-.125f,.011f,.023f,.011f},
        {-.100f,.008f,.036f,.017f},{-.073f,.003f,.044f,.026f},
        {-.042f,.001f,.051f,.034f},{-.008f,0,.053f,.040f},
        {.024f,.002f,.049f,.041f},{.053f,.005f,.042f,.036f},
        {.072f,.011f,.032f,.027f},{.087f,.016f,.028f,.025f},
        {.101f,.022f,.029f,.027f},{.114f,.023f,.030f,.029f},
        {.126f,.022f,.027f,.026f},{.137f,.019f,.021f,.020f},
        {.146f,.018f,.013f,.013f},{.151f,.016f,.004f,.003f}};
    auto profile=[](Ring b,float x,float y){return V{b.w*x,b.h+b.r*y,b.z};};
    constexpr int L=18;
    for(int i=0;i<16;i++)for(int k=0;k<L;k++){
        float a=k*Tau/L,x=cosf(a),y=sinf(a);
        Ring b=section[i];
        V along=profile(section[min(15,i+1)],x,y)-profile(section[max(0,i-1)],x,y);
        V n=V{-b.w*y,b.r*x,0}.cross(along).unit();
        float saddle=smooth(.09f,.62f,y)*smooth(.081f,.028f,b.z);
        Mat mat=snow;mat.c=mix(snow.c,mantle.c,saddle);
        if(grey&&i>9)mat.c=mat.c*(.89f+.089f*y);
        u32 v=m.vert(at(profile(b,x,y)),n,mat);
        int step=k+1==L?1-L:1;
        if(i)m.id4(v-L,v-L+step,v+step,v);
    }
    m.cone(at({0,.019f,.137f}),at({0,.017f,.172f}),.0107f*span,.0067f*span,bill,10);
    m.cone(at({0,.017f,.171f}),at({0,.011f,.190f}),.0069f*span,.0015f*span,bill,9);
    if(!grey)m.ball(at({0,.0115f,.174f}),V{.0058f,.0023f,.0057f}*span,tint(0xbc4328),7,4);
    for(float s:{-1.f,1.f}){
        m.orb(at({.0255f*s,.026f,.126f}),.0049f*span,tint(grey?0x6a5141:0xdca059),8,5);
        m.orb(at({.0287f*s,.026f,.126f}),.0038f*span,tint(0x1d1c21),8,5);
        m.orb(at({.0315f*s,.0272f,.126f}),.0011f*span,snow,5,3);
        Mat foot=tint(grey?0x92634f:0xbf8162);
        m.cone(at({.019f*s,-.022f,-.039f}),at({.020f*s,-.010f,-.096f}),
            .0036f*span,.0022f*span,foot,7);
        m.ball(at({.022f*s,-.008f,-.102f}),V{.0076f,.0022f,.017f}*span,foot,7,4);
    }
    auto feather=[&](V from,V to,V side,float camber,Mat colour,bool tipped,bool primary){
        const float rows[]={0,.42f,.77f,.88f,.95f,1};
        const float width[]={.32f,1,.97f,.84f,.65f,.09f};
        for(int j=0;j<6;j++){
            float u=rows[j];
            V mid=mix(from,to,u).up(camber*u*(1-u));
            V normal=(to-from).cross(side).unit();if(normal.y<0)normal=-normal;
            for(int k=-1;k<=1;k++){
                V point=mid+side*(k*width[j]);
                Mat wash=colour;
                if(primary){
                    float tip=smooth(.338f,.459f,fabsf(point.x)-.114f*point.z);
                    wash.c=mix(mix(snow.c,mantle.c,.14f+.19f*u),colour.c,tip);
                }
                if(tipped&&j>=4)wash=snow;
                wash=wash*((k<0?.926f:k>0?.952f:1.0f)*(j==5?.93f:1));
                u32 v=m.vert(at(point.up(k==0?.0012f:0)),(normal+side.unit()*float(k)*.125f).unit(),wash);
                if(j&&k>-1)m.id4(v-4,v-3,v,v-1);
            }
        }
    };
    // Slightly spread rectrices, the middle pair reaches furthest back.
    for(int j=-5;j<=5;j++){
        float u=float(j)/5;
        feather({.017f*u,.009f,-.077f},{.055f*u,.005f-.007f*u*u,-.196f+.014f*u*u},
                {.0093f,0,.0023f*u},.009f,grey?mantle:snow,false,false);
    }
    const size_t arm=m.verts.size();
    // Curved leading edge and cambered underwing. Each station gives
    // span, dihedral, leading/trailing edge and the leading edge radius.
    struct Section {float x,y,f,b,r;};
    constexpr Section airfoil[]={
        {.021f,.014f,.057f,-.060f,.018f},{.048f,.021f,.056f,-.071f,.016f},
        {.073f,.029f,.052f,-.078f,.014f},{.099f,.036f,.052f,-.082f,.013f},
        {.125f,.042f,.055f,-.082f,.012f},{.145f,.048f,.059f,-.079f,.011f},
        {.162f,.052f,.067f,-.072f,.011f},{.185f,.055f,.076f,-.064f,.010f},
        {.208f,.058f,.083f,-.058f,.009f},{.233f,.058f,.088f,-.054f,.008f},
        {.256f,.057f,.089f,-.052f,.007f},{.276f,.054f,.088f,-.053f,.006f},
        {.301f,.050f,.083f,-.055f,.006f},{.323f,.044f,.075f,-.059f,.005f},
        {.356f,.035f,.059f,-.066f,.004f},{.382f,.028f,.042f,-.072f,.003f},
        {.405f,.021f,.024f,-.078f,.002f},{.430f,.013f,.002f,-.084f,.0014f},
        {.464f,.003f,-.038f,-.087f,.0008f},{.485f,-.002f,-.069f,-.076f,.0003f}};
    auto elevation=[&](float x){
        for(int i=1;i<20;i++)if(x<=airfoil[i].x){
            auto a=airfoil[i-1],b=airfoil[i];return mix(a.y,b.y,(x-a.x)/(b.x-a.x));
        }
        return -.005f;
    };
    for(float s:{-1.f,1.f}){
        constexpr int N=14;
        for(int i=0;i<20;i++)for(int k=0;k<N;k++){
            Section b=airfoil[i];
            float a=k*Tau/N,c=cosf(a),sn=sinf(a),u=.5f*(1-c);
            float h=b.y+b.r*(sn*(1-.55f*u)+.47f*(1-c*c))-.008f*u*u;
            float dz=sn*.5f*(b.f-b.b);
            V n={0,dz,b.r*(c*(1-.55f*u)-.275f*sn*sn+.94f*sn*c)-.008f*sn*u};
            float dihedral=(airfoil[min(19,i+1)].y-airfoil[max(0,i-1)].y)/
                           (airfoil[min(19,i+1)].x-airfoil[max(0,i-1)].x);
            n.x=-n.y*dihedral*s;
            Mat col=snow;col.c=mix(snow.c,mantle.c,smooth(-.07f,.34f,sn));
            col.c=mix(col.c,band.c,smooth(.364f,.453f,b.x+.019f*u));
            u32 idx=m.vert(at({b.x*s,h,mix(b.f,b.b,u)}),n.unit(),col);
            int step=k+1==N?1-N:1;
            if(i)m.id4(idx-N,idx-N+step,idx+step,idx);
        }
        for(int j=0;j<14;j++){
            float u=j/13.f,x=.039f+.206f*u,x0=x+.027f;
            float back=-.079f-.025f*sinf(1.25f*Pi*u);
            Mat plumage=snow;plumage.c=mix(snow.c,mantle.c,grey?.66f:.27f);
            feather({x0*s,elevation(x0),back+.087f},{x*s,elevation(x)-.010f,back},
                    {.013f*s,0,.002f},.021f,plumage*(1-.026f*(j%3)),true,false);
        }
        for(int j=0;j<10;j++){
            float u=j/9.f,theta=u*1.49f,x=.254f+.242f*sinf(theta);
            float x0=.236f+.102f*u,z0=-.009f+.064f*u;
            float z=-.065f-.057f*sinf(2.81f*u)-.005f*u;
            V side={.0237f*cosf(theta*.81f)*s,0,.0168f*sinf(theta)};
            Mat c=mantle;
            c.c=mix(mantle.c,band.c,smooth(.14f,.59f,u));
            feather({s*x0,elevation(x0),z0},{s*x,elevation(x)-.011f+.002f*u,z},
                    side,.024f,c*(1-.046f*(j%2)),true,true);
        }
    }
    for(size_t i=first;i<m.verts.size();i++){
        auto& v=m.verts[i];
        v.tex=(v.pos-p).xz();
        // Only birds interpret the fourth byte as height. Quantised span
        // and phase are identical across all joints of an individual.
        v.irradiance=pack({i>=arm?1.f:0.f,span/2.f,wing},byte(.5f+4*(v.pos.y-p.y)/span));
    }
}
