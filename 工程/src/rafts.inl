// Bamboo fishery on the Li. Everything below rides the same wave as the raft.
inline void cormorant(Mesh& m,V root,V f,float size,float turn){
    const Mat feather(0x252932),wing(0x2b3039),bone(0x8e7951),throat(0xb87a2f),ivory(0xd6c9a3);
    V r=f.right();
    auto q=[&](float x,float y,float z){return root+(r*x+f*z+Y*y)*size;};
    for(float k:{-1.f,1.f}){
        m.tube(q(.067f*k,.199f,-.062f),q(.059f*k,.011f,0),.021f*size,feather,6);
        m.ball(q(.059f*k,.009f,.038f),V{.048f,.012f,.073f}*size,bone,7,4,f);
    }
    m.ball(q(0,.221f,.018f),V{.134f,.165f,.246f}*size,feather,11,8,f);
    m.cone(q(0,.22f,-.112f),q(0,.121f,-.402f),.091f*size,.03f*size,feather,8);
    for(float k:{-1.f,1.f}){
        m.ball(q(.087f*k,.216f,-.011f),V{.067f,.118f,.218f}*size,wing,9,6,f);
        for(int j=0;j<4;j++){
            V a=q(.093f*k,.147f+.04f*j,-.117f);
            m.cone(a,a-(f*.191f+Y*.073f)*size,.048f*size,.004f*size,feather,5);
        }
    }
    V look=(f*cosf(turn)+r*sinf(turn)).unit();
    V a=q(0,.284f,.194f),b=q(0,.421f,.213f),c=q(0,.586f,.144f),d=c+look*.075f*size+Y*.112f*size;
    m.cone(a,b,.098f*size,.067f*size,feather,8);
    m.cone(b,c,.066f*size,.048f*size,feather,8);
    m.cone(c,d,.049f*size,.054f*size,wing,7);
    m.ball(d,V{.061f,.067f,.089f}*size,feather,10,6,look);
    m.ball(d+look*.053f*size-Y*.036f*size,V{.045f,.037f,.075f}*size,throat,9,5,look);
    V beak=d+look*.173f*size;
    m.cone(d+look*.04f*size,beak,.029f*size,.014f*size,ivory,8);
    m.cone(beak,beak-Y*.03f*size,.016f*size,.004f*size,bone,5);
    for(float k:{-1.f,1.f})m.orb(d+(look*.047f+look.right()*k*.046f+Y*.016f)*size,.009f*size,Mat(0x829971),6,4);
}
inline void raft(Mesh& m,V p,V f,float scale,bool canopy){
    auto start=m.verts.size();
    // A little under half a culm of draught, including the crest of the bob.
    p.y-=.064f*scale;
    V r=f.right();
    auto at=[&](float x,float y,float z){return p+(r*x+f*z+Y*y)*scale;};
    auto size=[&](float r){return r*scale;};
    Rng g(hash(int(fabsf(p.x*5732.f))));
    const Mat lash(0x4c3326,Basketwork,.271f,0),rim(0xb99767,Basketwork,.945f,.1f);
    const Mat wood(0x864727,OldTimber,1.88f),dark(0x482d1c,OldTimber,1.22f);
    for(int j=-5;j<=5;j++){
        float u=j*.184f;
        float lean=.023f*fabsf(float(j));
        float at0=g.r(-4.19f,-4.028f)+lean;
        V a=at(u,.091f,at0),b=at(u,.068f,3.58f-lean),c=at(u,.164f,4.19f),d=at(u,.389f,4.82f-lean);
        Mat cane=Mat(mix(rgb(0x785531),rgb(0xc39353),g.r()),Basketwork,.828f,.1f);
        m.tube(a,b,size(.093f),cane,10);m.tube(b,c,size(.092f),cane,9);m.tube(c,d,size(.085f),cane,9);
        m.tube(a,a-f*size(.013f),size(.068f),dark,9);m.tube(d,d+f*size(.012f),size(.06f),dark,9);
        for(float z=at0+g.r(.097f,.645f);z<3.62f;z+=g.r(.659f,.888f)){
            V q=at(u,.081f,z);
            m.tube(q,q+f*size(.025f),size(.097f),rim,8,false);
        }
    }
    for(float z:{-3.706f,-1.4f,.802f,3.537f}){
        m.tube(at(-1.087f,.194f,z),at(1.087f,.194f,z),size(.064f),dark,8);
        for(float x:{-.921f,-.549f,0.f,.549f,.921f}){
            m.tube(at(x-.063f,.125f,z-.112f),at(x+.045f,.268f,z),size(.022f),lash,5,false);
            m.tube(at(x+.045f,.268f,z),at(x-.063f,.124f,z+.111f),size(.022f),lash,5,false);
        }
    }
    // Oil lamp suspended by its bail. Both frame and chimney come from the
    // same source, share a transform and move with the lashings and hull.
    V post=at(.72f,.129f,-3.61f),hook=at(.226f,1.948f,-3.66f);
    m.pole(post,size(1.886f),size(.049f),wood,7);
    m.tube(hook,at(.841f,1.941f,-3.61f),size(.043f),wood,7);
    m.tube(hook,at(.72f,1.647f,-3.61f),size(.028f),rim,6);
    V lampBase=hook.up(-size(.857f));
    field::put(m,field::Hurricane,lampBase,(r-f*.38f).unit(),{0,size(.872f),0});
    m.warm(lampBase.up(size(.28f)),3.66f,5.113f*scale);
    // Wicker creel and a separate braided rim. Leave a dark interior.
    auto creel=[&](float x,float z,float h){
        V base=at(x,.162f,z),top=base.up(size(h));
        Mat ochre(0xb28553,Basketwork,.329f,0);
        m.cone(base,top,size(h*.448f),size(h*.56f),ochre,15,false);
        m.cone(base,top.up(size(-.06f)),size(h*.417f),size(h*.506f),dark,15,true);
        m.ring(top,Y,size(h*.54f),size(.028f),rim,15,5);
        m.ring(base.up(size(.062f)),Y,size(h*.467f),size(.02f),lash,15,4);
    };
    if(canopy){
        for(float x:{-.973f,.973f})for(float z:{-3.1f,.807f}){
            m.pole(at(x,.17f,z),size(1.421f),size(.048f),pole,7);
            m.tube(at(x,1.127f,z),at(x,1.488f,z>0?z-.413f:z+.46f),size(.038f),rim,6);
        }
        for(int k=0;k<9;k++){
            float z=-3.13f+.461f*k;
            m.localBox(at(0,.286f,z),f,V{1.742f,.111f,.44f}*scale,wood*g.r(.77f,1.162f));
        }
        for(float z:{-2.133f,-.81f,.251f}){
            m.localBox(at(0,.613f,z),f,V{1.751f,.112f,.324f}*scale,wood);
            for(float x:{-.659f,.659f})m.pole(at(x,.296f,z),size(.312f),size(.067f),dark,6);
        }
        creel(.49f,-3.404f,.415f);
        const Mat mat(0xb36d36,Basketwork,1.271f,.2f);
        auto stripe=[&](float t,float z){
            float w=.019f*sinf(8.71f*z)+.013f*sinf(3.33f*z+t*3.97f);
            return at(1.179f*sinf(t),1.245f+(.711f+w)*cosf(t),z);
        };
        for(int j=0;j<17;j++){
            float a=-1.526f+3.052f*j/17,b=a+3.052f/17;
            V n=(Y*cosf(a)+r*.717f*sinf(a)).unit();
            for(int k=0;k<8;k++){
                float z=-3.285f+.539f*k,Z=z+.539f;
                m.face(stripe(a,z),stripe(a,Z),stripe(b,Z),stripe(b,z),n,mat,{z*.817f,a*.769f},{Z*.817f,b*.769f});
            }
            for(float z:{-3.282f,-2.31f,-.963f,.274f,1.026f})
                m.tube(stripe(a,z),stripe(b,z),size(.036f),dark,6,false);
        }
        for(float s:{-1.f,1.f}){
            m.tube(stripe(s*1.526f,-3.33f),stripe(s*1.526f,1.082f),size(.051f),wood,7);
            for(float z:{-3.1f,.8f})m.tube(at(s*.983f,.166f,z),stripe(s*1.46f,z),size(.034f),lash,6);
        }
        m.warm(at(0,1.23f,-1.31f),1.083f,2.98f*scale);
    }else{
        creel(.13f,-.213f,.714f);creel(-.56f,.193f,.406f);
        for(float x:{-.882f,.88f}){
            V head=(f*.614f+r*(x*.882f)).unit();
            m.tube(at(x,.247f,-2.48f),at(x,.247f,-1.066f),size(.071f),wood,8);
            for(float z:{-2.387f,-1.156f})m.pole(at(x,.087f,z),size(.187f),size(.048f),dark,7);
            cormorant(m,at(x,.312f,x>0?-1.661f:-2.132f),head,size(1.109f),x>0?.51f:-.714f);
        }
    }
    V aim=((-p).top(0).unit()*.891f+f*.376f).unit();
    heritage::ferryman(m,at(-.068f,.146f,2.121f),aim,size(1.053f),canopy||p.z>109);
    // Long, rested scull on the far side of the bundle.
    V from=at(-1.923f,-.411f,-1.391f),oar=at(-.771f,.637f,3.413f);
    m.tube(from,oar,size(.039f),rim,7);
    m.cone(from,mix(from,oar,.172f),size(.103f),size(.046f),wood,8);
    m.pole(at(-.973f,.15f,2.61f),size(.358f),size(.049f),dark,7);
    m.floating(start,p,f,4.22f*scale,.383f);
}
