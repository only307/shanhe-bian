// Felt outer wrap over a segmented lattice. Profiles, door width and the
// rope knots share the same angular stations so that the cross-members
// and the two edges of the open doorway meet the stretched cloth.
inline V yurt(Mesh& m,const World& w,V p,V f,float size,float baseHeight,int camp){
    p=p.up(.043f);
    V side=f.right();
    auto pt=[&](float z,float h,float x=0.f){return p+(f*z+side*x+Y*h)*size;};
    bool blue=camp==5||camp==3,lit=camp==3||camp==6||camp==8;
    bool open=camp==4||camp==6;
    bool fire=camp==3||camp==6;
    float phase=1.736f*camp;
    float wallH=2.62f+.107f*cosf(phase*.713f);
    float apex=4.774f+.27f*sinf(camp*2.112f)+.155f*float(blue);
    float crown=1.138f+.131f*sinf(phase);
    Mat skirt(blue?0x425564:0x6b3c31,Grain,1.63f);
    Mat fabric(blue?0xdad7c8:camp==4?0xc9b894:0xf1e4c9,Felt,1.40f);
    Mat braid(blue?0x24475d:camp==1?0x71352b:0x9c422d,Braid,1.25f,.79f);
    Mat edge(blue?0x823c29:0x2f444e,Braid,1.25f,.81f);
    Mat twist(blue?0x817059:0x775c44,Grain,.473f);
    Mat post(blue?0x593927:0x873e25,Grain,1.42f);
    Mat border(0xc98a4a,Grain,.84f);
    auto foot=pt(0,.081f);
    m.pole(p.up(-baseHeight-.275f),foot.y-p.y+baseHeight+.275f,4.596f*size,skirt,64);
    constexpr int N=96;
    struct Profile { float radius,h; };
    auto crossSection=[&](int j){
        if(j<8){
            const float r[]={4.554f,4.583f,4.532f,4.566f,4.527f,4.542f,4.494f,4.616f};
            const float t[]={0,.071f,.151f,.46f,.721f,.854f,.974f,1.f};
            return Profile{r[j],t[j]*wallH};
        }
        if(j==8)return Profile{4.654f,wallH+.108f};
        if(j==9)return Profile{4.577f,wallH+.213f};
        float t=(j-9)*.1f;
        float y=(wallH+.213f)+(apex-wallH-.213f)*t+.288f*sinf(Pi*t);
        return Profile{mix(4.577f,crown,t),y};
    };
    auto radial=[&](int i){
        const float a=Tau*((i+N)%N)/N;
        return f*cosf(a)+side*sinf(a);
    };
    auto shell=[&](int i,int j){
        Profile x=crossSection(j);
        const float a=Tau*((i+N)%N)/N;
        float seam=.5f-.5f*cosf(12*a);
        float light=.5f-.5f*cosf(24*a+.091f*sinf(x.h*4));
        float wear=.022f*sinf(5*a+phase)+.011f*sinf(9*a+.767f*x.h+phase);
        float u=sat((x.h-wallH)/.312f);
        float t=smooth(0,.45f,x.h)*smooth(apex,apex-.51f,x.h);
        x.radius+=(wear+(.021f*seam-.023f*light)*(1-u))*t;
        x.h+=t*((.014f+.033f*u)*sinf(3*a+phase)-.053f*u*seam-.026f*u*light);
        return p+(radial(i)*x.radius+Y*x.h)*size;
    };
    auto normal=[&](int i,int j){
        V across=shell(i+1,j)-shell(i-1,j);
        V along=shell(i,min(19,j+1))-shell(i,max(0,j-1));
        return across.cross(along).unit();
    };
    u32 offset=(u32)m.verts.size();
    for(int j=0;j<=19;j++){
        for(int i=0;i<=N;i++){
            auto x=crossSection(j);
            V point=shell(i,j);
            float u=i/float(N);
            float h=x.h+max(0.f,4.577f-x.radius)*.628f;
            Mat cloth=fabric;
            cloth.k=sat(x.h/.9f);
            m.vert(point,normal(i,j),cloth,{u*18.f,h*.831f},.82f+.18f*cloth.k);
            if(j&&i&&(j>=6||(i>3&&i<=N-3))){
                u32 n=offset+j*(N+1)+i;
                m.id4(n-N-2,n-N-1,n,n-1);
            }
        }
    }
    // Woven borders follow the irregular eave. A binding is integral to the
    // door lintel. Leave the lower border out of the open entry.
    auto strip=[&](int j,float lo,float hi,Mat colour,int repeats){
        u32 start=(u32)m.verts.size();
        for(int i=0;i<=N;i++){
            for(int k=0;k<2;k++){
                float t=k?hi:lo;
                V n=mix(normal(i,j),normal(i,j+1),t).unit();
                V q=mix(shell(i,j),shell(i,j+1),t)+n*(size*.021f);
                m.vert(q,n,colour,{i*float(repeats)/N,float(k)});
            }
            if(i&&(j>=5||(i>3&&i<=N-3))){
                u32 n=start+2*i;
                m.id4(n-2,n,n+1,n-1);
            }
        }
    };
    strip(1,.063f,.994f,edge,40);
    strip(3,.748f,.914f,edge,44);
    strip(5,.005f,.981f,braid,32);
    strip(8,.041f,.956f,braid,36);
    if(camp!=5)strip(10,.26f,.748f,blue?edge:braid,36);
    // Slender ties sink slightly into the soft roof. The longer guy ropes
    // terminate on individual stakes set into the actual sloping terrain.
    for(int i=0;i<N;i+=8){
        V d=radial(i);
        V prev=shell(i,6)+d*(size*.021f);
        float thickness=(blue?.027f:.035f)*size;
        for(int j=7;j<=19;j++){
            V q=shell(i,j)+normal(i,j)*(.015f*size);
            m.tube(prev,q,thickness,twist,5,false);
            prev=q;
        }
        if(i==0||(i%16==0&&camp%3==1))continue;
        V tied=shell(i,5)+d*(.023f*size);
        V peg=w.on(p+d*(size*(5.66f+.281f*cosf(i+phase))));
        V end=peg.up(.176f*size);
        m.tube(tied,shell(i,6)+d*(size*.021f),.033f*size,twist,5,false);
        m.tube(peg.up(-.31f),end.up(.117f),.054f*size,cord,6);
        m.orb(tied,.067f*size,twist,5,3);
        m.cable(tied,end,.042f,.024f*size,twist,3,5);
    }
    // Crown hoop, recessed translucent hide, paired ribs, partly furled flap.
    m.pole(pt(0,apex-.092f),.172f*size,(crown+.016f)*size,ink,42);
    m.pole(pt(0,apex+.062f),.048f*size,(crown-.073f)*size,
           lit?lamp(0xffad54,.57f):Mat(0x67443b),42);
    m.ring(pt(0,apex+.117f),Y,crown*size,.083f*size,post,48,6);
    for(float x:{-.46f,-.154f,.154f,.46f}){
        float d=sqrtf(sq(crown)-sq(x));
        m.tube(pt(-d,apex+.14f,x),pt(d,apex+.14f,x),.046f*size,cord,6,false);
        m.tube(pt(x,apex+.14f,-d),pt(x,apex+.14f,d),.044f*size,cord,6,false);
    }
    if(!lit&&!blue){
        m.cone(pt(0,apex+.166f),pt(0,apex+.377f),1.137f*crown*size,.252f*size,fabric,30);
        m.ring(pt(0,apex+.177f),Y,crown*size*1.102f,.041f*size,twist,32,5);
    }else{
        float z=-crown*(fire?.67f:.39f);
        m.tube(pt(z,apex+.238f,-1.12f),pt(z,apex+.238f,1.12f),.162f*size,fabric,12);
        for(float s:{-.85f,.85f})m.tube(pt(z,apex+.238f,s-.046f),pt(z,apex+.238f,s+.046f),.174f*size,post,10);
    }
    V flue=pt(-2.14f,apex+1.016f,.614f);
    if(camp!=4&&camp!=5){
        Mat copper(0x483933,Metal);
        m.pole(pt(-2.14f,apex-1.059f,.614f),2.089f*size,.124f*size,copper,10);
        m.pole(flue.up(-.334f*size),.087f*size,.153f*size,ink,10);
        m.cone(flue,flue.up(.201f*size),.29f*size,.065f*size,copper,10);
        m.pole(flue.up(-.016f),.047f,(.299f*size),ink,10);
    }
    float lintel=wallH*.878f;
    auto slab=[&](float z,float h,float x,float width,float height,float depth,Mat mat){
        m.localBox(pt(z,h,x),f,V{width,height,depth}*size,mat);
    };
    // A recessed room with a wooden surround. The door may be turned out
    // onto the threshold. Late sunshine reaches through the lattice.
    slab(4.39f,lintel*.5f,0,1.866f,lintel,.162f,ink);
    slab(4.491f,lintel*.52f,0,1.556f,lintel-.286f,.044f,lit?lamp(0xff983d,.571f):skirt);
    for(float x:{-.816f,.816f}){
        slab(4.493f,lintel*.5f,x,.214f,lintel+.054f,.378f,post);
        slab(4.686f,lintel*.5f,x,.045f,lintel+.054f,.033f,border);
        for(float h:{.29f,lintel-.296f})
            slab(4.697f,h,x,.219f,.068f,.043f,ink);
    }
    slab(4.542f,lintel,0,1.961f,.246f,.416f,post);
    slab(4.771f,lintel+.057f,0,1.831f,.034f,.044f,border);
    slab(4.643f,.087f,0,1.951f,.137f,.659f,cord);
    for(float k:{-1.f,1.f}){
        float a=(open&&k>0?(camp==4?.49f:.924f):.0f);
        V dir0=f*cosf(a)+side*sinf(a);
        V inside=dir0.right();
        auto panel=[&](float x,float h,float z,float width,float height,float depth,Mat mat){
            V center=pt(4.612f,h,.736f*k)+(inside*(x-.361f*k)+dir0*z)*size;
            m.localBox(center,dir0,V{width,height,depth}*size,mat);
        };
        float hh=lintel-.146f;
        panel(0,.151f+hh*.455f,0,.751f,hh*.916f,.104f,post);
        panel(0,hh*.724f,.064f,.585f,hh*.385f,.037f,lit?lamp(0xffc170,.744f):ink);
        panel(0,hh*.282f,.068f,.57f,hh*.33f,.042f,skirt);
        panel(0,hh*.724f,.088f,.045f,hh*.386f,.061f,post);
        panel(0,hh*.724f,.092f,.671f,.068f,.042f,post);
        panel(.266f*(-k),hh*.51f,.118f,.076f,.149f,.076f,border);
        for(float j:{-.751f,0.f,.751f})
            panel(j*.352f,hh*.282f,.094f,.043f,.68f,.043f,cord);
    }
    if(camp==6||camp==1)
        m.tube(pt(4.737f,lintel+.136f,-.968f),pt(4.737f,lintel+.136f,.968f),.124f*size,fabric,12);
    return flue.up(.184f*size);
}


// The three lower-profile curved tents use the original model surface.
// Fit the bands to this particular mesh instead of reusing the other roof.
inline V summerTent(Mesh& m,const World& w,V p,V f,float size,float drop,int camp){
    V side=f.right();
    auto at=[&](float z,float h,float x=0.f){return p+(f*z+side*x+Y*h)*size;};
    m.pole(p.up(-drop-.241f),drop+.326f,4.561f*size,Mat(0x735343,Grain,2),40);
    V tint=camp==2?rgb(0xebf5fa):camp==7?rgb(0xffe6c1):rgb(0xfffcf5);
    catalog::place(m,catalog::Yurt,p,f,V{9.21f,4.96f,9.21f}*size,tint,1.177f);
    Mat iron(0x403c41,Metal),rim(0x91644a,Grain),braid(0x675344,Grain);
    m.pole(at(0,4.787f),.22f*size,.981f*size,cord,32);
    m.pole(at(0,4.941f),.084f*size,.882f*size,camp==2?ink:lamp(0xffb66f,.39f),34);
    m.ring(at(0,5.034f),Y,.925f*size,.059f*size,rim,32,5);
    for(float x:{-.43f,-.142f,.142f,.43f}){
        float a=sqrtf(.859f-x*x);
        m.tube(at(-a,5.051f,x),at(a,5.051f,x),.052f*size,cord,6,false);
        m.tube(at(x,5.076f,-a),at(x,5.076f,a),.051f*size,cord,6,false);
    }
    if(camp==2){
        m.cone(at(0,5.097f),at(0,5.33f),size*1.063f,size*.271f,pale,25);
        m.ring(at(0,5.122f),Y,1.022f*size,.049f*size,cord,32,5);
    }else{
        m.tube(at(-.673f,5.115f,-.924f),at(-.673f,5.115f,.924f),.164f*size,pale,12);
    }
    V flue=at(-1.443f,6.089f,.59f);
    m.tube(at(-1.443f,4.114f,.59f),flue,.126f*size,iron,10);
    m.cone(at(-1.443f,4.39f,.59f),at(-1.443f,4.852f,.59f),.349f*size,.151f*size,iron,12);
    m.pole(flue.up(-.36f*size),.079f*size,.149f*size,ink,10);
    m.cone(flue,flue.up(.209f*size),.31f*size,.046f*size,iron,10);
    m.ring(flue,Y,.296f*size,.026f*size,ink,16,4);
    for(int j=0;j<10;j++){
        float a=Tau*(j+.5f)*.1f;
        V d=f*cosf(a)+side*sinf(a);
        auto point=[&](float z,float y){return p+(d*z+Y*y)*size;};
        V shoulder=point(4.489f,3.493f);
        V top=point(.97f,5.02f);
        V eave=point(4.653f,3.15f);
        V lip=point(1.155f,4.787f);
        m.tube(top,lip,.035f*size,braid,5,false);
        m.tube(lip,shoulder,.035f*size,braid,5,false);
        m.tube(shoulder,eave,.033f*size,braid,5,false);
        V tied=point(4.551f,2.65f);
        m.tube(eave,tied,.036f*size,braid,5,false);
        m.tube(tied,point(4.37f,2.65f),.043f*size,rim,6);
        if(j%2==0||j==9)continue;
        V peg=w.on(p+d*(size*(5.631f+.236f*sinf(a+camp))));
        V end=peg.up(.196f*size);
        m.tube(peg.up(-.31f),end.up(.096f),.062f*size,cord,6);
        m.cable(tied,end,.026f,.026f*size,braid,3,5);
    }
    m.localBox(at(4.437f,.101f),f,V{1.811f,.162f,.667f}*size,cord);
    for(float x:{-.821f,.821f}){
        m.localBox(at(4.312f,1.527f,x),f,V{.152f,2.753f,.264f}*size,cord);
        m.localBox(at(4.447f,1.51f,x),f,V{.073f,2.69f,.026f}*size,rim);
    }
    m.localBox(at(4.39f,2.791f),f,V{1.814f,.151f,.411f}*size,cord);
    if(camp!=2){
        // Warm panes, a tightly rolled weather flap and a threshold.
        for(float x:{-.384f,.384f})
            m.localBox(at(4.254f,1.84f,x),f,V{.563f,.677f,.147f}*size,lamp(0xffb969,.686f));
        m.localBox(at(4.332f,1.84f),f,V{1.544f,.063f,.04f}*size,cord);
        m.tube(at(4.54f,2.727f,-.952f),at(4.54f,2.727f,.952f),.153f*size,pale,12);
    }
    return flue.up(.188f*size);
}

