// Fine detail is generated from a second seed so it never changes the
// established street plan or closes a gap between the waterside blocks.
inline void shutters(Mesh& m,V c,V n,float w,float h,bool lit,Mat glass,bool deep=true){
    V s=n.right();
    Mat wood=timber*(lit?.936f:.738f);
    m.localBox(c,n,{w+.177f,h+.162f,.171f},wood);
    m.panel(c+n*.092f,s*w,-Y*h,n,lit?glass:Mat(0x57788b,Lattice,1,.0f));
    m.localBox(c-Y*(h*.5f+.066f)+n*.061f,n,{w+.38f,.131f,.319f},wood);
    if(!deep)return;
    m.localBox(c+Y*(h*.5f+.063f)+n*.054f,n,{w+.311f,.117f,.241f},timber);
    m.localBox(c+n*.106f,n,{.077f,h+.02f,.087f},timber);
    if(!lit){
        m.localBox(c+n*.113f+Y*(h*.238f),n,{w,.069f,.086f},timber);
        m.localBox(c+n*.113f-Y*(h*.269f),n,{w,.069f,.086f},timber);
    }
}
inline void porch(Mesh& m,V p,V f,float w,bool raised,Rng& g){
    V r=f.right();
    float depth=g.r(.904f,1.418f),span=w*g.r(.623f,.893f);
    V top=p+Y*(raised?3.064f:2.882f);
    for(float k:{-1.f,1.f}){
        V v=top+r*(k*span*.473f)+f*(depth*.847f);
        m.pole(v.top(p.y),v.y-p.y-.194f,.101f,timber,6);
        m.pole(v.top(p.y),.446f,.163f,ridge,6);
        m.plank(v.up(-.291f),v.up(-.777f)-f*.57f,.113f,.13f,timber);
        m.plank(v.up(-.311f),v.up(-.769f)-r*(.439f*k),.097f,.118f,timber);
    }
    V a=top-r*(span*.53f),b=top+r*(span*.53f);
    V fall=f*(depth+.183f)-Y*.365f;
    m.quad(a,b,b+fall,a+fall,tile,(Y+f*.271f).unit());
    m.plank(a+fall,b+fall,.161f,.137f,ridge);
    m.plank(a+fall-Y*.159f-f*.247f,b+fall-Y*.159f-f*.247f,.154f,.221f,timber);
    if(g.coin(.767f)){
        V c=top+fall-Y*.531f-f*.06f;
        lanterns(m,c-r*span*.547f,c+r*span*.547f,g.coin()?2:3,.246f);
    }
    V gate=p+f*.139f;
    m.localBox(gate.up(1.127f),f,{1.721f,2.247f,.184f},timber*.733f);
    for(float k:{-1.f,1.f}){
        V leaf=gate+r*(k*.391f)+f*.118f;
        m.localBox(leaf.up(.61f),f,{.726f,1.152f,.079f},timber);
        m.panel(leaf.up(1.608f)+f*.042f,r*.657f,-Y*.889f,f,screen(0xffbc67,g.r(.691f,1.461f)));
        m.orb(leaf+Y*.861f-r*(k*.229f)+f*.079f,.058f,{0xb67d37,Gilt},6,3);
    }
    m.localBox(gate.up(.121f)+f*.13f,f,{2.114f,.235f,.813f},rock);
    m.warm(gate+f*.426f+Y*1.76f,.78f,3.69f);
}
// Ceramic vats and low shrubs break up the edge of the pedestrian lanes.
inline void pot(Mesh& m,Rng& g,V p,float h,bool untrimmed=false){
    float size=h*g.r(.14f,.236f),y=h*.224f;
    Mat clay(g.coin()?0x605951:0x955b3c,Carved,1.6f);
    m.cone(p,p.up(y),size*.662f,size,clay,10);
    m.pole(p.up(y*.83f),y*.17f,size*1.11f,clay,10);
    m.pole(p.up(y*.89f),y*.139f,size*.87f,Mat(0x352d21,OldTimber),8);
    m.batch(Leaves);
    V c=p.up(y*.73f);
    int tree=untrimmed?5:g.i(8,11);
    wood::grow(m,tree,c,h,mix(rgb(0x414f21),rgb(0x7b892e),g.r()),g.r(.654f,.93f),
                 atan2f(-p.x,-p.z)/Rad+g.r(-15,15),1,g.r(-.093f,.087f));
    m.batch();
}
inline void waterLilies(Mesh& m,Rng& g,V c,V axis,float w,float d,int count){
    for(int j=0;j<count;j++){
        V r=axis.right();
        float a=g.r(-1,1),b=g.r(-1,1);
        if(a*a+b*b>1)continue;
        V center=c+axis*(a*w)+r*(b*d);
        float heading=g.r(0,Tau),radius=g.r(.144f,.351f),lift=g.r(.025f,.156f);
        float order=g.r(.64f,1.14f);
        Mat leaf(mix(rgb(0x3b5d36),rgb(0x869439),g.r()),Canvas,1);
        V stem=center.up(lift);
        auto q=[&](int i){
            float u=heading+.094f+i*.598f;
            return stem+V{radius*cosf(u),radius*(.16f+.097f*sinf(4*u)+.067f*sinf(7*u)),order*radius*sinf(u)};
        };
        for(int k=0;k<10;k++){
            V side=q(k),next=q(k+1);
            m.tri(stem,side,next,leaf,(Y+(stem-side)*.86f).unit());
        }
        if(g.coin(.102f)){
            V bud=stem.up(g.r(.198f,.431f));
            m.tube(center,bud,.019f,leaf,4,false);
            for(int k=0;k<7;k++){
                m.cone(bud,bud+dir(k*51.f)*.099f+Y*g.r(.135f,.212f),.063f,.019f,
                      Mat(k%3?0xed9aaf:0xffdbbc,Canvas),5,false);
            }
        }
    }
}
