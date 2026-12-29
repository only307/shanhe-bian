// The path takes the original switchback through the gate and down to the
// lower chorten. Split large drops into smaller stone treads with a low curb.
inline float routeX(float forward){
    return 10.27f-14*smooth(10,34,(forward-14)/.842f);
}
inline V pilgrimRoad(Mesh& m,const World& w,V p,V f){
    V r=f.right();
    V last{};
    for(int i=0;i<=47;i++){
        float t=14+i*.842f;
        V k=w.on(p+r*routeX(t)+f*t,.787f);
        if(i<=5)k=k.top(p.y+.48f);
        if(k.y<1.34f)break;
        if(i){
            int n=max(2,int(ceilf(fabsf(last.y-k.y)/.221f)));
            V d=(k-last).top(0).unit(),across=d.right();
            float spacing=(k-last).top(0).len()/n;
            for(int j=0;j<n;j++){
                V c=mix(last,k,(j+.5f)/n);
                m.localBox(c.up(-1.746f),d,{3.981f,3.48f,spacing+.24f},heritage::rock);
                m.localBox(c.up(-.039f),d,{3.648f,.17f,spacing+.142f},Mat(0xcdb99c,Quay,2.37f));
            }
            for(float side:{-1.f,1.f}){
                V a=last+across*(side*1.879f);
                V b=k+across*(side*1.879f);
                m.plank(a,b,.33f,1.36f,lime);
                m.plank(a.up(.689f),b.up(.689f),.433f,.184f,parapet);
                if(i%4==1){
                    m.localBox(b.up(.341f),d,{.512f,1.53f,.512f},chalk);
                    m.localBox(b.up(1.179f),d,{.698f,.147f,.683f},port);
                    if((side<0)==(i%8==1)){
                        m.pole(b.up(1.26f),.63f,.296f,lamp(0xffad58,1.636f),7);
                        m.cone(b.up(1.86f),b.up(2.19f),.453f,.112f,tileGold,7);
                        m.warm(b.up(1.42f),.827f,5.97f);
                    }
                }
            }
        }
        last=k;
    }
    return last;
}
inline void approach(Mesh& m,const World& w,V p,V f,V base){
    V r=f.right();
    auto q=[&](float x,float z,float y=0){return p+r*x+f*z+Y*y;};
    // The small forecourt is supported on battered rubble and whitewash.
    auto walk=[&](float low,float high,float z,float lift,Mat finish){
        float width=high-low;
        V c=q((low+high)*.5f,z,lift);
        m.localBox(c-f*3.82f-Y*4.27f,f,{width,8.42f,7.74f},heritage::rock);
        m.localBox(c-f*3.61f,f,{width+.03f,.24f,7.73f},Mat(0xb4a496,Paving,1.83f));
        m.localBox(c.up(-.227f),f,{width,2.331f,.688f},finish);
        m.localBox(c.up(.877f),f,{width+.05f,.212f,.843f},parapet);
        m.localBox(c.up(1.038f),f,{width+.137f,.168f,.903f},lime);
        int n=max(1,int(width/4.15f));
        for(int i=0;i<n;i++){
            V t=c+r*((i+.5f)/n-.5f)*width+f*.401f;
            m.localBox(t.up(-1.84f),f,{.78f,6.412f,.453f},finish*.844f);
            m.localBox(t.up(1.408f),f,{.89f,.397f,.742f},port);
            m.panel(t.up(-.546f)+f*.256f,r*.411f,-Y*.68f,f,shade);
            m.localBox(t.up(1.74f),f,{.49f,.316f,.49f},gilt);
            if(i%2==0){
                m.panel(t.up(1.45f)+f*.437f,r*.582f,-Y*.25f,f,lamp(0xff9b3b,2.56f));
                m.warm(t.up(1.23f)+f*.78f,.79f,5.432f);
            }
        }
    };
    walk(-27.78f,-8.72f,23.37f,-.483f,lime);
    walk(-8.81f,7.593f,24.161f,-.49f,ochre);
    walk(12.38f,28.66f,23.91f,-.313f,lime);
    walk(-22.33f,-10.13f,28.97f,-2.96f,lime*.761f);
    walk(15.32f,23.26f,29.69f,-3.17f,lime*.793f);
    m.localBox(base.up(-3.547f),f,{9.66f,7.21f,7.41f},rock);
    m.localBox(base.up(-.697f),f,{9.83f,1.716f,7.66f},lime);
    m.localBox(base.up(.137f),f,{9.97f,.29f,7.847f},parapet);
    stupa(m,base.up(.277f),f,1.494f);
    m.warm(base+f*3.291f+Y*2.31f,1.09f,6.99f);
    w.clear(base,8.79f);
}
inline void alpineGarden(Mesh& m,const World& w,V origin,V f){
    Rng rng(9942035);
    V r=f.right();
    for(int pass=0;pass<2;pass++){
        m.batch(pass?Leaves:0);
        for(int i=0;i<(pass?3100:440);i++){
            float x=rng.r(-59,59),z=rng.r(16,79);
            V a=w.on(origin+r*x+f*z);
            if(a.y<-.33f)continue;
            float trail=fabsf(x-routeX(z)),edge=fabsf(x);
            if(z<24.61f && edge<30)continue;
            if(z<30.36f && edge>9.4f&&edge<24)continue;
            if(x<-26&&x>-43&&z<28.96f)continue;
            if(trail<3.02f&&z<53.64f)continue;
            if(fabsf(x+3.73f)<5.59f&&fabsf(z-53.574f)<4.67f)continue;
            float wet=noise(a.x*.103f,a.z*.081f);
            float moss=noise(x*.296f,z*.281f);
            float factor=sat(.91f*(min(edge,trail)-2.27f)/10.f + .15f);
            if(!pass){
                if(wet<.251f&&moss<.53f)continue;
                float width=rng.r(.98f,6.41f)*(.41f+.69f*factor);
                if(trail<4&&z<54)width=min(width,1.98f);
                int soil=wet>.47f?0:width>2.2f?2:1;
                V tint=soil==0?V{.927f,.983f,.82f}:V{.894f,.861f,.845f};
                field::rock(m,rng,a,w.norm(a),width,soil,tint*rng.r(.93f,1.076f));
                continue;
            }
            if(a.y<.117f||moss<.227f||wet<.26f)continue;
            float height=rng.r(.509f,2.91f)*(.61f+.491f*moss);
            int species=rng.i(7,11);
            if(rng.coin(.116f+.27f*factor)&&edge>6){
                height+=rng.r(1.3f,5.94f)*factor;
                species=(wet>.519f&&rng.coin(.688f))?rng.i(0,2):rng.i(3,6);
            }
            if(z<34&&edge<18)height=min(2.33f,height);
            V col=mix(rgb(0x26543c),rgb(0xad9f47),rng.r(.11f,.93f));
            if(species<3)col=mix(rgb(0x2e473c),rgb(0x596d5d),rng.r());
            wood::grow(m,species,a.up(-height*.129f),height,col,rng.r(.731f,1.181f),
                rng.r(164,218),rng.i(0,2),rng.r(-.11f,.11f));
        }
    }
}

