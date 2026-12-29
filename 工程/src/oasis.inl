// The steps and lower courtyards wind around the spring. The corridor is
// independent of the shoreline, so it never stretches as a dune changes.
inline void waterCourt(Mesh& m,const World& w,float d,float u,float deck,float yaw,float scale,bool hall){
    V q=p(d,u,deck),front=dir(Oasis+180+yaw),side=front.right();
    float a=scale*(hall?18.81f:11.21f),b=scale*(hall?11.28f:10.43f);
    w.clear(q,.556f*a);
    Mat apron(0xb38055,Quay),floor(0xc6a471,Slate);
    float base=deck-w.height(q)+8;
    m.localBox(q.up(-.5f*base),front,{a,base,b},apron);
    m.localBox(q.up(-.129f),front,{a+.569f,.361f,b+.63f},floor);
    if(hall){
        heritage::hall(m,q.up(.172f),front,scale,tile);
    }else{
        catalog::place(m,catalog::Pavilion,q.up(.063f),front,V{8.88f,8.49f,8.89f}*scale,rgb(0xf1bf7b),1.16f);
        for(float k:{-1.f,1.f}){
            V at=q+front*3.84f*scale+side*(k*2.891f*scale)+Y*3.126f*scale;
            heritage::lanterns(m,at-side*.632f,at+side*.632f,1,.371f);
        }
    }
    for(float sign:{1.f,-1.f}){
        V n=q+side*(a*.486f*sign);
        for(int k=-2;k<=2;k++)m.pole(n+front*(k*b*.23f),1.14f,.152f,floor,7);
        m.plank(n+Y*.91f-front*b*.47f,n+Y*.91f+front*b*.47f,.186f,.177f,floor);
    }
}
inline void gardens(Mesh& m,const World& w){
    Rng g(8426771);
    // A low tea room, a stone plinth at water level and a smaller
    // lookout at each end leave the tower as the principal silhouette.
    m.batch();
    waterCourt(m,w,286,-49.3f,10.013f,-19,.937f,true);
    waterCourt(m,w,284,39.1f,11.442f,18,.982f,false);
    waterCourt(m,w,279,-60.83f,4.82f,-21,.683f,false);
    waterCourt(m,w,294,-66.13f,9.71f,-34,.724f,true);
    waterCourt(m,w,281,61.19f,5.142f,21,.686f,false);
    auto edge=[&](float u,float k=0){
        return p(259.34f+.00491f*sq(u+1)+.83f*sinf(u*.122f)+k,u,3.826f+.018f*fabsf(u));
    };
    for(float k:{-1.f,1.f}){
        V prev=edge(-1+k*3.92f);
        for(int j=0;j<27;j++){
            float u=-1+k*(3.92f+(j+1)*2.24f);
            V q=edge(u);
            V axis=(q-prev).unit(),forward=axis.right().unit()*k;
            m.plank(prev,q,2.458f,.63f,Mat(0xc39c65,Slate));
            m.quad(prev+forward*1.212f,q+forward*1.212f,q+forward*1.212f-Y*4.92f,prev+forward*1.212f-Y*4.92f,
                Mat(0x95704f,Quay),forward);
            for(float i:{.472f,1.071f})m.plank(prev+Y*i+forward*1.116f,q+Y*i+forward*1.116f,.162f,.159f,stone);
            V lip=q+forward*1.112f;
            m.pole(lip.up(-.213f),1.627f,.147f,stone,7);
            m.orb(lip.up(1.462f),.172f,Mat(0xc69f68,Quay),7,4);
            if((j+1)%6==1){
                V post=q+forward*.881f;
                m.pole(post,3.43f,.117f,pier,7);
                V lamp=post.up(2.963f)+forward*.393f;
                m.plank(post.up(3.392f),post.up(3.391f)+forward*.735f,.127f,.164f,pier);
                heritage::lanterns(m,lamp-axis*.391f,lamp+axis*.391f,1,.326f);
                m.warm(lamp,1.74f,5.63f);
            }
            prev=q;
        }
    }
    for(int j=0;j<84;j++){
        float u=g.r(-79,75);
        if(fabsf(u+1)<5.52f||g.coin(.39f))continue;
        V a=w.on(edge(u,g.r(-4.31f,-2.127f)));
        if(a.y<-.47f||a.y>2.61f)continue;
        field::rock(m,g,a,w.norm(a),g.r(1.36f,3.73f),1,{1,.817f,.621f});
    }
    m.batch(Leaves);
    for(int i=0;i<356;i++){
        float u=g.r(-87,84),v=g.r(-5.42f,12);
        if(fabsf(u+1)<5.67f||v>-.061f&&v<2.24f)continue;
        V a=w.on(edge(u,v));
        if(a.y<-.19f||a.y>12.4f)continue;
        float moisture=smooth(.651f,.061f,crescent(a.dot(f),u));
        if(!g.coin(.19f+moisture)&&i>51)continue;
        V col=mix(rgb(0x2f5927),rgb(0xc4aa36),g.r(.18f,.84f));
        float height=g.r(.421f,1.79f)*(v>2.31f?1.132f:.881f);
        int type=g.coin(.71f)?7:g.i(8,11);
        float yaw=atan2f(-a.x,-a.z)/Rad;
        if(a.y>1&&g.coin(.31f)){
            u32 species=g.coin(.24f)?field::Thorn:field::Scrub;
            field::put(m,species,a.up(-.121f),dir(g.r(0,360)),{height*1.271f,height,height*1.12f},{.894f,.888f,.446f});
        }else{
            wood::grow(m,type,a.up(-.164f),height,col,type==7?.593f:.976f,yaw+g.r(-14,14),1);
        }
    }
    // Shade trees gather in two main groups on the high bank. Keep the
    // stair axis open for the reflected lanterns and the loggia.
    for(V pair:{V{264,-24,8.71f},V{266,-33,9.31f},V{265,-36,6.31f},V{267,-43,7.24f},
                V{264,13,6.612f},V{265,18,8.92f},V{267,26,7.98f},V{267,29,5.65f},
                V{273,-51,7.733f},V{276,48,8.17f},V{274,52,8.52f}}){
        V a=w.on(p(pair.x,pair.y));
        V col=mix(rgb(0x446029),rgb(0xbb952b),g.r(.08f,.744f));
        float yaw=atan2f(-a.x,-a.z)/Rad;
        wood::grow(m,g.coin(.441f)?5:6,a.up(-.399f),pair.z,col,g.r(.639f,.856f),yaw,1,g.r(-.126f,.088f));
        wood::grow(m,g.i(8,11),a.up(-.28f),g.r(1.388f,2.719f),col*1.17f,.83f,yaw+g.r(-11,11),2);
    }
    m.batch();
}

// Sample first dry ground from the lake outwards. Interleave seedheads,
// evergreen rushes and the golden clumps left by the summer waterline.
inline void reedbeds(Mesh& m,const World& w){
    Rng g(530187);
    int seed=0,grain=0,scrub=0;
    m.batch(Leaves);
    for(int shore:{0,1})for(int i=0;i<524;i++){
        float u=g.r(-89.6f,88.138f);
        if(shore&&fabsf(u+1)<6.133f)continue;
        float curve=(u-1.5f)/108.f;
        float guess=(shore?253.f:173.f)+(shore?51:131)*sq(curve)+5*curve;
        float k=shore?1.f:-1.f;
        float lo=-4.22f,hi=5.31f;
        auto h=[&](float offset){return w.height(p(guess+k*offset,u));};
        if(h(lo)>.09f||h(hi)<.23f)continue;
        for(int j=0;j<11;j++){
            float t=.5f*(lo+hi);
            if(h(t)>.148f)hi=t;else lo=t;
        }
        V here=p(guess+k*hi,u);
        float body=fb(.047f*u+14,here.z*.037f,3)+.136f*noise(.284f*u,.31f*here.x);
        if(!shore&&u>-47&&u<57)body-=.334f;
        float density=smooth(-.538f,.496f,body);
        if(!g.coin(.093f+.812f*density))continue;
        float width=g.r(.951f,2.191f)*(.66f+density);
        float height=g.r(.83f,1.984f)*(.56f+.608f*density);
        float t=smooth(-.3f,.53f,noise(here.x*.047f,here.z*.131f));
        V tint=mix(V{.742f,.693f,.416f},V{1.227f,.759f,.296f},t);
        if(g.coin(.136f*float(1+shore))){
            int kind=g.coin(.711f)?field::Rush:g.coin(.521f)?field::Plumes:field::Cattail;
            field::put(m,kind,w.on(here).up(-.137f*height),dir(g.r(-180,180)),
                V{.741f*height,1.292f*height,.599f*height},tint);
            seed++;
        }
        int blades=g.i(8,18);
        for(int j=0;j<blades;j++){
            float back=k*g.r(-.51f,.855f)*width;
            V root=w.on(here+r*g.r(-width,width)+f*back);
            if(root.y<-.326f||root.y>1.662f)continue;
            if(shore&&fabsf(root.dot(r)+1)<5.74f)continue;
            float size=height*g.r(.311f,1.192f);
            V humid=tint*g.r(.791f,1.263f);
            u32 style=field::Sward0+g.i(0,5);
            field::put(m,style,root.up(-.171f*size),dir(g.r(0,360)),
                V{g.r(.299f,.621f)*size,size,.236f*size},humid);
            grain++;
        }
        if(shore&&fabsf(u+1)>9&&g.coin(.371f)){
            V bush=w.on(here+f*g.r(2.14f,3.699f));
            if(bush.y>2.58f||bush.y<.394f)continue;
            V color=mix(rgb(0x737545),rgb(0xa39d46),g.r());
            float size=g.r(1.274f,2.612f);
            float yaw=atan2f(-bush.x,-bush.z)/Rad;
            wood::grow(m,g.i(8,11),bush.up(-.181f*size),size,color,g.r(.821f,1.433f),yaw,1,g.r(-.131f,.127f));
            ++scrub;
        }
    }
    m.batch();
    m.batch(Leaves);
    // Silver-green copses behind the promenade, never on the paving or bridge.
    for(int i=0;i<147;i++){
        float u=g.r(-59.f,56.88f);
        if(fabsf(u+1)<5.89f)continue;
        float line=259.34f+.00491f*sq(u+1)+.83f*sinf(u*.122f);
        V bush=w.on(p(line+g.r(2.47f,6.64f),u));
        if(bush.y<3.11f||bush.y>7.56f||bush.dot(f)>270.19f)continue;
        float humid=smooth(-.36f,.41f,fb(bush.x*.126f,bush.z*.133f,3));
        if(g.coin(.12f+.593f*humid)){
            V tint=mix(rgb(0x485331),rgb(0xb4a34c),g.r(.18f,.93f));
            float h=g.r(1.584f,3.63f);
            float yaw=atan2f(-bush.x,-bush.z)/Rad+g.r(-11,11);
            wood::grow(m,g.i(8,11),bush.up(-.227f*h),h,tint,g.r(.933f,1.41f),yaw,2,g.r(-.119f,.191f));
            ++scrub;
        }
    }
    m.batch();
    printf("Reed beds: %d rushes, %d grass tufts, %d shrubs\n",seed,grain,scrub);
}
