// Landing places on the southern bank of the Li, between the canal houses
// and the limestone hills. Distances use the actual local frames of the
// existing dwellings. Treads and side walls extend below the sloping bed.
namespace landing {
struct Builder {
    Mesh& m;
    const World& w;
    V centre,f,r;
    Rng g;
    const Mat flagstone{0xaaa496,Slate},blue{0x777974,Quay},edge{0xbbb39f,Quay},
        rail{0x635041,OldTimber},oak{0x87654a,OldTimber};
    V q(float x,float z,float y)const{return centre.top(y)+r*x+f*z;}
    void stone(V middle,V front,float width,float depth,Mat face,float under=0){
        float lo=1.e4f;
        for(int x=-1;x<=1;x++)for(int z=-1;z<=1;z++){
            V p=middle+front*(z*depth*.51f)+front.right()*(x*width*.51f);
            lo=min(lo,w.height(p));
        }
        // A wide block also anchors the whole flight below its waterline.
        float bottom=min(middle.y-.241f,min(lo-.41f,under));
        m.localBox(middle.top((middle.y+bottom)*.5f-.033f),front,
            {width,middle.y-bottom-.066f,depth},face);
        m.localBox(middle.up(-.076f),front,{width+.071f,.153f,depth+.039f},flagstone*g.r(.84f,1.16f));
    }
    // The pale projecting nosing catches the light above the darker riser.
    void run(V start,V way,float span,float target,int count,float width,bool rim){
        float tread=span/count,rise=(start.y-target)/count;
        for(int i=0;i<count;i++){
            V head=start+way*((i+.5f)*tread)-Y*(rise*(i+1));
            stone(head,way,width,tread,blue*g.r(.74f,1));
            m.localBox(head+way*(tread*.5f)-Y*.058f,way,{width+.037f,.087f,.082f},edge*g.r(.91f,1.04f));
            for(float s:{-1.f,1.f}){
                V e=head+way.right()*(s*(width*.5f+.149f));
                stone(e.up(.157f),way,.294f,tread,blue*g.r(.756f,.914f));
                if(rim&&(i==0||i==count/2||i==count-1)){
                    m.localBox(e.up(.47f),way,{.263f,.712f,.284f},blue);
                    m.localBox(e.up(.812f),way,{.334f,.133f,.354f},edge);
                    m.orb(e.up(.941f),.111f,flagstone,7,4);
                }
            }
        }
    }
    void parapet(V a,V b,bool wood){
        int n=max(1,int(ceilf((b-a).len()/1.96f)));
        V d=(b-a).top(0).unit();
        for(int i=0;i<=n;i++){
            V c=mix(a,b,i/float(n));
            m.localBox(c.up(.381f),d,{.173f,.819f,.173f},wood?rail:blue);
            m.localBox(c.up(.822f),d,{.229f,.103f,.229f},wood?oak:edge);
            if(!wood)m.orb(c.up(.906f),.092f,flagstone,7,4);
        }
        m.plank(a.up(.704f),b.up(.704f),.112f,.129f,wood?oak:edge);
        m.plank(a.up(.197f),b.up(.197f),.103f,.136f,wood?rail:blue);
    }
    void tie(V c){
        // Twin shoulders leave an opening through which to pass a line.
        m.localBox(c.up(.161f),f,{.448f,.346f,.311f},blue);
        for(float s:{-1.f,1.f})m.localBox(c.up(.471f)+r*(s*.139f),f,{.147f,.356f,.235f},blue);
        m.localBox(c.up(.697f),f,{.491f,.144f,.351f},flagstone);
    }
    void jetty(V c,float width,float depth){
        const Mat wet(0x574232,OldTimber);
        int n=int(ceilf(depth/.271f));
        for(int i=0;i<n;i++)
            m.localBox(c+f*((i+.5f)*depth/n-.5f*depth)-Y*.055f,f,{width,.112f,depth/n-.012f},oak*g.r(.77f,1.17f));
        for(float side:{-1.f,1.f}){
            V t=c+r*(side*(width*.5f-.201f));
            m.localBox(t.up(-.202f),f,{.189f,.216f,depth},rail);
            for(float z:{-.37f,.37f}){
                V u=t+f*(depth*z);
                float bottom=w.height(u)-.524f;
                m.pole(u.top(bottom),u.y-bottom+.641f,.145f,wet,8);
                m.pole(u.up(.468f),.071f,.162f,oak,8);
            }
        }
    }
    void terrace(float w0,float depth,float top,bool wood,float start,float end){
        float rear=3.471f,mid=(rear+depth)*.5f;
        int n=int(ceilf(w0/1.42f));
        for(int j=0;j<n;j++){
            float x=(j+.5f)*w0/n-w0*.5f;
            V block=q(x,mid,top-.001f*(j%3));
            stone(block,f,w0/n-.013f,depth-rear,blue*g.r(.77f,.93f));
        }
        V a=q(-w0*.5f+.208f,depth-.182f,top),b=q(w0*.5f-.208f,depth-.182f,top);
        if(start>-w0*.5f+.616f)parapet(a,q(start,depth-.182f,top),wood);
        if(end<w0*.5f-.616f)parapet(q(end,depth-.182f,top),b,wood);
        for(V corner:{a,b})parapet(corner-f*.177f,corner-f*(depth-2.531f),wood);
    }
    // The plinths retain a strip of natural shore between the two flights.
    void fringe(){
        Rng bank(16752);
        auto plant=[&](float x,float z){return w.on(q(x,z,0));};
        for(int k=0;k<40;k++){
            float x=k<27?bank.r(-14.6f,-4.97f):bank.r(2.4f,9.75f);
            float z=bank.r(5.5f,7.19f);
            V p=plant(x,z);if(p.y<-.25f)continue;
            float width=bank.r(.313f,.874f)*(k%4==0?1.73f:1);
            field::rock(m,bank,p,w.norm(p),width,k%3,V{.724f,.748f,.703f});
        }
        m.batch(Leaves);
        for(int k=0;k<18;k++){
            float x=k<11?bank.r(-14.75f,-5.1f):bank.r(2.72f,9.914f);
            V p=plant(x,bank.r(5.32f,6.79f));
            if(p.y>=-.21f)groves::reedGroup(m,bank,w,p,bank.r(.6f,1.35f));
        }
        for(int k=0;k<33;k++){
            float x=k<29?bank.r(-14.74f,-5.16f):bank.r(5.51f,8.21f);
            V p=plant(x,bank.r(1.637f,5.917f));
            float h=bank.r(.53f,1.756f);
            if(k%6==0)h*=1.67f;
            if(p.y<.065f)continue;
            V hue=mix(rgb(0x344637),rgb(0xa5a444),bank.r());
            wood::grow(m,bank.i(7,11),p.up(-.124f*h),h,hue,bank.r(.97f,1.16f),
                atan2f(-p.x,-p.z)/Rad+bank.r(-11,11),1,bank.r(-.148f,.15f));
        }
        m.batch();
    }
    void build(int house){
        float y=centre.y+.016f;
        if(house==1){
            terrace(9.843f,4.87f,y,false,-1.922f,1.922f);
            run(q(0,4.87f,y),f,3.93f,2.978f,13,3.06f,true);
            stone(q(0,9.373f,2.976f),f,3.83f,1.153f,blue);
            run(q(0,9.948f,2.976f),f,3.90f,.422f,13,2.457f,true);
            stone(q(0,14.458f,.419f),f,4.19f,1.277f,blue);
            tie(q(1.768f,14.421f,.42f));tie(q(-1.768f,14.421f,.42f));
            // The double-tiered landing leaves the channel to the raft open.
            for(int j=0;j<4;j++)stone(q(0,15.25f+.297f*j,.246f-.181f*j),f,2.119f,.306f,blue);
            heritage::pot(m,g,q(3.15f,3.946f,y),1.53f);
            heritage::pot(m,g,q(-3.352f,3.955f,y),1.96f,true);
            for(float s:{-1.f,1.f}){
                V p=q(3.48f*s,4.431f,y);
                m.pole(p,2.271f,.078f,rail,6);
                m.plank(p.up(2.27f),p.up(2.27f)+f*.531f,.078f,.071f,rail);
                m.pole(p.up(1.913f)+f*.456f,.373f,.025f,rail,5);
                fishingLight(m,p.up(1.791f)+f*.456f,.186f,false);
            }
            fringe();
        }else if(house==2){
            terrace(9.651f,5.023f,y,true,-3.937f,-1.064f);
            run(q(-2.51f,5.023f,y),f,4.38f,2.393f,14,1.77f,false);
            stone(q(-2.51f,10.443f,2.391f),f,2.284f,2.117f,blue);
            parapet(q(-1.537f,9.625f,2.39f),q(-1.537f,11.253f,2.39f),true);
            parapet(q(-1.69f,11.339f,2.39f),q(-3.466f,11.339f,2.39f),true);
            run(q(-3.671f,10.443f,2.39f),-r,3.324f,.423f,11,1.415f,false);
            stone(q(-7.746f,10.443f,.424f),f,1.521f,2.21f,blue);
            tie(q(-8.14f,9.794f,.425f));
            jetty(q(-7.43f,12.84f,.407f),2.088f,2.64f);
            heritage::pot(m,g,q(.97f,4.136f,y),1.674f);
            heritage::pot(m,g,q(1.49f,4.236f,y),.934f);
        }else if(house==3){
            terrace(8.67f,4.876f,y,true,4.18f,4.19f);
            heritage::pot(m,g,q(-3.14f,4.077f,y),1.498f,true);
        }
    }
};
inline void steps(Mesh& m,const World& w,V p,V f,int n){
    Builder{m,w,p,f,f.right(),Rng(448211+n)}.build(n);
}
}
