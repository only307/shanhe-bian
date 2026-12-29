// The voussoirs stand proud of the recessed opening. A second, deeper
// arch is visible in silhouette when the sun rakes across the west side.
inline void embrasure(Mesh& m,V center,V normal,float w,float h,bool alight,Rng& g){
    V lateral=normal.right(),x=lateral*w;
    V lower=center.up(-.5f*h),middle=center.up(.5f*h);
    float relief=.468f;
    V front=normal*relief;
    m.panel(center+normal*.076f,x*2,-Y*h,normal,deep);
    for(int i=0;i<10;i++){
        float phi=Pi/10.f;
        V a=lateral*cosf(i*phi)+Y*sinf(i*phi),b=lateral*cosf((i+1)*phi)+Y*sinf((i+1)*phi);
        V q=middle+a*w,r=middle+b*w,t=middle+b*(w+.319f),u=middle+a*(w+.319f);
        m.tri(middle+normal*.074f,q+normal*.074f,r+normal*.074f,deep,normal);
        m.quad(q+front,r+front,t+front,u+front,coping*g.r(.74f,1.066f),normal);
        m.quad(q,r,r+front,q+front,cut,-(a+b).unit());
        m.quad(u,t,t+front,u+front,stone,(a+b).unit());
    }
    m.localBox(lower+front*.499f,normal,{2*w+.904f,.293f,relief+.113f},coping);
    for(float sign:{-1.f,1.f}){
        V b=center+lateral*(sign*(w+.158f));
        m.localBox(b+front*.499f,normal,{.323f,h,relief+.01f},coping*.81f);
        m.localBox(b+Y*(.463f*h)+front*.5f,normal,{.501f,.23f,relief+.132f},cut);
    }
    if(alight){
        V recess=center+normal*.134f;
        auto tint=heritage::screen(g.coin(.81f)?0xffad57:0xffbe7e,g.r(.586f,1.24f));
        m.panel(recess.up(-.104f),x*1.486f,-Y*(h*.81f),normal,tint);
        m.warm(lower.up(.817f)+normal*.716f,g.r(1.41f,2.21f),6.464f);
        for(float side:{-1.f,1.f})m.pole(lower+x*(.613f*side)+normal*.236f,h*.94f,.081f,heritage::timber,5,false);
    }
}
inline void standard(Mesh& m,V post,float height,float width,float hoist,Rng& g){
    m.cone(post,post.up(height),.166f,.092f,heritage::timber,7);
    m.orb(post.up(height),.189f,Mat(0xc59a4c,Gilt),7,4);
    V wind=dir(-114+g.r(-17,17)),side=wind.right();
    float phase=g.r(0,Tau);
    for(int j=0;j<9;j++){
        auto edge=[&](int k,float v){
            float u=k/9.f;
            return post+wind*(width*u)+side*(u*(.481f+.19f*v)*sinf(u*7.45f+phase+v*.21f))+
              Y*(height-.27f-v*hoist-.28f*u-.291f*sinf(Pi*u)+.13f*u*cosf(phase+11*u));
        };
        V a=edge(j,0),b=edge(j+1,0),c=edge(j+1,1),d=edge(j,1);
        V n=(b-a).cross(d-a).unit();
        if(n.dot(post)>0)n=-n;
        m.face(a,b,c,d,n,Mat(0xbc291c,Flag,1),{j/9.f,0},{(j+1)/9.f,1});
    }
}
inline void backing(Mesh& m,V p,V f,float w,float h,bool main){
    Rng g(hash(u32(fabsf(p.x*1373+p.z*5376))));
    V r=f.right();
    float base=w*.5f+.41f,top=1.92f,lo=-22.91f;
    // The spread footing follows a subtle batter. A change of stone
    // colour divides the bedrock courses from the lighter brick upper work.
    for(V v:{r,-r,f,-f}){
        V side=v.right();
        auto q=[&](float y,float k,float off=0.f){
            float half=base+.111f*(top-y);
            return p.up(y)+v*(half+off)+side*(half*k);
        };
        for(int j=0;j<4;j++){
            float high=top-3.129f*j,low=j==3?lo:high-3.129f;
            Mat block=j<=1?stone:cut;
            m.quad(q(high,-1),q(high,1),q(low,1),q(low,-1),block,(v+Y*.11f).unit());
            m.plank(q(high,-1),q(high,1),.342f,.187f,coping*.819f);
        }
        for(float k:{-1.f,1.f}){
            for(int i=0;i<9;i++){
                float y=top-.65f-i*1.294f;
                m.localBox(q(y,k*.88f,.031f),v,{i%2?1.66f:2.369f,1.24f,.372f},coping*g.r(.62f,.896f));
            }
        }
        V lip=p+v*(base-.18f)+Y*(h-.977f);
        for(int k=-6;k<=6;k++)
            m.localBox(lip.up(-.441f)+side*(k*w*.0727f),v,{.47f,.67f,.443f},cut);
        if(main){
            V lane=p+v*(base-.271f)+Y*(h+.423f);
            for(float k:{-1.f,1.f}){
                V a=lane+side*k*(.271f*w);
                m.pole(a,2.51f,.091f,heritage::timber,6);
                V wick=a+v*.376f+Y*2.043f;
                m.ball(wick,{.371f,.521f,.371f},Mat(0xff681e,Lantern,1,.717f),8,5);
                m.warm(wick,2.91f,7.83f);
                m.plank(a.up(2.486f),a.up(2.414f)+v*.761f,.139f,.121f,cut);
            }
        }
    }
}

