// Joined hinoki and a shallow, hammered bronze hood over a translucent six-sided lamp.
// All shapes have physical depth, including the window fillets and the drip edge.
inline void latheWalk(Mesh& m,V p,float size,std::initializer_list<V2> profile,Mat mat,int seg=16){
    V2 a{};bool first=true;
    for(auto b:profile){
        if(!first)m.cone(p.up(a.y*size),p.up(b.y*size),a.x*size,b.x*size,mat,seg,false);
        a=b;first=false;
    }
}
inline void lantern(Mesh& m,V p,float size){
    Mat silk(0xffc981,LampSilk,1,.397f);
    constexpr float step=60.f;
    auto at=[&](float a,float r,float y){return p+(dir(a)*r+Y*y)*size;};
    latheWalk(m,p,size,{{.138f,-.758f},{.218f,-.707f},{.422f,-.641f},{.569f,-.505f},{.578f,-.45f},{.494f,-.403f}},patina);
    latheWalk(m,p,size,{{.58f,.492f},{.757f,.503f},{.785f,.542f},{.783f,.598f},{.625f,.609f},
              {.476f,.629f},{.322f,.677f},{.173f,.747f},{.114f,.796f},{.103f,.814f}},patina,24);
    m.pole(p.up(-.46f*size),size*.045f,size*.569f,gold,20);
    m.pole(p.up(.427f*size),size*.081f,size*.586f,bronze,20);
    m.pole(p.up(.555f*size),size*.022f,size*.789f,gold,24,false);
    latheWalk(m,p,size,{{.084f,.757f},{.164f,.788f},{.171f,.824f},{.076f,.853f},
              {.12f,.916f},{.118f,.97f},{.084f,1.014f},{.04f,1.058f},{.002f,1.16f}},gold);
    for(int i=0;i<6;i++){
        float a=step*i+30,b=a+step;
        V u=at(a,.503f,.458f),v=at(b,.503f,.458f),w=at(b,.475f,-.429f),q=at(a,.475f,-.429f);
        V n=dir((a+b)*.5f);
        m.face(u,v,w,q,n,silk,{0,0},{1,1});
        m.tube(q,u,.031f*size,bronze,8,false);
        V column=at(a,.478f,-.39f);
        m.tube(column,column.up(.074f*size),size*.041f,gold,8,false);
        // Vertical ribs turn into raised seams over the cap.
        V l=at(a,.775f,.594f),k=at(a,.452f,.639f);
        m.tube(l,k,.017f*size,bronze,5,false);
        m.tube(k,at(a,.15f,.784f),.016f*size,bronze,5,false);
        V f=n*(size*.009f);
        for(float h:{.12f,.86f,.90f})m.tube(mix(u,q,h)+f,mix(v,w,h)+f,size*.009f,bronze,5,false);
        for(float side:{0.f,1.f}){
            V x=mix(u,v,side),y=mix(q,w,side);
            m.tube(mix(x,y,.291f)+f,mix(mix(u,q,.12f),mix(v,w,.12f),.5f+(side-.5f)*.42f)+f,size*.012f,bronze,5,false);
        }
    }
}
inline void railBeam(Mesh& m,V a,V b,float w,float h,Mat wood){
    V axis=(b-a).unit(),s=axis.right().unit(),n=axis.cross(s).unit();
    V2 section[]={{-.5f,-.37f},{-.5f,.37f},{-.413f,.5f},{.413f,.5f},{.5f,.37f},{.5f,-.37f},{.413f,-.5f},{-.413f,-.5f}};
    for(int k=0;k<8;k++){
        V2 u=section[k],v=section[(k+1)%8];V r=s*(u.x*w)+n*(u.y*h),t=s*(v.x*w)+n*(v.y*h);
        V norm=(s*(u.x+v.x)+n*(u.y+v.y)).unit();
        m.quad(a+r,b+r,b+t,a+t,k%2?wood*1.145f:wood,norm);
    }
}
inline void postShoe(Mesh& m,V p,float thick,float side,bool tall){
    float w=thick*1.23f;
    m.box(p.up(.11f),{w,.238f,w},patina);
    m.box(p.up(.234f),{w+.023f,.028f,w+.023f},bronze);
    m.box(p.up(.254f),{w-.008f,.016f,w-.008f},gold);
    m.box(p.up(.027f),{w+.039f,.047f,w+.039f},bronze);
    V to=-X*side;
    for(float height:{.089f,.188f}){
        V f=p.up(height)+to*(w*.505f);
        m.tube(f,f+to*.008f,.023f,bronze,10);
        m.tube(f,f+to*.016f,.014f,gold,6);
    }
    if(tall){
        V a=p.up(.335f);
        m.box(a,{thick+.013f,.057f,thick+.013f},bronze);
        m.box(a,{thick+.015f,.012f,thick+.015f},gold);
    }
}
