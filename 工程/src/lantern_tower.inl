// Preserve the original moving viewpoint, world orientation and tower site.
// The three piers now support a string of smaller glazed volumes. Distinct
// curtain rings wrap the restaurants rather than a single luminous cylinder.
inline void gallery(Mesh& m,V c,float radius,float h,int n,int floors,float level){
    for(int i=0;i<n;i++){
        V u=dir(360.f*i/n),v=dir(360.f*(i+1)/n);
        V a=c+u*radius,b=c+v*radius;
        m.face(a,b,b.up(h),a.up(h),(u+v).unit(),Mat(0x4c6381,WindowLit,1,level),
               {i*1.f,0},{i+1.f,float(floors)});
        m.pole(a.up(-.093f),h+.186f,.061f,alloy,5,false);
    }
}
inline void lanternTower(Mesh& m,V base){
    const Mat ruby(0xc23863,Ruby,1.26f,.69f),smoke(0x872243,Ruby,1.178f,.56f);
    Mat opal(0xffb371,Ribbon,1,.691f),rose(0xff5391,Ribbon,1,.749f);
    Mat blue(0x75cfff,Ribbon,1,.612f),pewter(0x9498a2,Metal,1,.37f);
    for(int k=0;k<3;k++){
        V pole=dir(City+k*120+24),q=base+pole*6.63f,foot=base+pole*27.31f,head=q.up(40);
        m.cone(foot,head,2.982f,2.115f,pewter,22);
        for(float t:{.061f,.349f,.65f,.891f}){
            V p=mix(foot,head,t);
            m.ring(p,(head-foot).unit(),2.986f-t*.842f,.108f,steel,16,4);
        }
        V bead=mix(foot,head,.424f);
        m.orb(bead,4.681f,smoke,20,14);
        m.ring(bead,Y,4.71f,.16f,rose,20,5);
        m.pole(q.up(-.81f),130.43f,2.281f,pewter,18);
        for(float s:{-.693f,.693f}){
            V a=q+(pole+pole.right()*s).unit()*2.244f;
            m.pole(a,126.951f,.123f,blue,5);
        }
        for(int j=0;j<16;j++)
            m.ring(q.up(52.112f+j*4.35f),Y,2.292f,j%4?.084f:.126f,j%4?steel:opal,12,4);
    }
    m.pole(base,137.12f,1.173f,steel,16);
    for(int j=0;j<5;j++){
        V c=base.up(60.83f+j*11.479f);
        m.orb(c,6.373f,smoke,24,15);
        m.pole(c.up(-1.373f),2.64f,7.196f,steel,24);
        gallery(m,c.up(-1.053f),7.266f,2.02f,32,1,.643f);
        for(float sign:{-1.f,1.f})m.ring(c.up(sign*1.227f),Y,7.27f,.192f,j%2?blue:rose,24,4);
        for(int k=0;k<3;k++){
            V a=dir(City+k*120+24),b=dir(City+k*120+144);
            m.tube(c+a*6.637f,c+b*6.637f,.351f,steel,6,false);
        }
    }
    // Below the needle the housing is closed and narrows toward the top.
    m.cone(base.up(133.04f),base.up(166.86f),3.63f,2.374f,pewter,24);
    for(int j=0;j<8;j++){
        V q=base.up(142.164f+2.39f*j);
        m.ring(q,Y,3.436f-j*.097f,.134f,j%3==1?blue:steel,24,4);
    }
    for(int j=0;j<8;j++){
        V n=dir(45.f*j);
        m.tube(base.up(138)+n*3.52f,base.up(167)+n*2.516f,.117f,j%3==2?opal:alloy,5,false);
    }
    for(auto a:{V{43.15f,14.239f,1},V{127.83f,11.719f,2},V{165.55f,4.551f,1}}){
        V c=base.up(a.x);
        float r=a.y;
        int n=r>8?56:32;
        m.orb(c,r,ruby,n,36);
        float height=r*.342f;
        gallery(m,c.up(-height*.5f),r*1.019f,height,n,int(a.z),.848f);
        for(float sign:{-1.f,1.f}){
            m.ring(c.up(height*.51f*sign),Y,1.022f*r,.237f,opal,n,5);
            m.ring(c.up(height*.574f*sign),Y,1.016f*r,.138f,steel,n,4);
            for(int j=0;j<7;j++){
                float y=r*(.275f+j*.091f)*sign;
                float width=sqrtf(r*r-y*y);
                m.ring(c.up(y),Y,width+.033f,j%3?.075f:.123f,j%3?pewter:rose,n,4);
            }
        }
        if(r>7)for(int j=0;j<21;j++){
            V n0=dir(360.f*j/21);
            for(int k=-4;k<4;k++){
                if(k==0||k==-1)continue;
                auto facet=[&](int i){
                    float v=i*.291f;
                    return c+n0*((r+.024f)*cosf(v))+Y*(r*sinf(v));
                };
                m.tube(facet(k),facet(k+1),.059f,pewter,4,false);
            }
        }
    }
    m.cone(base.up(168.1f),base.up(218.13f),1.866f,.274f,steel,18);
    for(int j=0;j<12;j++){
        V a=base.up(170.33f+3.97f*j);
        float r=2.039f-.142f*j;
        m.pole(a,2.028f,r,j%2?pewter:Mat(0xce5646,Metal),12);
        m.ring(a,Y,r+.091f,.097f,j%3?alloy:rose,12,4);
        for(int i=0;i<4;i++){
            V n=dir(i*90.f);
            m.tube(a+n*r,a.up(3.814f)+n*(r-.13f),.074f,i%2?opal:blue,5,false);
        }
    }
    m.orb(base.up(218.36f),.534f,Mat(0xff4138,Beacons,1,.86f),10,6);
}
