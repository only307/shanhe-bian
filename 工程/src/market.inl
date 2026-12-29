// Shop-facing coordinates are in metres. A row refers to the top edge of
// one real shelf, measured from its front. Keep the floor and checkout plan.
void replenish(V a,V face,float width,float headroom,int family,bool detailed,bool labels=true){
    using namespace pantry;
    constexpr Product stock[][6]={
        {Barley,Barley,Tea,Soda,Barley,Soda}, {Coffee,Orange,Berry,Matcha,Milk,Orange},
        {Tea,Soda,Cola,Ale,Cola,Tea}, {Noodles,Pasta,Curry,Curry,Noodles,Tomato},
        {Ketchup,Mayo,Sauce,Soy,Oil,Vinegar}, {Mandarin,Jam,Noodles,Curry,Pasta,Tomato},
        {Coffee,Berry,Yogurt,Matcha,Berry,Yogurt}, {Rice,Rice,Grilled,Rice,Grilled,Rice},
        {Noodles,Noodles,Pasta,Curry,Pasta,Ketchup}, {Milk,Milk,Matcha,Orange,Orange,Milk},
        {Curry,Pasta,Curry,Mandarin,Tomato,Tomato}, {Jam,Cola,Yogurt,Mandarin,Yogurt,Tuna}
    };
    V run=-face.right();
    int palette=family%12;
    float x=-.5f*width;
    int pick=g.i(0,5);
    while(x<width*.5f){
        Product id=stock[palette][pick++%6];
        V ext=extent(id);
        float scale=min(headroom/ext.y,detailed?1.12f:1.27f)*g.r(.965f,1.013f);
        float w=ext.x*scale,depth=ext.z*scale;
        float pitch=w+.014f;
        int planned=(w>.14f?g.i(2,3):g.i(2,5));
        int placed=0;
        float left=x;
        for(int k=0;k<planned&&x+pitch<=.5f*width;k++){
            float rim=g.r(.012f,.039f);
            if(k&&g.coin(.128f))rim+=g.r(.039f,.101f);
            V base=a+run*(x+.5f*pitch)-face*(rim+.5f*depth);
            int tall=(ext.y*scale*2.055f<headroom&&
                (id==Noodles||id==Yogurt||id==Mandarin||id==Tuna||id==Jam||id==Cola))?2:1;
            if(id==Tuna)tall=4;
            float amount=g.r(.924f,.997f);
            V shade=V{amount,amount,amount}*V{g.r(.957f,1),g.r(.951f,1),g.r(.952f,1)};
            for(int n=0;n<tall;n++){
                V place=base.up(n*ext.y*scale);
                V fac=(face+run*g.r(-.071f,.071f)).unit();
                if(detailed)put(m,id,place,fac,scale,shade);
                else farProduct(m,id,place,fac,scale,shade);
            }
            if(detailed&&depth<.129f&&rim<.054f&&!g.coin(.127f)){
                farProduct(m,id,base-face*(depth+.014f),face,scale,shade*.846f);
            }
            placed++;x+=pitch;
        }
        if(!placed)break;
        if(labels)tag(m,id,a+run*((left+x)*.5f)+face*.0075f-Y*.018f,face,detailed?.118f:.098f);
        x+=.011f;
    }
}
void marketFloor(const int* displays){
    using namespace pantry;
    Mat rim(0xa8a198,Metal,2,.38f),porcelainEdge(0xe1ded3,Metal),rubber(0x22292d);
    Mat counter(0xa89d85,Plaster,1.02f);
    Mat lining(0x665f51,Plaster,.541f);
    Mat strut(0x524e48,Metal);
    Mat oak(0x81593f,Grain,1.12f);
    Mat channel(0xe4d9bd,Plaster);
    size_t start=m.indices.size();
    m.batch(Interior);
    // The original nine back refrigerator bays. Twin doors, shelf rails,
    // compressor grills and recessed light strips give them their scale.
    for(int j=-4;j<=4;j++){
        float x=j*1.54f;
        box(x,1.427f,-9.855f,1.51f,2.662f,.12f,rim);
        box(x,1.391f,-9.771f,1.412f,2.43f,.088f,lining);
        box(x,.232f,-9.442f,1.51f,.284f,.816f,porcelainEdge);
        box(x,2.55f,-9.44f,1.51f,.403f,.816f,porcelainEdge);
        box(x,2.573f,-9.017f,1.432f,.194f,.054f,trim);
        box(x,2.541f,-8.978f,1.381f,.113f,.038f,lamp(0xffefe1,.531f));
        for(int k=0;k<6;k++)box(x,.15f+k*.028f,-9.029f,1.29f,.013f,.019f,strut);
        for(float f:{-1.f,1.f}){
            box(x+f*.724f,1.359f,-9.432f,.07f,2.14f,.80f,rim);
            box(x+f*.694f,1.381f,-9.101f,.031f,1.962f,.028f,lamp(0xe4f5ff,1.91f));
            box(x+f*.181f,1.395f,-8.974f,.023f,.524f,.037f,strut);
            for(float d:{-1.f,1.f})box(x+f*.181f,1.395f+d*.249f,-9.008f,.028f,.045f,.08f,trim);
        }
        box(x,1.369f,-9.033f,.037f,2.02f,.055f,porcelainEdge);
        for(int k=0;k<6;k++){
            float h=.413f+.326f*k;
            box(x,h-.021f,-9.431f,1.417f,.042f,.66f,rim);
            box(x,h-.024f,-9.101f,1.391f,.043f,.02f,channel);
            int cat[8]={0,2,1,9,6,1,2,6};
            replenish(p(x,h,-9.088f),front,1.346f,.266f,cat[(k+j+4)%8],false);
        }
        sign(x,3.074f,-9.254f,1.464f,.468f,displays[j+4],.242f);
        box(x,3.074f,-9.29f,1.498f,.491f,.05f,strut);
        if(j==0)m.batch(Interior);
    }
    for(int j=-2;j<=2;j++){
        m.batch(Interior);
        float x=j*2.46f;
        box(x,.151f,-5.77f,1.13f,.12f,4.493f,rubber);
        box(x,.905f,-5.924f,.126f,1.593f,4.19f,counter);
        box(x,.911f,-3.808f,1.147f,1.617f,.075f,lining);
        for(float f:{-1.f,1.f}){
            float u=x+.577f*f;
            for(int q=0;q<4;q++)box(u,.956f,-3.842f-1.37f*q,.044f,1.678f,.052f,rim);
            for(int k=0;k<5;k++){
                float h=.237f+.36f*k;
                box(x+f*.327f,h-.027f,-5.899f,.584f,.054f,4.122f,channel);
                box(x+f*.615f,h-.023f,-5.899f,.029f,.046f,4.121f,j==0?oak:rim);
                int cat=int(k+(j+2)*3+(f>0?5:0));
                replenish(p(x+f*.63f,h,-5.899f),side*f,4.009f,k<4?.302f:.255f,cat,false);
            }
        }
        // Deeper endcaps are visible through the full-height door glass.
        for(int k=0;k<5;k++){
            float h=.235f+.361f*k;
            box(x,h-.025f,-3.606f,1.21f,.05f,.333f,porcelainEdge);
            box(x,h-.023f,-3.433f,1.218f,.046f,.035f,j&1?oak:rim);
            int cat[5]={3,1,8,4,10};
            replenish(p(x,h,-3.414f),front,1.143f,k==4?.243f:.290f,cat[(k+j+2)%5],false);
        }
        for(float f:{-1.f,1.f})box(x+f*.594f,.922f,-3.594f,.035f,1.584f,.348f,rim);
        if(j%2==0){
            sign(x,2.738f,-4.66f,1.16f,.559f,displays[j+5],.312f);
            box(x,2.738f,-4.687f,1.185f,.581f,.037f,whiteMetal);
            for(float k:{-.41f,.41f})box(x+k,3.209f,-4.67f,.009f,.429f,.014f,iron);
        }
    }
    m.batch(Interior);
    // Two glass-door refrigerators on the left. Feet start at floor level.
    for(int j=0;j<2;j++){
        float x=-5.72f+.687f*j,z=-1.025f;
        put(m,Chiller,p(x,.1f,z),front);
        int cat[2][5]={{2,0,1,9,6},{1,9,0,2,1}};
        for(int k=0;k<5;k++){
            float h=.1f+(k==0?.347f:.578f+.3f*(k-1));
            replenish(p(x-.004f,h,z+.203f),front,.524f,k==4?.16f:k==0?.183f:.256f,cat[j][k],true,k>0);
        }
        for(float f:{-1.f,1.f})box(x-.004f+f*.264f,1.103f,z+.229f,.014f,1.263f,.019f,lamp(0xccedff,2.1f));
        sign(x,1.904f,z+.312f,.567f,.128f,j==0?33:41,.69f);
    }
    for(int j=0;j<2;j++){
        float x=2.739f+1.369f*j;
        box(x,.172f,-1.047f,1.308f,.16f,.576f,rubber);
        box(x,.763f,-1.309f,1.339f,1.295f,.076f,lining);
        for(float f:{-1.f,1.f})box(x+f*.653f,.755f,-1.006f,.034f,1.284f,.677f,rim);
        for(int k=0;k<5;k++){
            float h=.257f+k*.269f;
            box(x,h-.024f,-.984f,1.34f,.048f,.678f,porcelainEdge);
            box(x,h-.024f,-.642f,1.346f,.047f,.027f,j==0?rim:oak);
            box(x,h+.005f,-.632f,1.303f,.006f,.016f,trim);
            if(k<4)box(x,h+.231f,-.723f,1.227f,.012f,.014f,lamp(j?0xffdec2:0xeafcff,.986f));
            int cat[2][5]={{2,9,1,6,2},{5,4,3,8,7}};
            replenish(p(x,h,-.626f),front,1.262f,k==4?.24f:.206f,cat[j][k],true);
        }
    }
    // Angle all baked goods with the actual authored basket floors.
    float bx=5.493f,bz=-1.009f;
    put(m,Bakery,p(bx,.1f,bz),front);
    const Product choice[]={Loaf,Bun,Melon,Croissant,Bun,Melon};
    for(int k=0;k<3;k++)for(int j=0;j<2;j++){
        float x=bx-.27f+j*.54f;
        Product id=choice[k*2+j];
        int n=id==Bun?4:id==Melon?3:2;
        for(int row=0;row<2;row++)for(int a=0;a<n;a++){
            if(a==n-1&&row==1&&(j+k)%2==1)continue;
            float z=.067f+row*.117f+g.r(-.006f,.006f);
            float offset=bz+z+.0015f-k*.12f;
            V ctr=p(x+(a-(n-1)*.5f)*(.398f/n),.5904f+.340f*k-.105f*z,offset);
            V dir=(front+side*g.r(-.054f,.054f)).unit();
            put(m,id,ctr,dir,g.r(.909f,.997f),white,.1047f);
        }
        float edge=bz+.335f-.12f*k;
        tag(m,id,p(x,.56f+.34f*k,edge),front,.138f);
    }
    box(bx,1.557f,bz-.25f,.788f,.304f,.026f,oak);
    m.panel(p(bx,1.557f,bz-.232f),side*.764f,-Y*.28f,front,label(7));
    for(float f:{-1.f,1.f})box(bx+.341f*f,1.362f,bz-.25f,.027f,.209f,.024f,oak);
    // Wall beyond the customer-facing displays, seen from oblique angles.
    for(float f:{-1.f,1.f})for(int j=0;j<4;j++){
        float z=-2.077f-1.906f*j;
        box(f*6.879f,.195f,z,.615f,.197f,1.871f,counter);
        for(int k=0;k<5;k++){
            float h=.324f+.335f*k;
            box(f*6.906f,h-.022f,z,.633f,.044f,1.878f,rim);
            replenish(p(f*6.584f,h,z),side*(-f),1.82f,.251f,k+j*3,false,true);
        }
    }
    printf("Shop: %zu shelves, packages and goods / %zu triangles\n",count,(m.indices.size()-start)/3);
    m.batch();
}

