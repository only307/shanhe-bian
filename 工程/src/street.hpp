#pragma once
#include "store.hpp"
#include "vehicles.hpp"
#include "fieldwork.hpp"
#include "land.hpp"
namespace valley::town {
inline void cabinet(Mesh& m,V p,float s){
    m.box(p.up(s*.49f),{.65f*s,s,.303f*s},Mat(0x909693,Metal));
    m.box(p.up(s),{.69f*s,.056f,.355f*s},trim);
    for(int i=0;i<6;++i)m.box(p.up(s*(.66f+i*.037f))+X*.326f*s,{.011f,.013f,.21f*s},iron);
}
inline void streetLamp(Mesh& m,V p,float x){
    Mat steel(0x434852,Metal),base(0x727171,Metal);
    m.pole(p,1.04f,.132f,steel,12);
    m.pole(p,.166f,.187f,base,10);
    m.cone(p.up(1),p.up(5.673f),.092f,.057f,steel,12);
    V a=p.up(5.67f);
    for(int j=1;j<=9;j++){
        float v=j*Pi/18.f;
        V b=p.up(5.67f+sinf(v)*.63f)+X*(x*(1-cosf(v))*.69f);
        m.tube(a,b,.061f,steel,9,false);a=b;
    }
    m.tube(a,a+X*x*.79f,.057f,steel,10);
    V q=a+X*x*1.04f;
    m.ball(q,{.589f,.133f,.221f},steel,15,8);
    m.ball(q.up(-.078f),{.489f,.129f,.19f},lamp(0xffdda1,4.62f),16,7);
    m.light(q.up(-2.3f),0xffb36a,7.43f,1.38f);
    m.light(p.up(1.4f)+X*1.43f,0xffc589,6.26f,.56f);
    m.block(p.x-.147f,p.x+.147f,p.z-.147f,p.z+.147f);
    m.batch(Glow|NoCast|Unreflected);m.flare(q.up(-.19f),1.46f,0xffb96f,.77f);m.batch();
}
inline void poleLine(Mesh& m,V p,V end,int id){
    Mat pole(0x8d8778,Cement,2.5f),al(0x888886,Metal),cable(0x272632);
    float h=10.468f;
    m.cone(p,p.up(h+.25f),.161f,.111f,pole,13);
    m.pole(p.up(.714f),.706f,.173f,iron,12);
    for(int j=0;j<3;j++)m.pole(p.up(.788f+.232f*j),.087f,.177f,Mat(0xe5ad35),12);
    for(float y:{3.66f,6.66f,7.671f,9.73f,h})m.pole(p.up(y),.087f,.154f,trim);
    for(int j=0;j<14;j++){
        float y=2.68f+j*.386f,k=(j%2?1.f:-1.f);
        m.tube(p.up(y)+Z*k*.061f,p.up(y)+Z*k*.331f,.014f,trim,6);
    }
    for(int tier=0;tier<2;tier++){
        V a=p.up(h-tier*1.442f);
        m.box(a,{2.43f,.102f,.094f},trim);
        for(float k:{-1.f,1.f})m.plank(a+X*k*.876f,a.up(-.61f),.051f,.054f,trim);
        for(float x:{-1.027f,-.466f,.937f}){
            V q=a+X*x;
            m.pole(q,.257f,.043f,al);
            for(int j=0;j<3;j++)m.pole(q.up(.086f+j*.046f),.029f,.081f,porcelain);
            if(end.z>p.z)m.cable(q.up(.249f),q.up(.249f)+(end-p),tier?.862f:1.28f,tier?.017f:.014f,cable,20,4);
        }
    }
    if(id%2==0){
        for(float x:{-.49f,.504f}){
            V b=p.up(7.571f)+X*x;
            m.pole(b,.992f,.254f,al,14);
            for(float y:{.047f,.14f,.89f,.978f})m.pole(b.up(y),.044f,.285f,trim,12);
            m.pole(b.up(.98f),.15f,.077f,porcelain);
            m.cable(b.up(1.148f),p.up(9.293f)+X*(x*2),.18f,.031f,cable,5);
            m.tube(b.up(.104f),p.up(7.684f),.037f,trim);
        }
    }
    for(int j=0;j<5;j++){
        V a=p.up(7.128f+j*.267f)+X*(j%2?.188f:-.181f);
        if(end.z>p.z)m.cable(a,a+(end-p),j*.192f+.426f,j==0?.038f:.018f,cable,20,5);
        m.box(p.up(7.128f+j*.267f),{.438f,.071f,.065f},al);
        if(id&&j<2){
            // Clamp the branches to real wall fixings. The shop has just one storey.
            const float x[]={0,-11.39f,-11.62f,-11.74f,-11.74f,-11.16f};
            const float z[]={0,-260.71f,-236.11f,-218.12f,-194.23f,-180.84f};
            V b{x[id],p.y+(id==3?3.81f:5.66f),z[id]+(j?1.f:-1.f)*1.325f};
            m.box(b,{.362f,.207f,.16f},trim);
            m.tube(b,b+X*.34f,.037f,porcelain);
            m.cable(a,b+X*.33f,.355f,.018f,cable,11,5);
        }
    }
    m.box(p.up(1.918f)+X*.142f,{.091f,.521f,.309f},trim);
    m.sign(p.up(1.918f)+X*.193f,X,.292f,.363f,10);
    m.block(p.x-.184f,p.x+.184f,p.z-.184f,p.z+.184f);
    m.batch();
}
inline void pavement(Mesh& m){
    float y=Harbour;
    Mat paint(0xe5e2ce,Plaster),yellow(0xffb545,Paving),concrete(0xb6afa4,Cement,2.6f);
    m.box({-4,y-.503f,-232},{14.8f,.949f,128},{0x585764,Asphalt,3.511f});
    m.box({-11.46f,y-3.5f,-232},{29.89f,6.74f,128},{0x797878,Cement,4.5f});
    m.box({.967f,y-.155f,-232},{4.88f,.31f,128},{0xa9a29b,Paving,2.28f});
    m.box({-10.28f,y-.16f,-232},{3.46f,.32f,128},{0xa19b95,Paving,2.3f});
    m.box({-6.07f,y-.047f,-170.186f},{9.41f,.096f,4.38f},{0xa29b89,Paving,2.12f});
    for(float x:{-8.53f,-1.48f}){
        for(int j=0;j<117;j++)m.box({x,y-.047f,-284.5f+j},{.175f,.153f,.993f},concrete,1|16|32);
        float s=x< -3?1.f:-1.f;
        m.panel({x+s*.477f,y-.021f,-228},X*.11f,Z*111,Y,paint,{0,0},{.1f,56});
        for(int j=0;j<12;j++){
            float z=-268.4f+j*8.11f;
            m.box({x+s*.253f,y-.033f,z},{.291f,.021f,.83f},shade);
            for(int k=0;k<12;k++)m.box({x+s*.253f,y-.02f,z+k*.069f-.378f},{.288f,.012f,.031f},trim,1);
        }
    }
    for(int j=0;j<17;j++){
        float z=-276+j*5.97f;
        if(z> -185&&z< -174)continue;
        m.panel({-5.068f,y-.021f,z},X*.107f,Z*2.32f,Y,paint);
    }
    for(int j=0;j<8;j++){
        m.panel({-7.721f+j*.762f,y-.019f,-178},X*.421f,Z*2.83f,Y,paint);
    }
    m.panel({-6.664f,y-.019f,-181.52f},X*2.92f,Z*.331f,Y,paint);
    for(float z:{-252.f,-230.3f,-212.7f,-193.3f,-183.f}){
        V q{-3.64f,y-.021f,z};
        m.pole(q.up(-.007f),.012f,.329f,iron,28);
        for(int u=1;u<=4;u++)m.ring(q.up(.006f),Y,.074f*u,.008f,trim,28,4);
        for(int k=0;k<12;k++)m.tube(q+dir(k*30.f)*.13f,q+dir(k*30.f)*.268f,.012f,trim,4);
    }
    m.batch();
    for(int j=0;j<85;j++){
        V p0{-.769f,y+.007f,-257.5f+j};
        m.box(p0,{.33f,.015f,.987f},yellow,1);
        for(float a:{-.102f,-.038f,.038f,.102f})
            for(float b:{-.25f,.25f})m.box(p0+X*a+Z*b+Y*.01f,{.026f,.015f,.398f},yellow,61);
    }
    // Studded tactile warning pads at the crossing and the end of the guide strip.
    for(float z:{-178.5f,-177.5f,-172.54f}){
        for(int j=0;j<3;j++){
            V q{-.769f+(j-1)*.328f,y+.024f,z};
            m.box(q,{.321f,.024f,.981f},yellow);
            for(int b=0;b<11;b++)for(int a=-1;a<=1;a++)
                m.pole(q+X*(a*.082f)+Z*(b*.087f-.445f)+Y*.01f,.014f,.022f,Mat(0xe49a31,Paving,.34f),6);
        }
    }
    // White diamond-shaped road marking warning of the crosswalk.
    for(float z:{-211.32f,-199.32f}){
        V origin{-3.329f,y-.022f,z};
        for(float k:{-1.f,1.f})for(float side:{-1.f,1.f})
            m.plank(origin+Z*1.711f*k,origin+X*.638f*side,.142f,.005f,paint);
    }
    for(int j=0;j<25;j++){
        float z=-265+j*4.01f;
        m.box({2.978f,y+.076f,z},{.858f,.179f,4.004f},Mat(0xa79e94,Scree,3));
    }
    m.batch();
    // River rail with a low curb, green-black balusters and a galvanised handrail.
    Mat rail(0x364747,Metal,2,.61f);
    for(int j=0;j<=60;++j){
        float z=-288+j*2.f;
        V a{3.247f,y+.197f,z};
        m.box(a.up(.415f),{.088f,.98f,.098f},rail);
        m.box(a.up(.041f),{.176f,.117f,.179f},trim);
        m.box(a.up(.895f),{.121f,.096f,.137f},rail);
        if(j<60){
            m.tube(a.up(.921f),a.up(.921f)+Z*2,.048f,whiteMetal,9,false);
            for(float height:{.171f,.658f})m.box(a.up(height)+Z,{.05f,.043f,2.f},rail);
            for(int k=1;k<12;++k)m.box(a.up(.409f)+Z*(k/6.f),{.022f,.49f,.026f},rail);
        }
        if(j%10==0)m.batch();
    }
    for(float z:{-249.8f,-226.86f,-214.4f,-193.7f,-176.6f}){
        streetLamp(m,{-1.208f,y,z},-1.f);
    }
    for(int j=0;j<6;++j){
        V a{-8.84f,y,-279.6f+j*20.9f};
        poleLine(m,a,j==5?a:a+Z*20.9f,j);
    }
    for(int k=0;k<5;k++){
        float lamps[]={-249.8f,-226.86f,-214.4f,-193.7f,-176.6f};
        int j=int(roundf((lamps[k]+279.6f)/20.9f));
        V a{-8.84f,y+7.339f,-279.6f+j*20.9f},b{-1.208f,y+5.449f,lamps[k]};
        m.cable(a,b,.737f,.015f,iron,14,5);
        m.cable(a.up(.16f),b.up(-.096f),.614f,.011f,shade,14,5);
    }
    m.batch();
}
inline void neighborhood(Mesh& m,const World& w){
    float y=Harbour;Rng g(815);
    auto home=[&](float x,float z,float width,float depth,int stories,u32 tint,int mtl,bool flat,int type){
        House unit(m,{x,y,z},X,g.i(0,99999));
        unit.building(width,depth,stories,Mat(tint,mtl,mtl==Brick?2.17f:3.28f),flat,true,type);
    };
    home(-11.51f,-262.4f,10.24f,9.11f,3,0xb9b6af,Plaster,true,0);
    Shop noodle(m,{-11.67f,y,-250.678f},X,446);noodle.restaurant();
    home(-11.76f,-236.77f,15.98f,10.92f,4,0xc0a087,Brick,true,1);
    Shop market(m,{-11.873f,y,-220.71f},X,226);market.nagisa();
    home(-11.48f,-205.49f,12.865f,9.66f,3,0xdccfb6,Plaster,true,2);
    home(-11.876f,-193.64f,9.21f,8.7f,2,0x99a9a7,Plaster,false,3);
    home(-11.3f,-182.8f,9.752f,10.9f,2,0xe4d3b3,Plaster,false,3);
    Shop cafe(m,{-11.3f,y,-182.8f},X,71);
    cafe.box(1.74f,2.49f,.554f,5.33f,.83f,1.037f,wood);
    cafe.sign(1.74f,2.49f,1.083f,5.28f,.777f,11,.82f);
    for(float x:{.1f,1.1f,2.1f,3.1f})cafe.box(x,2.127f,.951f,.962f,.211f,.104f,Mat(0x9b5439));
    for(float z:{-240.73f,-239.63f,-211.01f}){
        Shop machine(m,{-10.41f,y,z},X,78);
        machine.vending(0,0,z!=-239.63f);
        m.block(-10.74f,-10.013f,z-.533f,z+.533f);
    }
    m.block(-11.54f,-10.38f,-255.69f,-245.65f); // curtain and menus
    for(float z:{-254.598f,-253.488f,-247.868f,-246.758f})
        m.block(-11.f,-10.317f,z-.253f,z+.253f);
    m.block(-11.72f,-10.86f,-215.94f,-214.46f); // recycling bins
    // Projecting sign on a post, visible long before arriving at the shop.
    V signPost{-9.1f,y,-226.48f};
    m.pole(signPost,6.59f,.103f,whiteMetal,12);
    m.pole(signPost,.47f,.177f,trim,12);
    m.box(signPost.up(5.832f),{2.307f,1.413f,.349f},cream);
    m.box(signPost.up(4.692f),{1.572f,.651f,.327f},iron);
    for(float s:{-1.f,1.f}){
        m.sign(signPost.up(5.832f)+Z*s*.18f,Z*s,2.259f,1.36f,0,1.19f);
        m.sign(signPost.up(4.692f)+Z*s*.17f,Z*s,1.526f,.606f,1,1.04f);
    }
    m.block(-9.26f,-8.94f,-226.62f,-226.34f);
    m.batch();
    // Street lots behind the playable pavement, and a looser strip on the far bank.
    for(int row=0;row<4;row++){
        float z=-304+g.r(0,8);
        while(z< -176){
            float x=-28.44f-row*13.88f+g.r(-.96f,.92f);
            float width=g.r(7.93f,13.3f),depth=g.r(7.52f,10.29f);z+=width*.5f;
            V mid{x-depth*.5f,0,z};
            if(w.plinth(m,mid,X,width,depth,2.44f,.36f)){
                V p=mid+X*(depth*.5f);int type=g.i(0,5);
                House b(m,p,X,g.i(0,84121));
                b.building(width,depth,type<2?g.i(3,5):2,Mat(mix(rgb(0x736458),rgb(0xe2ded3),g.r()),Plaster),type<2,false,1);
            }
            z+=width*.5f+g.r(1.12f,4.97f);
        }
    }
    for(int row=0;row<2;row++)for(float z=-331;z< -145;){
        float width=g.r(6.9f,12.79f);z+=width*.5f;
        float x=riverbank(z)+10.486f+row*15.11f+g.r(0,2);
        float depth=g.r(6.5f,9.08f);
        V mid{x+depth*.5f,0,z};
        if(w.plinth(m,mid,-X,width,depth,2.32f,.79f)){
            House b(m,mid-X*(depth*.5f),-X,g.i(0,33867));
            b.building(width,depth,g.coin(.22f)?3:g.i(1,2),
                Mat(mix(rgb(0x8d8882),rgb(0xeae2ce),g.r()),Plaster),g.coin(.27f),false,1);
        }
        z+=width*.5f+g.r(1.23f,6.9f);
    }
    m.batch();
    V lastMast{};bool haveMast=false;
    for(int i=0;i<43;i++){
        float z=-338+i*5.514f;
        V a=w.on({riverbank(z)+5.33f,0,z});
        if(a.y<.3f||a.y>8||w.norm(a).y<.87f){haveMast=false;continue;}
        if(i%4==1){
            m.pole(a,5.16f,.087f,trim,8);
            m.pole(a.up(5.12f),.387f,.174f,lamp(0xffb964,4),8);
            m.box(a.up(5.2f),{.782f,.154f,.093f},whiteMetal);
        }
        if(i%6==0){
            m.pole(a,9.22f,.126f,trim,8);
            m.box(a.up(8.97f),{2.166f,.072f,.063f},iron);
            if(haveMast)for(int k=-1;k<=1;k++)m.cable(a.up(9.11f)+X*float(k)*.88f,lastMast.up(9.11f)+X*float(k)*.88f,1.51f,.028f,iron,12,4);
            haveMast=true;lastMast=a;
        }
    }
    m.batch();
}
inline void furnishings(Mesh& m,const World& w){
    float y=Harbour;
    Rng g(811);
    for(float z:{-253.73f,-246.36f,-234.101f,-206.384f,-181.276f}){
        if(z== -234.101f||z== -181.276f||z== -206.384f){
            m.batch(Vehicle);
            u32 id=z==-206.384f?field::Scooter:z==-234.101f?field::Bike:field::ChildBike;
            field::put(m,id,{-9.605f,y,z},dir(id==field::Bike?175.1f:6.81f));
            m.block(-10.039f,-9.171f,z-.903f,z+.903f);
            m.batch();
        }else bicycle(m,{-9.605f,y,z},dir(g.r(-11.36f,10.68f)),g.coin()?0x53958a:0xb7a798);
    }
    m.batch();
    // Street collection box at the entrance to the shops.
    V post{-9.356f,y,-208.924f};
    Mat vermilion(0xab2f20,Car);
    m.pole(post,.677f,.112f,iron,10);
    m.pole(post,.11f,.196f,trim,12);
    m.box(post.up(1.064f),{.419f,.856f,.626f},vermilion);
    m.box(post.up(1.499f),{.463f,.071f,.675f},vermilion);
    for(float k:{-1.f,1.f}){
        V top=post.up(1.344f)+Z*(k*.153f);
        m.box(top+X*.214f,{.019f,.057f,.253f},shade);
        m.box(top.up(.041f)+X*.262f,{.105f,.035f,.253f},iron);
        m.box(top.up(-.069f)+X*.217f,{.013f,.046f,.227f},cream);
    }
    m.box(post.up(.901f)+X*.22f,{.025f,.192f,.32f},cream);
    for(int j=0;j<4;j++)m.box(post.up(.833f+.045f*j)+X*.234f,{.008f,.01f,.26f},shade);
    for(float k:{-1.f,1.f}){
        V a=post.up(1.213f)+Z*(k*.316f);
        for(int j=0;j<2;j++)m.box(a.up(.064f*j),{.19f,.024f,.013f},cream);
        m.box(a.up(-.069f),{.027f,.143f,.013f},cream);
    }
    m.block(post.x-.237f,post.x+.319f,post.z-.341f,post.z+.341f);
    m.batch(Vehicle);
    nursery::van(m,{-7.37f,y-.005f,-245.78f},Z,true);
    m.batch(Vehicle);
    field::put(m,field::Pearl,{-7.25f,y-.007f,-231.741f},-Z,{},rgb(0x405879));
    m.block(-8.35f,-6.15f,-234.14f,-229.342f);
    nursery::van(m,{-7.28f,y-.005f,-216.487f},-Z,false);
    m.batch(Vehicle);
    field::put(m,field::Cargo,{-7.25f,y-.006f,-201.536f},-Z,{},rgb(0xfff6e4));
    m.block(-8.218f,-6.282f,-203.424f,-199.641f);
    m.batch(Vehicle);
    field::put(m,field::Pearl,{-7.23f,y-.013f,-188.028f},Z,{2.121f,1.407f,4.667f},rgb(0x932933));
    m.block(-8.301f,-6.16f,-190.376f,-185.666f);
    m.batch();
    // River name plate, tactile crossings and a pointer to the bridge.
    for(int j=0;j<2;j++){
        V p=j?V{-1.23f,y,-188.1f}:V{2.731f,y,-222.934f};
        m.pole(p,2.412f,.052f,whiteMetal);
        m.box(p.up(2.706f),{1.37f,.642f,.072f},trim);
        m.sign(p.up(2.706f)-Z*.039f,-Z,1.348f,.629f,j?2:3,.103f);
        m.sign(p.up(2.706f)+Z*.039f,Z,1.348f,.629f,j?27:3,.103f);
        m.block(p.x-.078f,p.x+.078f,p.z-.078f,p.z+.078f);
    }
    V sign{-8.866f,y,-180.74f};
    m.pole(sign,3.156f,.05f,whiteMetal);
    m.tube(sign.up(2.707f),sign.up(2.707f)-Z*.092f,.371f,whiteMetal,24);
    m.tube(sign.up(2.707f)-Z*.093f,sign.up(2.707f)-Z*.105f,.348f,Mat(0xb94039),24);
    m.box(sign.up(2.707f)-Z*.114f,{.538f,.133f,.026f},Mat(0xe4e0cd));
    m.block(sign.x-.059f,sign.x+.059f,sign.z-.059f,sign.z+.059f);
    for(float z:{-277.872f,-252.533f,-235.678f,-208.45f,-196.06f,-178.286f}){
        V p{2.278f,y,z};
        float len=g.r(2.37f,3.58f);
        m.box(p.up(.214f),{1.01f,.424f,len},Mat(0x83756a,Brick,2.38f));
        m.box(p.up(.435f),{1.09f,.096f,len+.067f},Mat(0xaea798,Cement));
        m.box(p.up(.479f),{.902f,.032f,len-.148f},Mat(0x534531,Turf));
        m.block(p.x-.556f,p.x+.556f,p.z-len*.5f-.031f,p.z+len*.5f+.031f);
        m.batch(Leaves);
        for(int i=0;i<7;i++){
            V t=p.up(.478f)+Z*float(i-3)*(len/8.f)+X*g.r(-.23f,.23f);
            for(int n=0;n<6;n++){
                V q=p.up(.462f)+X*g.r(-.353f,.353f)+Z*((i-3+g.r(-.48f,.48f))*len/8.f);
                float h=g.r(.207f,.413f);
                field::put(m,field::Sward0+g.i(0,5),q,dir(g.r(0,360)),{h*.835f,h,h*.66f});
            }
            field::put(m,field::Buttercups,t,dir(g.r(0,360)),V{0,g.r(.24f,.386f),0});
            V stem=p.up(.482f)+X*(-.286f+.084f*sinf(5.93f*i+z))+Z*((i-3)*len/8.f);
            int form=(int(-z)+i*3)%4;
            float size=(form?.349f:.406f)*(.857f+.29f*rand01(i*633+int(-z)));
            field::put(m,field::Sorrel+form,stem,dir(i*138.74f-z),V{0,size,0},V{.94f,.963f,.87f});
        }
        m.batch();
        if(z==-235.678f||z==-196.06f||z==-252.533f){
            bool tall=z==-196.06f;
            m.batch(Leaves);
            field::put(m,tall?field::Ginkgo:field::Dogwood,p.up(.445f),dir(g.r(0,360)),V{0,tall?6.489f:5.54f,0},
                tall?V{1,.943f,.75f}:V{.94f,.988f,.924f});
            m.batch();
            for(float u:{-1.f,1.f})m.pole(p.up(.44f)+Z*u*.339f,1.57f,.042f,Mat(0x8e714f,Grain),8);
            for(float h:{1.23f,1.69f})m.plank(p.up(h)-Z*.405f,p.up(h)+Z*.405f,.064f,.082f,Mat(0x715336,Grain));
        }
    }
    for(float z:{-242.02f,-248.47f,-228.62f,-213.19f,-198.19f,-190.366f}){
        bool longRow=z==-228.62f||z==-248.47f;
        m.batch(Leaves);
        V base{-10.512f,y,z+.43f};
        field::put(m,longRow?field::PotsB:field::PotsA,base,X,V{0,longRow?.809f:.858f,0});
        m.batch();
        float w=longRow?.973f:.618f;
        m.block(base.x-.439f,base.x+.439f,base.z-w,base.z+w);
    }
    for(float z:{-155.f,-167.f,-174.88f,-266.f,-269.f}){
        V p=V{-12.46f,y,z};
        if(z> -169)p=w.on({-38,0,z});
        if(p.y>0)orchard(m,g,p,g.r(6,9),rgb(0x7e893d),1);
    }
    m.batch();
}
inline void streetEnds(Mesh& m,const World& w){
    float y=Harbour;
    // Turnaround at the southern limit. The pedestrian rail and the road are closed
    // by the same line of old bridge stone.
    for(float x:{-10.f,-7.f,-4.f,-1.f,2.f}){
        V p{x,y,-257.56f};
        m.box(p.up(.174f),{2.94f,.354f,.418f},sill);
        m.box(p.up(.721f),{2.891f,.176f,.125f},whiteMetal);
        for(int k=-1;k<=1;k++)m.box(p.up(.724f)+X*.67f*float(k)+Z*.066f,{.22f,.124f,.017f},Mat(0xc24135));
        for(float s:{-1.f,1.f})m.pole(p+X*s*1.25f,1.016f,.047f,trim);
    }
    // An embankment at the foot of the ascent funnels the old street into the bridge.
    for(int k=0;k<16;k++){
        float z=-181+.8125f*k;
        auto left=[](float t){return V{mix(-10.701f,-3.51f,smooth(-181,-168,t))-.55f,Harbour,t};};
        V a=left(z),b=left(z+.8125f);
        m.plank(a.up(.326f),b.up(.326f),.468f,.648f,Mat(0x908879,Scree,1.7f));
        m.plank(a.up(.68f),b.up(.68f),.587f,.086f,sill);
        if(k>5&&k%3==0){
            V p=a-X*1.322f;m.box(p.up(.186f),{1.61f,.46f,1.632f},sill);
            m.batch(Leaves);Rng g(k+48);shrub(m,g,p.up(.442f),1.77f,1.179f,rgb(0x697944),true);m.batch();
        }
    }
    for(float x:{-2.08f,-1.07f,1.18f,2.21f}){
        m.pole({x,y,-170.66f},.67f,.067f,iron,10);
        m.pole({x,y+.558f,-170.66f},.061f,.069f,Mat(0xdab04c));
        m.block(x-.071f,x+.071f,-170.733f,-170.589f);
    }
    for(float s:{-1.f,1.f}){
        V p{s*3.058f,y,-169.537f};
        m.box(p.up(.588f),{.87f,1.211f,.81f},Mat(0x88848d,Scree));
        m.box(p.up(1.205f),{1.01f,.161f,.926f},patina);
        m.sign(p.up(.73f)-Z*.411f,-Z,.777f,.428f,s>0?14:15,.122f);
        m.block(p.x-.48f,p.x+.48f,p.z-.416f,p.z+.416f);
    }
    m.batch();
}
// A small quay with weathered coping, a landing ladder and a tended riverside
// garden. It is visible below the eye when looking down the slope towards town.
inline void sideLanding(Mesh& m){
    Rng g(10473);
    const float y=Harbour;
    Mat stone(0x7e786e,Scree,2.1f),cap(0xb59d81,Scree,2.9f),steel(0x435459,Metal);
    m.batch();
    for(int level=0;level<=6;level++){
        float x=-26.35f;
        while(x< -3.96f){
            float end=min(x+g.r(1.46f,2.62f),-3.94f);
            V p{(x+end)*.5f,.267f+.56f*level,-167.973f};
            float brightness=(level>=2?1.f:.52f)*g.r(.83f,1.13f);
            m.box(p,{end-x-.023f,.533f,g.r(.103f,.24f)},stone*brightness);
            x=end;
        }
    }
    m.box({-15.138f,y-.054f,-168.238f},{22.395f,.381f,.938f},cap);
    m.box({-18.347f,y-.022f,-171.856f},{16.13f,.225f,6.91f},Mat(0x8b8a7d,Paving,2.98f));
    for(int k=0;k<=12;k++){
        V a{-4.21f-1.827f*k,y+.104f,-168.131f};
        m.pole(a,1.076f,.061f,steel);
        m.pole(a.up(.76f),.173f,.068f,whiteMetal);
        if(k<12&&k!=5){
            m.tube(a.up(1.01f),a.up(1.01f)-X*1.827f,.052f,steel);
            for(int j=1;j<=2;j++)m.tube(a.up(.335f*j),a.up(.335f*j)-X*1.827f,.024f,steel,6,false);
        }else if(k==5){
            m.cable(a.up(.87f),a.up(.87f)-X*1.827f,.24f,.022f,steel,12,5);
        }
        if(k==2||k==9){
            m.pole(a,2.686f,.082f,steel);
            m.pole(a.up(2.685f),.346f,.171f,lamp(0xffb45d,2.93f),10);
            m.pole(a.up(3.03f),.101f,.248f,steel,10);
        }
    }
    for(float x:{-14.54f,-13.88f}){
        V p{x,-.47f,-167.526f};
        m.pole(p,5.231f,.05f,whiteMetal);
        m.tube(p.up(5.23f),p.up(5.23f)-Z*.54f,.05f,whiteMetal);
        m.pole(p.up(4.82f)-Z*.54f,.431f,.05f,whiteMetal);
    }
    for(int k=0;k<15;k++)m.tube({-14.508f,.106f+k*.292f,-167.526f},{-13.91f,.106f+k*.292f,-167.526f},.036f,steel);
    for(float x:{-6.3f,-11.3f,-16.7f,-23.8f}){
        m.box({x,1.68f,-167.698f},{.28f,3.36f,.26f},Mat(0x484033,Grain));
        field::put(m,field::TireFender,{x,.742f,-167.418f},Z,{0,1.09f,0});
        for(float s:{-1.f,1.f})m.tube({x,2.841f,-167.603f},{x+s*.28f,1.628f,-167.4f},.033f,steel,6);
    }
    field::put(m,field::Lifering,{-12.064f,y+.173f,-167.966f},Z,{0,.947f,0});
    for(float s:{-.176f,.176f})
        m.tube({-12.064f+s,y+.963f,-168.131f},{-12.064f+s,y+.998f,-167.967f},.022f,steel,6);
    for(int k=0;k<2;k++){
        V base{k?-21.18f:-9.15f,y+.106f,-169.489f};float width=k?8.13f:5.47f;
        m.box(base,{width,.546f,1.615f},stone);
        m.box(base.up(.294f),{width+.08f,.117f,1.683f},cap);
        m.box(base.up(.358f),{width-.292f,.033f,1.373f},Mat(0x443e32,Turf));
        m.batch(Leaves);
        for(int j=0;j<10;j++){
            V p=base.up(.341f)+X*(width*(j-4.5f)*.095f)+Z*g.r(-.324f,.297f);
            shrub(m,g,p,1.31f,g.r(.61f,1.16f),mix(rgb(0x465827),rgb(0x8a9838),g.r()),true);
            meadow(m,g,p+Z*.484f,.379f,g.r(.524f,.736f),rgb(0xee9978),5,Flowers);
        }
        m.batch();
        orchard(m,g,base.up(.372f),k?5.93f:4.282f,rgb(k?0x486542:0x7f8d36),1);
    }
    m.batch();
}
#include "merchant.inl"
inline void create(Mesh& m,const World& w){
    pavement(m);
    neighborhood(m,w);
    furnishings(m,w);
    streetEnds(m,w);
    sideLanding(m);
    fixtures(m);
    m.batch();m.report("street");
}
}
