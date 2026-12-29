// The near arch has a 30-span tessellated deck. Place the shoes on the
// corresponding planar segment, then bend the arch and the figure together.
inline void evening(Mesh& m){
    V f=dir(Jiang),s=f.right();
    auto site=[&](float d,float u){return f*d+s*u+Y*2.278f;};
    m.batch();
    constexpr float across=-.276f;
    constexpr float rise=4.98f*(1+across/11.915f*(2.f/30.f));
    V crossing=site(171.657f,-.5f+across)+Y*(rise-.014f);
    catalog::place(m,catalog::Parasol,crossing,(-f+s*.817f).unit(),{0,2.041f,0},rgb(0xffedda),1.18f);
    V old=site(169.98f,13.176f),companion=site(169.19f,14.183f);
    catalog::place(m,catalog::WalkerMan,old,(-f+s*.67f).unit(),{0,1.748f,0},rgb(0xd6cbc0),1.16f);
    catalog::place(m,catalog::WalkerWoman,companion,(-s-f*.569f).unit(),{0,1.614f,0},rgb(0xbfd9e7),1.26f);
    catalog::place(m,catalog::Barrow,site(150.84f,-47.364f),(s-f*.812f).unit(),{0,2.25f,0},rgb(0xffdfb3),1.16f);
    m.batch();
}
inline void shadeTree(Mesh& m,Rng& sequence,V p,float h,V color,int row){
    sequence.s+=3;
    Rng g(hash(u32(fabsf(p.x*482+p.z*711))));
    // Grow the full trunk and layered branch geometry in the occupied plaza.
    float yaw=atan2f(-p.x,-p.z)/Rad;
    int species=g.coin(.61f)?5:(g.coin(.48f)?3:6);
    V green=mix(color,rgb(0x657549),.467f);
    float width=g.r(.72f,1.036f);
    if(row==0&&p.xz().len()<204){
        if(p.dot(dir(Jiang).right())<-38){
            species=3;h=7.625f;width=.958f;
            green=rgb(0x475f38);
        }else{
            species=5;h=6.78f;width=.878f;
            green=rgb(0x566737);
        }
    }
    m.batch(Leaves);
    wood::grow(m,species,p.up(-.19f),h,green*1.32f,width,yaw+g.r(-9,9),1,g.r(-.14f,.14f));
    wood::grow(m,4,p.up(-.09f),h*.754f,green*1.13f,width*.91f,yaw+g.r(-31,31),0,g.r(-.17f,.12f));
    m.batch();
    if(row==0&&p.xz().len()<220){
        for(int j=0;j<5;++j){
            V a=p+dir(72.f*j)*1.24f;
            V b=p+dir(72.f*(j+1))*1.24f;
            m.plank(a.up(.117f),b.up(.117f),.274f,.307f,ridge);
            m.plank(a.up(.308f),b.up(.308f),.373f,.129f,rock);
        }
        m.pole(p.up(-.05f),.253f,1.f,Mat(0x382820,Turf),9);
        m.batch(Leaves);
        for(int j=0;j<6;j++){
            V a=p+dir(60.f*j)*.62f;
            wood::grow(m,9,a.up(.096f),g.r(.41f,.83f),rgb(0x738642),.871f,yaw+g.r(-24,24),1);
        }
        m.batch();
    }
}
