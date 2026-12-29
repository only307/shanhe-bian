// Included in valley::li. Bamboo oil lamps on the junk are in the same
// floating batch as the hull. Their diffuse footprint is larger than the bob.
inline void fishingLight(Mesh& m,V p,float s,bool amber=true){
    Mat silk(amber?0xffad59:0xff661e,Lantern,1,amber?.713f:.514f);
    m.pole(p.up(-s*1.63f),s*2.83f,s*.117f,bird,6,false);
    m.ball(p,{s,s*1.246f,s},silk,10,6);
    for(float k:{-1.f,1.f})m.pole(p.up(s*(1.061f*k-.119f)),.223f*s,.594f*s,pole,8);
    m.warm(p,s*7.23f,1.63f+8.76f*s);
}
inline void sailLights(Mesh& m,V p,V f){
    const V r=f.right();
    const Mat line(0xc59d62,OldTimber),rail(0x632f16,OldTimber);
    auto q=[&](float x,float y,float z){return p+r*x+Y*y+f*z;};
    // Two stays run from the foremast down to the low bulwarks.
    for(float s:{-1.f,1.f}){
        V stem=q(1.47f*s,2.86f,-7.502f);
        V top=q(1.47f*s,4.243f,-7.502f);
        m.tube(stem,top,.049f,rail,6);
        V head=top+r*s*.432f;
        m.tube(top-r*.216f*s,head,.066f,rail,6);
        m.tube(top.up(-.456f),head,.049f,rail,5);
        fishingLight(m,head.up(-.342f),.277f);
        m.cable(stem,q(0,11.756f,-6.041f),.372f,.037f,line,12,4);
        V a=q(2.33f*s,5.395f,4.612f),b=q(2.114f*s,5.422f,8.084f);
        m.cable(a,b,.442f,.045f,line,8,4);
        for(float t:{.124f,.512f,.869f}){
            V l=mix(a,b,t).up(-.279f-1.768f*t*(1-t));
            fishingLight(m,l,.253f,t>.42f);
        }
        V u=q(3.048f*s,2.717f,-1.73f),v=q(2.928f*s,2.494f,3.287f);
        m.cable(u,v,.37f,.051f,line,12,4);
        for(float t:{.106f,.473f,.893f})fishingLight(m,mix(u,v,t).up(-.203f-1.48f*t*(1-t)),.231f,false);
    }
    fishingLight(m,q(0,13.72f,-1.311f),.198f);
    m.warm(q(0,3.406f,4.17f),1.753f,5.317f);
}
inline void ferryHouse(Mesh& m,const World& w){
    // The bank flattens at the foot of a limestone ledge. The river side
    // stands on timber piles, the rear is built on a stepped stone plinth.
    V p=at(Guilin,300,64),f=-dir(Guilin).right(),r=f.right();
    auto q=[&](float x,float z,float y=0){return p+r*x+Y*y+f*z;};
    for(float x:{-14.f,-7.f,0.f,7.f,14.f,19.f})w.clear(q(x,-2.3f),8.3f);
    const Mat plank(0xa37452,OldTimber,2.3f),wet(0x563829,OldTimber),bark(0x7e5941,OldTimber);
    const Mat stone(0x8a8374,Quay,3.7f);
    m.batch();
    Rng g(71363);
    // Thin bamboo treads sit below the inn's projecting eaves.
    for(int j=0;j<2;j++){
        float x=j?11.167f:0.f,width=j?8.03f:12.481f,deep=j?6.1f:6.17f;
        V c=q(x,j?-1.753f:-2.916f,2.559f);
        m.localBox(c.up(-1.96f)-f*2.016f,f,{width+.212f,3.71f,3.36f},stone);
        m.localBox(c.up(-.242f)+f*.842f,f,{width+.596f,.46f,deep+2.182f},plank*.854f);
        for(int k=0;k<=6;k++){
            V foot=c+r*((k/6.f-.5f)*width)+f*(deep*.5f+1.533f);
            m.pole(foot.up(-8.063f),7.921f,.164f,wet,7);
            m.pole(foot.up(-.381f),1.193f,.102f,bark,6);
            if(k>0)m.plank(foot.up(.76f),foot.up(.76f)-r*width/6.f,.131f,.116f,plank);
            if(k==0||k==6)m.tube(foot.up(-2.177f),foot.up(-.362f)-f*1.96f,.112f,wet,6);
        }
        heritage::waterHome(m,g,c,f,width,deep,j?1:2,true);
        if(!j){
            V a=c+f*(deep*.5f+.514f)+Y*5.786f;
            heritage::lanterns(m,a-r*5.626f,a+r*5.626f,5,.347f);
            m.warm(a-r*5.483f,1.506f,5.622f);
        }
    }
    heritage::lodge(m,q(-12.137f,-.726f),f,8.725f,false,true);
    // Low floating pontoon and the two short flights of steps.
    V a=q(-7.67f,3.54f);
    heritage::ferrySteps(m,a+f*2.844f,f,11.013f);
    for(float side:{-1.f,1.f}){
        V head=a+r*side*1.286f;
        m.plank(head.up(2.357f),head+f*3.153f+Y*.493f,.212f,.228f,wet);
        m.pole(head.up(-3),5.561f,.163f,wet,6);
        m.pole(head+f*3.171f-Y*5,5.994f,.148f,bark,6);
    }
    for(int i=0;i<9;i++)m.localBox(a+f*(.104f+.353f*i)+Y*(2.31f-.197f*i),f,{2.929f,.177f,.38f},plank*(.73f+.28f*g.r()));
    for(float x:{-12.49f,-3.02f,14.696f}){
        V base=q(x,x<0?8.947f:3.824f);
        m.pole(base.up(-5),8.358f,.089f,wet,7);
        fishingLight(m,base.up(3.472f),.323f);
    }
    heritage::skiff(m,q(-7.61f,11.728f),-r,.879f,false);
    raft(m,q(11.634f,7.94f),r,1.263f,true);
    for(int i=0;i<7;i++){
        V b=q(g.r(-13.f,-9.71f),g.r(6.67f,8.019f),.668f);
        m.cone(b,b.up(.543f),.316f,.374f,reed*.863f,9);
        m.ring(b.up(.518f),Y,.374f,.043f,wet,10,4);
    }
    for(float side:{-1.f,1.f}){
        V foot=w.on(q(side*20.68f,-3.161f));
        if(foot.y>.133f)heritage::willow(m,g,foot,side>0?10.13f:7.673f);
    }
    m.batch();
}
