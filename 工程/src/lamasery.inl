// Fix rows of recessed windows directly to the front surface of the CC0
// terraced palace. Solve a vertical scan of its actual triangles, so deeper
// rows of windows sit on their own level instead of hanging in front of it.
inline void terraces(Mesh& m,V origin,V f){
    using namespace catalog;
    V r=f.right(),size{74.2f,32.f,37.1f};
    V base=origin.up(-3.1f);
    const auto& temple=items[Palace];
    V scale={size.x/temple.dimensions.x,size.y/temple.dimensions.y,size.z/temple.dimensions.z};
    place(m,Palace,base,f,size,rgb(0xfff3e7),1.16f);
    auto q=[&](float x,float z,float y){return base+r*x+f*z+Y*y;};
    auto depth=[&](float x,float y){
        float front=-1e3f;
        auto v=[&](size_t i){return temple.points[temple.indices[i]].pos*scale;};
        for(size_t i=0;i<temple.indices.size();i+=3){
            V a=v(i),b=v(i+1),c=v(i+2);
            if(x<min(a.x,min(b.x,c.x))||x>max(a.x,max(b.x,c.x))||y<min(a.y,min(b.y,c.y))||y>max(a.y,max(b.y,c.y)))continue;
            V u=b-a,w=c-a;
            float det=u.x*w.y-u.y*w.x;
            if(fabsf(det)<.00001f)continue;
            float s=((x-a.x)*w.y-(y-a.y)*w.x)/det,t=((y-a.y)*u.x-(x-a.x)*u.y)/det;
            if(s<0||t<0||s+t>1)continue;
            front=max(front,a.z+u.z*s+w.z*t);
        }
        return front;
    };
    Rng rng(9655);
    Mat window(0x231a18,Grain,1.9f),red(0x852c1b,Plaster,2),brass(0xf6a43e,Gilt,1,.41f);
    auto row=[&](float left,float right,float y,int num,float width,float height,float light,bool gold){
        float spacing=(right-left)/num;
        for(int j=0;j<num;j++){
            float x=left+(j+.5f)*spacing;
            float z=depth(x,y);
            if(z< -1)continue;
            float nearDepth=depth(x,y-height*.43f);
            if(gold&&fabsf(x)<6.01f)nearDepth=z=5.945f;
            if(fabsf(nearDepth-z)>.85f)continue;
            V pos=q(x,max(nearDepth,z)+.041f,y);
            bool on=rng.coin(light);
            float wt=rng.r(.413f,1.97f);
            Mat inside=on?lamp(rng.coin(.77f)?0xffa148:0xffce75,wt*.861f):Mat(rng.coin(.71f)?0x171820:0x482d29);
            if(on)m.warm(pos+f*.814f,.265f*wt,5.03f);
            m.localBox(pos-f*.316f,f,{width*1.32f,height*1.18f,.682f},gold?umber:window);
            m.panel(pos+f*.043f,r*width,-Y*height,f,inside);
            m.localBox(pos.up(height*.639f)+f*.044f,f,{width*1.57f,.147f,.39f},gold?brass:red);
            m.localBox(pos.up(height*.479f)+f*.073f,f,{width*1.43f,.084f,.24f},chalk);
            if(width>.691f){
                m.localBox(pos+f*.108f,f,{.062f,height,.067f},window);
                m.localBox(pos.up(.217f*height)+f*.117f,f,{width,.083f,.078f},window);
            }
        }
    };
    for(int side:{-1,1}){
        float x=side*23.55f;
        row(x-5.89f,x+5.89f,14.2f,6,.81f,1.29f,.26f,false);
        row(x-5.61f,x+5.61f,16.77f,6,.88f,1.33f,.38f,false);
        row(x-4.61f,x+4.61f,21.66f,5,.86f,1.23f,.43f,false);
        row(side*11.9f-4.5f,side*11.9f+4.5f,25.53f,6,.75f,1.17f,.57f,true);
        row(side*15.2f-3.56f,side*15.2f+3.56f,13.88f,4,.8f,1.21f,.38f,false);
        row(side*31.67f-2.4f,side*31.67f+2.4f,9.16f,3,.71f,1.04f,.42f,false);
    }
    for(float y:{8.99f,11.61f,14.2f,16.65f})row(-8.7f,8.7f,y,10,.82f,1.22f,.34f,false);
    for(float q:{-1.f,1.f}){
        row(q*16.1f-3.79f,q*16.1f+3.79f,11.08f,4,.86f,1.39f,.37f,false);
        row(q*18.7f-3.64f,q*18.7f+3.64f,8.1f,5,.71f,1.09f,.29f,false);
        row(q*13.58f-5.59f,q*13.58f+5.59f,22.81f,7,.933f,1.47f,.41f,true);
    }
    m.localBox(q(0,4.887f,23.11f),f,{12.23f,8.91f,2.08f},port);
    for(float y:{20.7f,23.47f,26.14f}){
        row(-5.89f,5.89f,y,7,1.13f,1.59f,.68f,true);
        m.localBox(q(0,6.073f,y-.993f),f,{12.46f,.267f,.666f},band);
        m.localBox(q(0,6.159f,y-.991f),f,{12.56f,.107f,.768f},brass);
    }
    // Terraces run into the original mesh. The foundation of each gilded
    // lantern extends below the roof plane even on the low side of the nave.
    block(m,q(22.7f,13.f,3.1f),f,8.16f,6.41f,2,false,false,10);
    block(m,q(-23.9f,13.11f,2.7f),f,7.91f,6.86f,2,false,false,10);
    block(m,q(2.32f,19.76f,2.12f),f,11.4f,4.6f,1,true,false,8);
    copperRoof(m,q(2.32f,19.76f,6.63f),f,12.41f,5.99f,1.86f,1.03f);
    copperRoof(m,q(-.32f,1.71f,29.16f),f,12.67f,8.13f,2.61f,1.94f);
    for(float side:{-1.f,1.f}){
        copperRoof(m,q(side*11.51f,-2.76f,26.97f),f,8.35f,6.89f,2.01f);
        frieze(m,q(side*12.52f,.89f,26.99f),f,13.51f,1.02f,false);
        frieze(m,q(side*23.72f,1.19f,22.73f),f,8.26f,.76f,false);
        frieze(m,q(side*20.41f,8.23f,17.92f),f,14.84f,.78f,false);
        for(float u:{7.47f,18.76f,21.03f,26.41f}){
            float h=u<20?26.87f:22.61f;
            V b=q(u*side,-.323f,h);
            m.pole(b.up(-1.48f),1.96f,.278f,port,8);
            m.pole(b.up(.22f),1.72f,.163f,gilt,7);
            jewel(m,b.up(1.26f),.82f,true);
        }
        V low=side>0?q(22.7f,16.32f,10.27f):q(-23.9f,16.67f,9.87f);
        frieze(m,low,f,8.59f,.85f,false);
        for(float k:{-1.f,1.f}){
            V p=low+r*(3.65f*k);
            m.pole(p,.83f,.33f,gilt,8);
            jewel(m,p.up(.67f),.62f);
        }
    }
    frieze(m,q(0,6.167f,27.55f),f,11.67f,.79f,true);
    frieze(m,q(0,8.52f,17.99f),f,17.93f,.77f,false);
    for(int k=-4;k<=3;k++){
        V p=q((k+.5f)*1.68f,6.28f,19.25f);
        m.pole(p,7.84f,.079f,port,6);
        m.localBox(p.up(4.76f)-f*.66f,f,{.148f,6.97f,1.41f},band);
        m.localBox(p.up(-.17f),f,{.441f,.73f,.933f},gilt);
    }
    // A dark, open door rather than a stairway ending at a white wall.
    V gate=q(10.251f,16.65f,3.28f);
    m.localBox(gate+Y*2.17f,f,{5.12f,5.38f,3.87f},ochre);
    m.localBox(gate+Y*2.47f+f*2.f,f,{3.578f,4.921f,.391f},band);
    m.panel(gate.up(2.03f)+f*2.244f,r*2.61f,-Y*4.39f,f,shade);
    m.panel(gate.up(2.038f)+f*2.253f,r*1.531f,-Y*3.716f,f,lamp(0xffab42,.98f));
    frieze(m,gate.up(4.799f)+f*2.41f,f,5.331f,.611f,true);
    m.localBox(gate.up(5.217f)+f*.46f,f,{5.96f,.286f,5.11f},lime);
    for(float side:{-1.f,1.f}){
        V v=gate+r*(2.045f*side)+f*2.415f;
        m.pole(v,4.693f,.212f,port,8);
        m.pole(v.up(3.827f),.462f,.286f,brass,8);
        m.warm(v.up(3.624f),1.324f,6.41f);
    }
    for(int j=-2;j<=2;j++){
        V c=q(2.32f+2.134f*j,22.596f,2.37f);
        m.pole(c,4.887f,.128f,port,7);
        m.pole(c.up(3.757f),.41f,.278f,brass,7);
        m.pole(c.up(4.25f),.571f,.341f,band,7);
    }
    // A small shrine on the lower spur, tied to its own rocky plinth.
    place(m,Hermitage,q(-34.2f,20.49f,-6.49f),f,V{16.11f,20.73f,16.29f},rgb(0xffedd1),1.1f);
}

