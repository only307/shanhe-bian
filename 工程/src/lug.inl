// One source model provides the anatomy, fishing net, bare feet and carried creel.
inline void ferryman(Mesh& m,V foot,V f,float size,bool cape){
    V r=f.right();
    auto q=[&](float x,float y,float z){return foot+(r*x+f*z+Y*y)*size;};
    size_t first=m.verts.size();
    field::put(m,field::NetMan,foot,f,{0,1.886f*size,0},cape?white:V{.877f,.965f,1});
    // Fit a woven conical crown over the original wide brim.
    for(size_t i=first;i<m.verts.size();++i){
        auto& v=m.verts[i];
        float h=(v.pos.y-foot.y)/size;
        v.pos.y-=size*smooth(1.719f,1.87f,h)*.109f;
    }
    const Mat plait(0xddad64,Basketwork,.651f,0),reedCord(0x896243,Basketwork,.37f,0);
    V brim=q(0,1.672f,-.022f),tip=q(.021f,1.931f,-.041f);
    m.cone(brim,tip,.346f*size,.031f*size,plait,24);
    m.ring(brim,Y,.341f*size,.009f*size,reedCord,24,4);
    m.ring(mix(brim,tip,.417f),Y,.218f*size,.011f*size,reedCord,22,4);
    if(!cape)return;
    Rng g(9131);
    // Three irregular tiers of sedge, open at the throat and at the net.
    for(int k=0;k<3;k++){
        float h=1.536f-.193f*k;
        for(int j=0;j<34;j++){
            float a=(.744f+j*.141f),b=a+.143f;
            float w=.147f+.093f*k;
            float dy=g.r(.274f,.378f);
            auto corner=[&](float angle,float z){
                float v=w+(.201f-k*.016f)*z;
                return q(sinf(angle)*v*1.094f,h-z*dy,-.062f+v*cosf(angle)*.818f);
            };
            V n=(r*sinf(a)+f*cosf(a)+Y*.347f).unit();
            Mat tint=Mat(0xa3783c,Basketwork,1,.2f)*g.r(.682f,1.257f);
            m.face(corner(a,0),corner(b,0),corner(b,1),corner(a,1),n,tint,{0,0},{.103f,.59f});
        }
    }
}

// A fully battened, high-peaked lug. Points along each spar are shared by
// the cloth, lacings and standing lines. The lamp and helmsman heave with
// the hull. No part of the assembly rotates as the eye moves around it.
inline void lug(Mesh& m,V p,V f,float s){
    V r=f.right();
    auto local=[&](float x,float y,float z){return p+(r*x+Y*y+f*z)*s;};
    const Mat bamboo(0xc28d53,OldTimber,.719f),tar(0x332220,OldTimber,.461f);
    const Mat coir(0xb28b57,Basketwork,.31f,.2f),bronze(0x95632e,Pewter);
    bool near=p.z<0,upper=s<1.31f&&!near;
    V aft=upper?(-f*.937f+r*.35f):near?(-f*.864f-r*.51f):(-f*.834f-r*.551f);
    aft=aft.unit();
    V pressure=aft.right();
    if(pressure.dot({.94f,0,.384f})<0)pressure=-pressure;
    V axis=local(0,0,.289f);
    auto step=[&](float y){return axis.up(s*y);};
    m.localBox(step(.557f),f,V{.536f,.39f,.57f}*s,tar);
    m.cone(step(.33f),step(8.547f),.098f*s,.049f*s,timber,11);
    for(float y:{.754f,1.044f,5.08f,7.98f,8.478f}){
        float w=.109f-y*.0057f;
        m.cone(step(y-.042f),step(y+.042f),w*s,w*s,bronze,8,false);
    }
    // At the mast, the lee face of the batten remains at a constant
    // clearance. Most of the draft is in the textile between the spars.
    const float heads[]={1.296f,2.156f,3.047f,3.96f,4.852f,5.697f,6.473f,7.145f};
    const float slopes[]={.024f,.031f,.049f,.077f,.129f,.24f,.407f,.697f};
    const float leading[]={1.01f,1.087f,1.135f,1.16f,1.181f,1.176f,1.11f,.886f};
    const float trailing[]={2.968f,3.127f,3.252f,3.394f,3.436f,3.377f,3.117f,2.537f};
    auto spar=[&](int j,float u){
        float x=mix(-leading[j],trailing[j],u);
        float twist=.016f*(j-2.78f);
        float chamber=.153f+.019f*j*x/7.f+.046f*x*(1-x*.31f)+twist*x;
        return step(heads[j]+slopes[j]*x)+aft*(s*x)+pressure*(s*chamber);
    };
    auto sleeve=[&](int j,float u,float v){
        V q=mix(spar(j,u),spar(j+1,u),v);
        float belly=4*u*(1-u)*(1.223f-.428f*u);
        float wave=.016f*sinf(u*35.f+v*.481f-.56f*j)+.006f*sinf(86*u+v*.62f);
        float draft=(.25f+.026f*sinf(j*4.1f))*(upper?.744f:1.f);
        float fold=sinf(Pi*v)*(belly*draft+wave);
        return q+pressure*(s*(.028f+fold))+aft*(s*.008f*fold);
    };
    constexpr int width=18,rows=6;
    V dye=rgb(near?0xc98a51:upper?0xcea679:0xb65f38);
    for(int j=0;j<7;j++){
        float k=.968f+.043f*sinf(2.77f*j)+.008f*j;
        Mat zone(dye*k,Sail,1,near?.64f:upper?.21f:.94f);
        for(int t=0;t<=rows;t++)for(int i=0;i<=width;i++){
            float v=float(t)/rows,u=float(i)/width;
            auto a=sleeve(j,u+.008f,v)-sleeve(j,u-.008f,v);
            auto b=sleeve(j,u,v+.013f)-sleeve(j,u,v-.013f);
            V n=a.cross(b).unit();
            if(n.dot(pressure)<0)n=-n;
            float ao=.912f+.087f*sinf(v*Pi);
            u32 q=m.vert(sleeve(j,u,v),n,zone,{u,v+j},ao);
            if(t&&i)m.id4(q-width-2,q-width-1,q,q-1);
        }
        for(float edge:{0.f,1.f}){
            m.tube(spar(j,edge),spar(j+1,edge),s*.027f,coir,5,false);
            m.tube(sleeve(j,edge,0),sleeve(j,edge,1),s*.018f,tar,5,false);
        }
    }
    V sheetPoint=local(-.201f,.82f,-4.417f);
    m.pole(local(-.201f,.57f,-4.417f),.476f*s,.059f*s,tar,8);
    m.ring(sheetPoint,Y,.072f*s,.025f*s,coir,11,5);
    for(int j=0;j<8;j++){
        float radius=s*((j==7||j==0)?.062f:.032f);
        for(int a=0;a<7;a++){
            float k=a/7.f,l=(a+1)/7.f;
            m.tube(spar(j,a?k:k-.023f),spar(j,a==6?l+.036f:l),radius,j==7?bamboo:timber,6,false);
        }
        // Short parrels keep the battens to leeward but allow them to slide.
        float u=leading[j]/(trailing[j]+leading[j]);
        V ring=step(heads[j]);
        m.ring(ring,Y,s*(.108f-.0046f*j),s*.021f,coir,11,4);
        for(float side:{-1.f,1.f})
            m.tube(ring-pressure*(s*.04f)+aft*(side*s*.074f),spar(j,u+.062f*side),.018f*s,coir,4);
        V end=spar(j,1);
        m.ring(end,(end-spar(j,.91f)).unit(),radius+.008f*s,.013f*s,coir,8,4);
        if((j&1)==1&&j!=7){
            V point=mix(mix(spar(j-1,1),end,.5f),sheetPoint,.283f);
            m.tube(end,point,.014f*s,coir,4,false);
            m.tube(spar(j-1,1),point,.014f*s,coir,4,false);
            m.cable(point,sheetPoint,.074f*s,.018f*s,coir,6,4);
        }
    }
    V block=step(8.309f)-pressure*(s*.106f);
    m.tube(block,step(8.31f)+pressure*(s*.085f),.068f*s,bronze,7);
    m.cable(block,spar(7,.454f),.024f*s,.023f*s,coir,4,5);
    m.tube(block,step(.695f)-pressure*(s*.138f),.016f*s,coir,4);
    m.cable(block,local(0,.857f,5.186f),.096f*s,.019f*s,coir,10,4);
    m.cable(spar(0,0),local(.124f,.625f,3.761f),.054f*s,.02f*s,coir,8,4);
    m.cable(spar(6,0),step(.615f)-aft*(s*.179f),.05f*s,.014f*s,coir,5,4);
    // Stern light, rudder post, tiller and mooring coils. These details are
    // mounted to the deck, not to a world-space light card.
    V post=local(.486f,.477f,-3.121f);
    V hook=local(.082f,2.116f,-3.167f);
    m.pole(post,1.726f*s,.051f*s,bamboo,7);
    m.tube(hook,local(.601f,2.116f,-3.121f),.037f*s,timber,6);
    m.tube(hook,local(.486f,1.773f,-3.121f),.025f*s,timber,6);
    V lamp=hook.up(-.816f*s);
    field::put(m,field::Hurricane,lamp,r,{0,.829f*s,0});
    m.warm(lamp.up(.261f*s),3.19f,4.482f*s);
    m.pole(local(0,-.47f,-5.38f),1.953f*s,.072f*s,tar,9);
    m.localBox(local(0,-.039f,-5.577f),f,V{.086f,1.243f,.417f}*s,timber);
    m.cone(local(0,1.391f,-5.389f),local(.181f,1.199f,-3.909f),s*.066f,s*.04f,bamboo,8);
    for(int i=0;i<5;i++)m.ring(local(-.336f,.488f+i*.031f,-2.697f),Y,
                                s*(.241f+.025f*sinf(i*2.43f)),s*.022f,coir,19,5);
    if(!upper){
        float z=2.173f,y=.347f+.49f*sq(z/5.4f);
        ferryman(m,local(-.096f,y,z),(f*.73f-r*.683f).unit(),near?.938f:1.017f,!near);
    }
}
