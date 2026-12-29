inline void fixtures(Mesh& m){
    using namespace district;
    auto at=[](float x,float z,float y=0){return V{x,Harbour+y,z};};
    Rng g(34108);
    // Flush registration plates. Each set uses the artwork already in Print.
    auto plate=[&](V q,V face,int index){
        m.localBox(q-face*.016f,face,{.337f,.173f,.036f},iron);
        m.sign(q+face*.004f,face,.329f,.163f,index);
    };
    m.batch(Vehicle);
    for(int i=0;i<2;i++){
        m.batch(Vehicle);
        float x=i?-7.23f:-7.25f,z=i?-188.028f:-231.741f;
        V n=i?Z:-Z;
        plate(at(x,z,.392f)+n*(i?2.341f:2.397f),n,i?44:42);
        plate(at(x,z,.587f)-n*(i?2.319f:2.372f),-n,i?44:42);
        m.batch(Vehicle);
        x=i?-7.37f:-7.28f;z=i?-245.78f:-216.487f;
        plate(at(x,z,.435f)+n*1.73f,n,i?6:7);
        plate(at(x,z,.795f)-n*1.696f,-n,i?6:7);
    }
    m.batch(Vehicle);
    plate(at(-7.045f,-201.536f-1.717f,.424f),-Z,43);
    plate(at(-7.15f,-201.536f+1.681f,.472f),Z,43);
    m.batch();
    for(float z:{-247.31f,-254.011f}){
        set(m,Sudare,at(-11.346f,z,4.167f),X,{1.153f,1.176f,.066f},rgb(0xd0ad85));
        m.box(at(-11.361f,z,5.342f),{.093f,.092f,1.232f},wood);
        for(float off:{-.421f,.421f})
            m.box(at(-11.502f,z+off,5.356f),{.371f,.052f,.043f},iron);
    }
    V hanging=at(-11.671f,-196.87f,2.186f);
    set(m,Square,hanging,X,{0,.568f,0});
    m.light(hanging.up(.13f)+X*.155f,0xffb261,2.379f,.89f);
    set(m,Hood,at(-11.175f,-207.182f,2.411f),X);
    m.light(at(-10.938f,-207.182f,2.554f),0xffd586,2.914f,.88f);
    set(m,Coach,at(-11.616f,-232.885f,1.968f),X,{0,.692f,0});
    m.light(at(-11.348f,-232.885f,2.345f),0xffb263,2.614f,.944f);
    for(float z:{-203.271f,-209.511f,-230.932f}){
        float x=z< -220?-11.032f:-10.764f;
        set(m,Laundry,at(x,z,3.381f),X,{1.91f,1.071f,.234f},rgb(0xb9c2c7));
        for(float a:{-.76f,.76f})m.box(at(x-.18f,z+a,4.421f),{.233f,.075f,.04f},iron);
    }
    m.box(at(-18.02f,-177.214f,-.096f),{4.11f,.198f,1.536f},sill);
    set(m,HeatPump,at(-18.977f,-177.498f,.003f),Z,{1.428f,1.635f,.749f});
    set(m,Cylinder,at(-16.815f,-177.529f,.005f),Z,{1.017f,1.435f,.625f});
    V cart=at(-10.211f,-217.576f,.013f);
    set(m,Cart,cart,X);
    m.block(cart.x-.329f,cart.x+.329f,cart.z-.449f,cart.z+.449f);
    // The vendor's trays have a 12 degree pitch with 180 mm steps.
    m.batch(Short);
    Rng produce(94577);
    for(int tray=0;tray<3;tray++){
        for(int row=0;row<2;row++)for(int j=0;j<9;j++){
            if((tray==0&&j==5&&row==0)||(tray==1&&j==7&&row==1))continue;
            float x=.155f-.19f*tray+.089f*row+produce.r(-.004f,.004f);
            float y=.44f+.18f*tray-(x-.155f+.19f*tray)*.207f;
            float z=(j-4)*.088f+produce.r(-.004f,.004f);
            V p=cart+V{x,y,z};
            u32 id=tray==0?field::Apple:tray==1?field::PearB+produce.i(0,1):field::Lime;
            float w=produce.r(.071f,.083f);
            if(id==field::Lime)w*=.88f;
            V up=V{produce.r(-.04f,.221f),1,produce.r(-.109f,.109f)}.unit();
            field::put(m,id,p,dir(produce.r(-179,179)),{w,w*produce.r(.827f,1.01f),w},
                       V{1,produce.r(.855f,1),produce.r(.847f,1)},up);
        }
    }
    m.batch(Leaves|Short);
    field::put(m,field::Tray,cart+V{-.017f,.134f,0},X,{.618f,.265f,.352f});
    m.batch();
    V chalk=at(-10.264f,-183.823f,.009f);
    set(m,Board,chalk,X);
    m.sign(chalk+V{.188f,.537f,0},X,.463f,.429f,5,.047f);
    m.block(chalk.x-.258f,chalk.x+.258f,chalk.z-.329f,chalk.z+.329f);
    V foot=at(-10.434f,-185.253f,.003f);
    field::put(m,field::FloorLamp,foot,X,{0,.821f,0});
    m.light(foot.up(.447f),0xffb04b,2.01f,.78f);
    m.block(foot.x-.211f,foot.x+.211f,foot.z-.223f,foot.z+.223f);
    V bike=at(-9.406f,-200.51f,.004f);
    m.batch(Vehicle);
    set(m,Motorbike,bike,dir(186.4f));
    m.block(-9.958f,-8.854f,bike.z-1.124f,bike.z+1.124f);
    m.batch();
    for(int i=0;i<2;i++){
        V p=at(i?-21.525f:-9.776f,-171.15f,.085f);
        field::put(m,field::TimberLamp,p,Z,{0,2.879f,0});
        m.light(p.up(2.132f),0xffb269,4.558f,1.17f);
    }
    // Small off-street pull-in behind the landing and its stack of delivery crates.
    m.batch(Vehicle);
    catalog::place(m,catalog::Commuter,at(-19.022f,-173.166f,.081f),dir(89.8f),{1.903f,1.451f,4.31f},rgb(0xbcaa97));
    m.batch();
    for(int i=0;i<3;i++){
        V pos=at(-14.471f+.551f*i,-172.06f,.085f);
        set(m,Storage,pos,dir(g.r(0,8)));
        if(i!=1)set(m,Milk,pos.up(.328f),dir(g.r(-8,8)));
    }
    for(float z:{-247.37f,-253.79f,-186.59f,-179.623f}){
        V p=at(z< -200?-10.938f:-10.899f,z,.007f);
        set(m,Milk,p,X);
        m.block(p.x-.196f,p.x+.196f,z-.249f,z+.249f);
    }
    m.batch();
}
