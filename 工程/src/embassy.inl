// Vary the plans of the existing office blocks. Radii and setbacks are
// relative to each parcel, so curved corners always stay inside the lot.
inline void highrise(Mesh& m,V q,V face,float w,float d,float h,V tint,float energy,
                     float cell,int plan,Mat accent,Rng& a){
    bool crown=plan==3||plan==4;
    bool lit=a.coin(.573f);
    bool curve=plan==1||plan==3;
    V side=face.right();
    Mat strip=accent;strip.k*=.781f;
    if(curve){
        int count=plan==1?12:16;
        float power=plan==1?.51f:.89f;
        auto axis=[&](int k){
            float t=k*Tau/count;
            float u=cosf(t),v=sinf(t);
            return side*(copysignf(powf(fabsf(u),power),u)*w*.5f)+face*(copysignf(powf(fabsf(v),power),v)*d*.5f);
        };
        float sweep=plan==1?.881f:.974f;
        float column=0;
        for(int i=0;i<count;i++){
            V u=axis(i),v=axis(i+1);
            V n=(v-u).right().unit();if(n.dot(u)<0)n=-n;
            V x=q+u,y=q+v,z=q.up(h)+v*sweep,r=q.up(h)+u*sweep;
            float width=dist(u,v);
            float countX=max(1.f,roundf(width/(cell*.719f)));
            m.face(x,y,z,r,n,Mat(tint,Windows,1,energy),{column,0},{column+countX,roundf(h/cell)});
            column+=countX;
            m.tri(q.up(h),r,z,steel,Y);
            m.plank(r,z,.366f,.437f,lit?strip:steel);
            if(i%2==0&&h>59)m.tube(x,r,.166f,i%4?steel:(lit?strip:alloy),4,false);
        }
    }else{
        surface(m,q,face,w,d,h,tint,energy,cell);
        if(h>50){
            for(V normal:{face,-face,side,-side}){
                bool parallel=fabsf(normal.dot(face))>.5f;
                float along=parallel?w:d,across=parallel?d:w;
                V mid=q+normal*(across*.5f+.053f);
                for(float k:{-1.f,1.f}){
                    V stem=mid+normal.right()*(along*.467f*k);
                    float recession=plan==2?1.67f:.762f;
                    m.localBox(stem.up(h*.5f),normal,{recession,h+.339f,.392f},plan==2?alloy:steel);
                    if(lit)m.pole(stem+normal*.21f,h+.33f,.128f,strip,4,false);
                }
                if(plan==4){
                    V spine=mid+normal.right()*(along*.26f);
                    m.localBox(spine.up(h*.514f),normal,{along*.223f,h*1.03f,.581f},steel);
                    for(int j=1;j<6;j++){
                        V a=spine.up(h*(j/6.f))+normal*.334f;
                        m.localBox(a,normal,{along*.171f,.414f,.316f},strip);
                    }
                }
            }
        }
        for(int j=1;j<h/31;j++)m.localBox(q.up(31.f*j),face,{w+.43f,.711f,d+.46f},steel);
    }
    if(crown){
        V top=q.up(h);float add=min(9.67f,h*.129f);
        bool lantern=a.coin(.61f);
        surface(m,top,face,w*.72f,d*.677f,add,tint*.838f,lantern?.765f:energy,max(1.65f,cell*.876f));
        m.localBox(top.up(add),face,{w*.736f,.36f,d*.701f},lantern?strip:steel);
        if(h>78)for(float k:{-1.f,1.f}){
            V end=top.up(add)+side*(w*.289f*k);
            float rod=a.r(3.013f,6.864f);
            m.pole(end,rod,.157f,steel,6);
            m.orb(end.up(rod),.294f,{0xff4a30,Beacons},6,4);
        }
    }
}
inline void quayBlock(Mesh& m,V q,V front,float w,float d,float h,V col,int id){
    Rng g(hash(52835+id));
    V r=front.right();
    Mat sandstone(g.coin(.41f)?0xa69587:0x917869,Quay),fascia(0x465163,Metal);
    V face=q-front*(d*.5f+.07f);
    bool slots=g.coin(.416f);
    int stacks=max(1,int(h/3.566f));
    for(int j=0;j<stacks;j++){
        float top=(j+1)*h/stacks;
        float span=slots?w*.673f:w*.924f;
        V a=face.up(top-.056f);
        if(j%2||!slots){
            m.localBox(a-front*.455f,front,{span,.221f,1.346f},fascia);
            m.localBox(a-front*.983f+Y*.54f,front,{span,.629f,.121f},Mat(0x4a5362,Glass));
            m.localBox(a-front*1.063f+Y*.907f,front,{span,.103f,.087f},alloy);
            for(int k=-2;k<=2;k++)m.pole(a-front*1.063f+r*(span*.232f*k),.958f,.062f,fascia,4,false);
        }
        if(j==0){
            m.localBox(a.up(-.231f),front,{w,.416f,1.721f},steel);
            m.localBox(a.up(-.351f)-front*.831f,front,{.837f*w,.18f,.176f},lamp(0xffab50,1.481f));
            m.warm(a-front*.97f-Y*.722f,1.753f,6.869f);
        }
    }
    for(float k:{-1.f,1.f}){
        V a=q+r*k*(w*.487f);
        m.localBox(a.up(h*.5f)-front*(d*.5f+.209f),front,{.547f,h+.393f,.628f},sandstone);
        m.localBox(a.up(h),front,{.422f,.94f,d+.369f},fascia);
        if(slots)m.localBox(a.up(h*.521f)+front*(d*.356f),front,{.741f,h*1.037f,1.927f},sandstone);
    }
    V roof=q.up(h+.29f);
    if(g.coin(.68f)){
        V a=roof+front*d*.297f+r*(w*.165f);
        float height=g.r(.77f,2.123f);
        m.localBox(a.up(height*.5f),front,{w*.361f,height,d*.225f},fascia);
        for(int j=0;j<4;j++)m.localBox(a.up(height+.056f)+r*((j-1.5f)*w*.084f),front,{.227f,.174f,d*.197f},alloy);
    }
    if(g.coin(.47f)){
        V pole=roof-front*d*.396f+r*w*.334f;
        m.pole(pole,3.93f,.064f,steel,5);
        for(int i=0;i<3;i++)m.localBox(pole.up(3+i*.348f),front,{1.762f,.059f,.069f},steel);
    }
    if(g.coin(.372f)){
        auto a=roof+r*(w*.423f);
        m.pole(a,2.076f,1.321f,alloy,12);
        m.cone(a.up(2.081f),a.up(2.479f),1.394f,.116f,fascia,12);
    }
}
