// Part of heritage.hpp. Geometry is built in waterway coordinates, then
// bent along the original centreline together with the wharf and lanterns.
inline void waterfront(Mesh& m,Rng& g,V p,V front,float w,float d){
    const Mat wall(0x857e71,Quay),slab(0x999383,Slate),cap(0xb5afa3,Quay);
    V side=front.right();
    int n=int(ceilf(d/2.9f));
    for(int j=0;j<n;j++){
        V a=p+front*(d*(j/float(n)-.5f)),b=a+front*(d/n);
        V r=side*(w*.5f),c=side*(w*.5f+.163f);
        m.quad(a-c+Y*2.28f,b-c+Y*2.28f,b+c+Y*2.28f,a+c+Y*2.28f,slab,Y);
        for(float k:{-1.f,1.f}){
            V x=a+r*k,y=b+r*k;
            m.quad(x.up(2.211f),y.up(2.211f),y.up(-1.06f),x.up(-1.06f),wall,side*k);
            m.plank(x.up(2.17f),y.up(2.17f),.409f,.219f,cap);
            if(k>0&&(j==0||j==n-1)){
                V e=j==0?a:b;
                m.quad(e-r+Y*2.21f,e+r+Y*2.21f,e+r-Y,e-r-Y,wall,front*(j==0?-1.f:1.f));
                m.plank(e-c+Y*2.164f,e+c+Y*2.164f,.431f,.219f,cap);
            }
        }
    }
    // Courses are interrupted by a run of differently weathered capstones.
    for(float k:{-1.f,1.f}){
        V base=p+front*(.501f*d*k);
        int nc=int(w/1.16f);
        for(int j=0;j<nc;j++){
            V c=base+side*(((j+.5f)/nc-.5f)*w);
            float high=g.r(.21f,.254f);
            m.localBox(c.up(1.88f),front,{w/nc-.018f,high,.19f},rock*g.r(.79f,1.23f));
            if(j%9==0){
                m.pole(c.up(-.62f)+front*(k*.232f),2.73f,.181f,Mat(0x544030,OldTimber),6);
            }
        }
    }
}
inline void stairs(Mesh& m,V p,V f,float width,int n=9){
    V r=f.right();
    for(int j=0;j<n;j++){
        float top=2.263f-2.764f*j/(n-1);
        V k=p+f*(.463f*j+.177f);
        m.localBox(k.up(.5f*top-.55f),f,{width,top+1.10f,.507f},rock*(.81f+.14f*sin(.74f*j)));
        m.localBox(k.up(top-.081f),f,{width+.043f,.166f,.568f},rock*1.111f);
        if(j==0||j==n/2||j==n-2)for(int i:{-1,1}){
            V q=k+r*float(i)*(width*.526f);
            m.pole(q.up(-.66f),top+1.302f,.209f,rock,8);
            m.orb(q.up(top+.716f),.19f,rock,8,4);
        }
    }
}
inline void lodge(Mesh& m,V bank,V f,float width,bool enclosed,bool lamps=true){
    V r=f.right();
    float deep=enclosed?4.83f:3.288f,top=2.251f;
    V middle=bank+f*(deep*.5f-.77f);
    int n=max(2,int(width/2.146f));
    const Mat teak(0x553321,OldTimber),red(0x833c25,OldTimber);
    m.localBox(middle.up(top-.216f),f,{width+.24f,.416f,deep},teak);
    for(int k=0;k<=n;k++){
        V b=middle+r*((k/float(n)-.5f)*(width-.223f));
        for(float a:{-1.f,1.f}){
            V q=b+f*(a*(deep*.5f-.206f));
            m.pole(q.up(-.574f),2.66f,.153f,teak,7,false);
            m.pole(q.up(1.698f),.61f,.194f,teak,7,false);
            m.pole(q.up(top),2.922f,.116f,red,7,false);
            m.pole(q.up(top),.24f,.176f,rock,7);
            if(a>0){
                m.plank(q.up(4.331f),q.up(5.281f)-f*.86f,.118f,.11f,red);
                m.plank(q.up(4.751f),q.up(5.118f)+f*.493f,.118f,.11f,red);
            }
        }
        m.plank(b.up(1.823f)-f*(deep*.528f),b.up(1.823f)+f*(deep*.528f),.217f,.231f,teak);
        if(k==n)continue;
        float span=(width-.223f)/n;
        V front=b+r*(span*.5f)+f*(deep*.5f-.31f);
        if(enclosed){
            m.localBox(front.up(3.714f),f,{span,2.814f,.171f},teak);
            float level=.94f+.41f*cosf(k*12.11f+bank.x);
            m.panel(front.up(3.77f)+f*.089f,r*(span-.207f),-Y*1.667f,f,screen(0xffb95f,level));
            m.localBox(front.up(3.13f)+f*.127f,f,{span,.102f,.141f},red);
            m.warm(front.up(3.77f)+f*.283f,.977f*level,4.82f);
        }else{
            m.localBox(front.up(2.65f),f,{span,.126f,.458f},teak);
            for(int j=-2;j<=2;j++)m.pole(front+r*(span*.165f*j)+Y*2.261f,.738f,.049f,red,4,false);
            m.localBox(front.up(3.02f),f,{span,.095f,.133f},red);
        }
    }
    for(float side:{-1.f,1.f}){
        V q=middle+r*(width*.5f*side);
        if(enclosed){
            m.localBox(q.up(3.641f),f,{.097f,2.807f,deep-.51f},teak);
            m.panel(q.up(3.681f)+r*(side*.054f),f*(deep-.96f),-Y*1.293f,r*side,screen(0xffaa4f,.754f));
        }
        m.localBox(middle.up(4.932f)+f*side*(deep*.5f-.107f),f,{width+.17f,.271f,.212f},teak);
    }
    roof(m,middle.up(5.036f),f,width+1.33f,deep+1.27f,enclosed?1.818f:1.387f,tile,true,width*.311f);
    if(lamps){
        V p=middle.up(4.294f)+f*(deep*.5f+.409f);
        lanterns(m,p-r*.49f*width,p+r*.49f*width,max(2,n-1),.288f);
    }
}
inline void ferrySteps(Mesh& m,V p,V f,float w){
    V side=f.right();
    Mat old(0x836044,OldTimber);
    m.localBox(p.up(.52f)+f*1.43f,f,{w,.27f,2.997f},old);
    for(float k:{-1.f,0.f,1.f})for(float v:{.266f,2.73f}){
        V a=p+f*v+side*k*(w*.477f);
        m.pole(a.up(-.67f),1.927f,.124f,timber,6);
        m.pole(a.up(1.034f),.107f,.142f,old*1.31f,7);
        if(k==0||v<2)continue;
        m.cable(a.up(.961f),p+f*2.73f+Y*.951f,.304f,.042f,old,8,4);
    }
}
inline void bankGarden(Mesh& m,Rng& g,V p,V front,float width,float height){
    V r=front.right();
    m.batch();
    int n=int(width*2.31f);
    for(int j=0;j<n;j++){
        V x=p+r*g.r(-.5f,.5f)*width+front*g.r(.039f,1.21f);
        float w=g.r(.36f,1.238f);
        field::rock(m,g,x.up(-.028f),Y,w,0,mix(V{.64f,.729f,.667f},white,g.r()));
    }
    m.batch(Leaves);
    for(int j=0;j<int(width*2.66f);j++){
        V root=p+r*g.r(-.5f,.5f)*width+front*g.r(.12f,1.67f);
        int id=g.coin(.643f)?7:g.i(8,11);
        float h=g.r(.611f,1.26f)*height;
        wood::grow(m,id,root.up(-.11f),h,mix(rgb(0x53652d),rgb(0x9f9943),g.r()),id==7?.491f:.924f,
                   atan2f(-root.x,-root.z)/Rad+g.r(-23,23),1);
    }
    m.batch();
}


inline void corridor(Mesh& m,V p,V axis,float span,float width){
    V r=axis.right();
    arch(m,p,axis,span,width,2.86f);
    float rise=5.17f;
    V top=p.up(rise);
    m.localBox(top,axis,{width+.269f,.31f,span*.519f},timber);
    for(float k:{-1.f,1.f}){
        V a=top+r*(width*.47f*k);
        for(int j=-3;j<=3;j++)m.pole(a+axis*(span*.079f*j),3.73f,.173f,cinnabar,7);
        m.plank(a-axis*(.25f*span)+Y*3.331f,a+axis*(.25f*span)+Y*3.331f,.264f,.288f,timber);
        lanterns(m,a-axis*.26f*span+r*(k*.475f)+Y*2.694f,a+axis*.26f*span+r*(k*.475f)+Y*2.694f,5,.288f);
    }
    roof(m,top.up(3.59f),r,span*.623f,width+1.71f,2.83f,tile,true,span*.204f);
    for(float k:{-1.f,1.f}){
        V a=top+axis*(span*.39f*k)-Y*.991f;
        roof(m,a.up(3.487f),r,.325f*span,width+1.299f,1.665f,tile,false,span*.124f);
        for(float side:{-1.f,1.f})m.pole(a+r*(side*width*.435f)+axis*(span*.068f*k)-Y*.939f,4.775f,.151f,cinnabar,6);
    }
}
inline void shorelineDetails(Mesh& m,int id,float d0,float d1,float x0,float x1){
    V f=dir(Jiang),r=f.right();
    auto p=[&](float d,float x){return f*d+r*x;};
    float span=x1-x0,dep=d1-d0;
    Rng g(429335+id*13);
    float x=id%2?x0:x1;
    V axis=id%2?-r:r;
    if(id<2){
        if(id==0){
            lodge(m,p(d0,x0+7.5f),-f,11.6f,true);
            bankGarden(m,g,p(d0,x0+7),-f,9,1.09f);
            stairs(m,p(d0,x0+16.6f),-f,4.072f,11);
            ferrySteps(m,p(d0,x0+22.8f),-f,6.237f);
            lodge(m,p(d0,x0+35),-f,14.7f,false);
            bankGarden(m,g,p(d0,x0+32.6f),-f,14.91f,1.281f);
            bankGarden(m,g,p(d0,x1-4.22f),-f,8.387f,1.412f);
            bankGarden(m,g,p(d0+6.18f,x1),r,12,.96f);
            lodge(m,p(d0+8.15f,x1),r,10.49f,true);
            stairs(m,p(162,x1),r,4.37f);
            lodge(m,p(185.78f,x1),r,13.44f,false);
        }else{
            bankGarden(m,g,p(d0,x0+6.1f),-f,11.94f,1.42f);
            stairs(m,p(d0,x0+14.02f),-f,3.048f);
            lodge(m,p(d0,x0+22.2f),-f,10.3f,true);
            bankGarden(m,g,p(d0,x0+32.1f),-f,10.41f,1.07f);
            lodge(m,p(d0,x0+40.22f),-f,9.23f,false);
            ferrySteps(m,p(162,x0),-r,7.21f);
            bankGarden(m,g,p(157,x0),-r,4.9f,1.22f);
            lodge(m,p(184.14f,x0),-r,11.39f,true);
            bankGarden(m,g,p(186,x0),-r,16.6f,1.03f);
        }
    }else{
        lodge(m,p(d0,x0+span*.174f),-f,span*.201f,id%2==0);
        bankGarden(m,g,p(d0,x0+.17f*span),-f,span*.22f,1.09f);
        lodge(m,p(d0,x0+span*.746f),-f,span*.321f,id%3==0);
        stairs(m,p(d0,x0+.497f*span),-f,3.92f);
        if(id<6){
            lodge(m,p(d0+dep*.217f,x),axis,dep*.248f,id%2!=0);
            lodge(m,p(d0+dep*.81f,x),axis,dep*.274f,id%2==0);
        }
    }
}

