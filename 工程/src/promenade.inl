// A stepped granite river walk. Find a shallow contour in the final mesh;
// both lips of the path use shared cross-sections, including on the bend.
inline void promenade(Mesh& m,const World& w){
    const V f=dir(City),s=f.right();
    constexpr int count=41;
    std::array<V,count+1> ledge;
    for(int i=0;i<=count;i++){
        float d=231.f+4.f*i;
        float u=-15;
        auto land=[&](float x){return w.height(s*x+f*d);};
        while(u<117&&land(u)>-.977f)u+=.5f;
        if(u>=117)throw std::runtime_error("Unresolved park shore");
        for(float t=.25f;t>.0008f;t*=.5f)if(land(u-t)<=-.977f)u-=t;
        ledge[i]=s*u+f*d+Y*3.436f;
    }
    Mat stone{0x948271,Quay,4.8f},cut{0xb39d81,Slate,2.93f};
    Mat paint{0x373339,Metal,2.17f},green{0x344849,Metal,1.7f};
    Mat seat{0x844735,Planks,2.513f},amber=lamp(0xffbd77,1.73f);
    Rng random(5739);
    vector<V> shade;
    m.batch();
    for(int i=0;i<count;i++){
        V a=ledge[i],b=ledge[i+1];
        V direction=(b-a).unit(),across=direction.right();
        float line=(i+.5f)*4.f+231;
        auto rim=[&](float inset,float y){return a-s*inset+Y*y;};
        auto lips=[&](float inset,float y,float width,float height,Mat surf){
            m.plank(rim(inset,y),b-s*inset+Y*y,width,height,surf);
        };
        m.quad(a,b,b.up(-5.78f),a.up(-5.78f),stone,across);
        m.quad(a,b,b-s*5.14f,a-s*5.14f,cut,Y);
        m.quad(a-s*5.14f,b-s*5.14f,b-s*5.14f-Y*4,a-s*5.14f-Y*4,stone,-across);
        lips(.03f,.013f,.597f,.21f,cut);
        lips(-.042f,-1.265f,.343f,.194f,stone);
        lips(-.121f,-.211f,.086f,.108f,lamp(0xffab65,.827f));
        lips(.19f,1.073f,.093f,.09f,green);
        lips(.19f,.517f,.052f,.048f,paint);
        for(float x:{0.f,.5f}){
            V p=mix(a,b,x)-s*.19f;
            m.pole(p,1.11f,.048f,paint,5,false);
        }
        w.clear(a-s*2.51f,4.76f);
        if((i%4)==0){
            V p=rim(.95f,.025f);
            bool under=fabsf(line-344)<10.52f;
            float h=under?3.04f:4.651f;
            m.cone(p,p.up(h),.134f,.067f,green,7);
            m.pole(p,.477f,.224f,paint,8);
            for(float k:{-.471f,.471f}){
                V c=p.up(h-.34f)+direction*k;
                m.tube(p.up(h-.69f),c,.078f,paint,6,false);
                m.orb(c.up(.143f),.227f,amber,8,5);
            }
            m.orb(p.up(h+.164f),.292f,lamp(0xffd18b,2.22f),9,6);
            m.warm(p.up(h-.59f),2.134f,7.912f);
        }
        if(i%5==2&&fabsf(line-344)>13){
            V c=mix(a,b,.5f)-s*4.055f;
            m.localBox(c.up(.46f),across,{2.76f,.156f,.626f},seat);
            m.localBox(c.up(.73f)-across*.328f,across,{2.724f,.542f,.095f},seat);
            for(float d:{-.95f,.95f})m.localBox(c.up(.215f)+direction*d,across,{.153f,.427f,.544f},paint);
        }
        if(i%2==1&&line>263&&fabsf(line-344)>13.f){
            V tree=w.on(mix(a,b,.59f)-s*8.816f,-.184f);
            if(tree.y>1.15f){w.clear(tree,4.65f);shade.push_back(tree);}
        }
    }
    for(int i:{0,count}){
        V a=ledge[i],b=a-s*5.14f;
        m.quad(a,b,b-Y*5.8f,a-Y*5.8f,stone,i?f:-f);
        V delta=f*(i?1.f:-1.f);
        for(int k=0;k<8;k++){
            V c=mix(a,b,.616f)+delta*(.21f+k*.466f);
            float height=3.6f-k*.213f;
            m.localBox(c.top(3.42f-k*.194f-.5f*height),f,{3.75f,height,.493f},cut);
        }
    }
    m.batch(Leaves);
    for(auto t:shade){
        float turn=atan2f(-t.x,-t.z)/Rad;
        float h=random.r(6.4f,9.57f);
        wood::grow(m,random.coin(.57f)?3:6,t,h,mix(rgb(0x5d7138),rgb(0x375342),random.r()),.828f,turn+random.r(-18,18),random.i(0,2));
    }
    m.batch();
}
