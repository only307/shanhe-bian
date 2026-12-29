#pragma once
#include "homes.hpp"
#include "pantry.hpp"
namespace valley::town {
struct Shop:House {
    using House::House;
    // Bottle and can labels wrap round their curved surfaces. The price is printed on the tray.
    void drink(float x,float y,float z,int id,bool bottle,bool tray){
        const u32 shell[]={0x465d37,0xa88340,0x433027,0xc44429,0xbddef0,0x77bacc,0x593a2a,0xe5ac33,0xde827e,0x2b333d,0x36618e,0xb6334b};
        Mat tint(shell[id],Car);
        V a=p(x,y,z);
        float h=bottle?.149f:.123f,r=bottle?.034f:.036f;
        m.pole(a,h,r,tint,12);
        m.pole(a,.005f,r+.0009f,porcelain,12);
        if(bottle){
            m.cone(a.up(h),a.up(h+.024f),r,.014f,Mat(0xbaebee,Car),10,false);
            m.pole(a.up(h+.023f),.016f,.015f,(id&1)?tint:porcelain,10);
        }else m.pole(a.up(h),.004f,r+.001f,porcelain,12);
        auto uv=[&](float u,float v){return V2{(id%6+u)/24.f,(3.f+(id/6+v)*.5f)/12.f};};
        for(int j=0;j<6;j++){
            float u=j/6.f,v=(j+1)/6.f;
            auto radial=[&](float t){float angle=(t-.5f)*2.32f;return side*sinf(angle)+front*cosf(angle);};
            V o=a.up(bottle?.126f:.113f),l=o+radial(u)*(r+.0011f),b=o+radial(v)*(r+.0011f);
            m.face(l,b,b.up(-.104f),l.up(-.104f),radial((u+v)*.5f),{white,LightSign,1,.131f},uv(.024f+u*.952f,.02f),uv(.024f+v*.952f,.724f));
        }
        if(tray)m.panel(a.up(-.015f)+front*.071f,side*.065f,-Y*.0216f,front,{white,LightSign,1,.132f},uv(.024f,.752f),uv(.976f,.978f));
    }
    void vending(float x,float z,bool blue=true){
        Mat body(blue?0x255681:0x963128,Car);
        box(x,.939f,z-.062f,1.01f,1.837f,.48f,body);
        box(x,.08f,z,.93f,.154f,.616f,iron);
        box(x,1.277f,z+.183f,.945f,.936f,.042f,lamp(0xbacbcf,.51f));
        box(x,1.794f,z+.265f,.988f,.122f,.182f,body);
        for(float f:{-1.f,1.f}){
            box(x+f*.476f,1.277f,z+.264f,.056f,.933f,.172f,body);
            box(x+f*.444f,1.277f,z+.264f,.012f,.906f,.181f,whiteMetal);
            box(x+f*.435f,1.277f,z+.227f,.013f,.882f,.031f,lamp(0xd4ecff,1.47f));
        }
        box(x,1.725f,z+.282f,.886f,.028f,.146f,lamp(0xc7e7fb,1.38f));
        for(int j=0;j<3;j++){
            float t=.913f+.282f*j;
            box(x,t-.041f,z+.266f,.897f,.082f,.15f,iron);
            box(x,t-.014f,z+.31f,.897f,.029f,.079f,trim);
            box(x,t-.043f,z+.343f,.897f,.012f,.013f,j==0?lamp(0xf04619,1.21f):lamp(0x2493c9,1.62f));
            for(int k=0;k<8;k++){
                float a=x+(k-3.5f)*.109f;
                int id=blue?(j==0?(k%3==0?2:6):j==1?(k+4)%12:k%6):(j==0?(k<3?9:k<6?2:1):j==1?(k+7)%12:(k+3)%11);
                drink(a,t,z+.281f,id,id!=9&&id!=2&&id!=6&&id!=7,true);
                box(a,t-.066f,z+.344f,.071f,.026f,.019f,porcelain);
                box(a,t-.066f,z+.356f,.056f,.013f,.009f,lamp(j?0x4aadc9:0xe66c46,.54f));
            }
        }
        box(x,.437f,z+.253f,1.01f,.786f,.181f,body);
        sign(x-.149f,.599f,z+.348f,.594f,.283f,blue?33:32,.38f);
        box(x+.298f,.564f,z+.352f,.221f,.407f,.044f,iron);
        box(x+.286f,.702f,z+.379f,.157f,.054f,.025f,lamp(0x82edec,.423f));
        tube(x+.351f,.613f,z+.364f,x+.351f,.613f,z+.388f,.045f,trim,16);
        box(x+.351f,.613f,z+.391f,.009f,.057f,.008f,shade);
        box(x+.245f,.604f,z+.382f,.072f,.026f,.017f,Mat(0xd4714e));
        sign(x+.298f,.463f,z+.381f,.184f,.104f,47,.53f);
        box(x-.023f,.26f,z+.349f,.766f,.177f,.043f,shade);
        box(x-.023f,.255f,z+.374f,.707f,.101f,.011f,trim);
        box(x-.023f,.204f,z+.391f,.717f,.018f,.049f,porcelain);
        for(int k=0;k<5;k++)box(x-.231f,.061f+k*.015f,z+.345f,.436f,.005f,.009f,iron);
        m.light(p(x,1.31f,z+.55f),0xa9ecff,2.23f,.52f);
    }
    #include "market.inl"
    void nagisa(){
        float w=14.6f,d=10.2f;
        Mat cool(0xbce9e9,Shine,1,.112f),aqua(0x137b76,Shine,1,.162f),amber(0xfaa743,Shine,1,.20f);
        box(0,.02f,-d*.47f,w,.16f,d*1.08f,{0xd2cfbb,Paving,1.7f});
        box(0,1.9f,-d,w,3.96f,.16f,cream);
        box(0,3.62f,-d*.46f,w+.22f,.27f,d+1.45f,whiteMetal);
        box(0,3.46f,-d*.46f,w+.22f,.079f,d+1.45f,Mat(0xd6e8eb,Shine,1,.057f));
        for(int k=-5;k<=5;k++)box(1.2f*k,3.409f,-4.69f,.026f,.037f,10.56f,whiteMetal);
        for(int k=0;k<9;k++)box(0,3.41f,-1.2f*k,14.24f,.036f,.024f,whiteMetal);
        int displays[]={33,35,34,37,5,32,41,13,4};
        for(float u:{-1.f,1.f}){
            box(u*w*.5f,1.867f,-d*.5f,.214f,3.788f,d,cream);
            box(u*(w*.5f-.56f),1.799f,0,1.292f,3.57f,.348f,cream);
            box(u*(w*.5f-.56f),1.914f,.204f,.835f,2.69f,.113f,trim);
            box(u*(w*.5f-.56f),1.914f,.265f,.793f,2.6f,.015f,Mat(0x405156));
            for(int k=0;k<4;k++){
                sign(u*(w*.5f-.56f),1.044f+k*.57f,.277f,.717f,.409f,displays[k+(u>0?4:0)],.437f);
            }
            for(float z:{-2.f,-4.8f,-8.1f}){
                box(u*3.58f,3.344f,z,6.71f,.073f,.161f,lamp(0xe7f6ff,2.66f));
                m.light(p(u*3.58f,2.74f,z),0xdfefff,6.4f,1.634f);
            }
            box(u*4.665f,3.24f,.886f,4.26f,.098f,.168f,lamp(0xd9f4ff,3.6f));
        }
        marketFloor(displays);
        box(-3.261f,.56f,-1.24f,2.68f,.966f,.755f,aqua);
        box(-3.261f,1.071f,-1.24f,2.73f,.108f,.814f,cream);
        box(-2.88f,1.173f,-1.157f,.264f,.102f,.191f,trim);
        box(-2.88f,1.35f,-1.15f,.488f,.393f,.268f,shade);
        box(-2.88f,1.368f,-1.01f,.399f,.28f,.017f,iron);
        m.panel(p(-2.88f,1.368f,-.998f),side*.373f,-Y*.251f,front,pantry::label(3),{.006f,.006f},{.994f,.994f});
        for(int k=0;k<4;k++)box(-2.78f+k*.031f,1.209f,-1.01f,.021f,.013f,.024f,k==3?lamp(0x64b07f,.74f):trim);
        box(-2.901f,1.524f,-1.128f,.234f,.048f,.173f,shade);
        box(-3.384f,1.217f,-1.108f,.26f,.202f,.249f,porcelain);
        box(-3.384f,1.308f,-1.021f,.22f,.041f,.103f,iron);
        box(-3.384f,1.347f,-1.032f,.178f,.084f,.008f,cream);
        for(int j=0;j<4;j++)box(-3.412f,1.326f+j*.016f,-1.025f,.089f,.0027f,.004f,trim);
        box(-3.261f,.223f,-.847f,2.662f,.153f,.046f,wood);
        for(int j=0;j<3;j++)box(-3.261f+j*.78f,.637f,-.847f,.013f,.697f,.036f,trim);
        box(-3.261f,.976f,-.844f,2.685f,.056f,.052f,whiteMetal);
        box(-3.261f,.944f,-.842f,2.66f,.016f,.041f,lamp(0xfeebbb,.74f));
        sign(-2.541f,.639f,-.809f,.514f,.229f,0,.281f);
        sign(-4.1f,.638f,-.84f,.747f,.383f,32,.4f);
        // CC0 espresso bar and grinder. Rest each inverted stack on the
        // actual warmer grille, 465.5 mm above the countertop.
        constexpr float cafeX=-3.931f,base=1.125f,cafeZ=-1.212f;
        pantry::put(m,pantry::Espresso,p(cafeX,base,cafeZ),front);
        pantry::put(m,pantry::Grinder,p(-4.475f,base,-1.294f),front);
        for(int k=0;k<5;k++){
            float x=cafeX-.279f+.132f*k,z=cafeZ+(k<2?-.056f:.025f);
            int cups=5+((k+3)*7%5);
            Mat paper(k==3||k==4?0xf2d3a3:0xf1eeec);
            V a=p(x,base+.465f,z);
            m.cone(a,a.up(.113f),.042f,.031f,paper,18,true);
            m.cone(a.up(.031f),a.up(.08f),.0406f,.0357f,k<2?aqua:wood,18,false);
            for(int j=0;j<cups;j++){
                float y=.011f*j;
                if(j)m.cone(a.up(.106f+y-.006f),a.up(.113f+y),.0327f,.031f,paper,16,true);
                m.pole(a.up(y),.003f,.043f,paper,18);
                if(j)m.cone(a.up(y-.009f),a.up(y),.042f,.0418f,paper,16,false);
            }
        }
        for(float k:{-.15f,.15f}){
            V a=p(cafeX+k,base+.1027f,cafeZ+.156f);
            m.cone(a,a.up(.066f),.027f,.041f,porcelain,18,true);
            m.pole(a.up(.062f),.005f,.038f,Mat(0x4c2a1d),18);
            tube(cafeX+k-.031f,base+.331f,cafeZ+.246f,cafeX+k+.031f,base+.331f,cafeZ+.246f,.003f,lamp(0x8ee8cb,.792f));
            V last=a.up(.057f)+side*.036f;
            for(int j=1;j<=8;j++){
                float angle=Pi*j/8;
                V tip=a.up(.036f+.021f*cosf(angle))+side*(.032f+.026f*sinf(angle)+.004f*cosf(angle));
                m.tube(last,tip,.004f,porcelain,8);
                last=tip;
            }
        }
        // The grinder power lead connects below the rear of the counter.
        tube(-4.488f,1.185f,-1.479f,-4.495f,1.155f,-1.695f,.006f,shade);
        tube(-4.495f,1.155f,-1.695f,-4.493f,.963f,-1.662f,.006f,shade);
        box(-4.489f,.949f,-1.659f,.116f,.091f,.092f,trim);
        box(-2.316f,1.135f,-1.12f,.417f,.052f,.362f,trim);
        box(-2.316f,1.183f,-1.11f,.326f,.045f,.225f,Mat(0xd37a59));
        box(-1.568f,.144f,-1.072f,.472f,.092f,.39f,iron);
        for(float h:{-.20f,.20f}){
            box(-1.568f+h,.463f,-.849f,.016f,.691f,.046f,trim);
            box(-1.568f+h,.463f,-1.29f,.016f,.691f,.046f,trim);
        }
        for(int j=0;j<9;j++){
            box(-1.568f,.259f+j*.059f,-1.072f,.472f,.16f,.391f,aqua);
            box(-1.568f,.333f+j*.059f,-1.072f,.504f,.024f,.419f,whiteMetal);
        }
        for(int j=-4;j<=4;j++){
            float x=j*1.52f;
            box(x,1.75f,.079f,.071f,3.452f,.146f,trim);
            if(j==-4||j==4)box(x,1.77f,.154f,.154f,3.441f,.189f,whiteMetal);
            if(j<4)box(x+.76f,1.043f,.092f,1.48f,.047f,.021f,aqua);
        }
        for(float y:{.193f,2.66f,3.22f})box(0,y,.117f,12.23f,.11f,.132f,trim);
        for(float k:{-1.f,1.f}){
            box(k*.743f,2.569f,.169f,1.503f,.151f,.16f,whiteMetal);
            box(k*.052f,1.393f,.19f,.048f,2.438f,.086f,whiteMetal);
            box(k*.689f,1.24f,.17f,1.209f,.122f,.025f,Mat(0x127e79));
            box(k*.689f,1.15f,.17f,1.209f,.037f,.025f,amber);
            sign(k*1.125f,1.606f,.203f,.414f,.19f,36,.365f);
            for(int j=1;j<=3;j++){
                float x=k*(.70f+j*1.52f);
                sign(x,2.251f,.136f,1.017f,.537f,displays[j+(k>0?0:4)],.412f);
            }
        }
        box(0,2.513f,.224f,.374f,.147f,.143f,iron);
        box(0,.042f,.828f,3.355f,.092f,.283f,{0x989590,Cement,.732f});
        box(0,.045f,.977f,3.355f,.084f,.032f,trim);
        box(0,.109f,.501f,3.161f,.052f,.802f,Mat(0x285153,Turf,.73f));
        box(0,.111f,.912f,3.205f,.045f,.031f,iron);
        for(float f:{-1.f,1.f})box(1.593f*f,.109f,.512f,.026f,.046f,.818f,iron);
        box(0,.149f,.151f,3.132f,.081f,.098f,iron);
        for(int k=-14;k<=14;k++)box(k*.109f,.136f,.553f,.011f,.005f,.664f,Mat(0x314b4a));
        for(float k:{-1.f,1.f})box(1.498f*k,1.351f,.197f,.051f,2.456f,.081f,whiteMetal);
        m.batch(Glow|Unreflected|NoCast);
        m.panel(p(0,1.681f,.074f),side*12.17f,-Y*3.016f,front,Mat(white,Glazing));
        m.batch();
        // Three continuous bands wrap the canopy. They frame the hand-lettered logo.
        box(0,3.82f,1.015f,w+.585f,1.173f,.286f,whiteMetal);
        pane(0,3.826f,1.162f,w+.52f,1.114f,cool);
        for(float k:{-1.f,1.f}){
            pane(0,3.826f+k*.471f,1.17f,w+.52f,.132f,aqua);
            pane(0,3.826f+k*.362f,1.17f,w+.52f,.044f,amber);
            box(k*(w*.5f+.249f),3.82f,-4.48f,.135f,1.134f,11.185f,cool);
            for(float b:{-1.f,1.f})
                box(k*(w*.5f+.296f),3.82f+.47f*b,-4.48f,.084f,.132f,11.185f,aqua);
        }
        sign(0,3.821f,1.181f,3.78f,1.13f,0,1.016f);
        sign(6.19f,3.814f,1.188f,1.411f,.79f,1,.965f);
        for(float x:{-5.f,-2.5f,0.f,2.5f,5.f}){
            m.light(p(x,2.42f,.73f),0xc5eeff,5.88f,1.01f);
        }
        // Stone plinth extends the step beneath all three waste containers.
        box(5.509f,.044f,.857f,1.501f,.111f,.29f,sill);
        box(5.509f,.059f,1.003f,1.507f,.093f,.021f,iron);
        for(int k=0;k<3;k++){
            float x=5.029f+k*.48f;
            box(x,.529f,.643f,.434f,.859f,.595f,cream);
            box(x,.14f,.644f,.429f,.103f,.615f,trim);
            box(x,.986f,.64f,.449f,.069f,.637f,Mat(k==0?0x236074:k==1?0x336c56:0x924c33));
            box(x,.805f,.956f,.287f,.079f,.041f,shade);
            box(x,.848f,.958f,.297f,.017f,.067f,trim);
            box(x,.569f,.946f,.236f,.213f,.021f,whiteMetal);
            m.panel(p(x,.573f,.961f),side*.22f,-Y*.182f,front,pantry::label(4+k),{.011f,.011f},{.989f,.989f});
            box(x,.307f,.945f,.333f,.098f,.016f,trim);
            for(int r=0;r<3;r++)box(x,.281f+.024f*r,.956f,.311f,.008f,.012f,shade);
        }
        m.batch();
    }
    void restaurant(){
        building(9.83f,8.5f,2,Mat(0xe1c4a5,Plaster),false,false,1);
        box(0,1.515f,.216f,9.623f,2.943f,.46f,wood);
        for(int j=-4;j<=4;j++){
            float x=j*1.016f;
            box(x,1.169f,.464f,.978f,2.162f,.068f,shade);
            sign(x,1.229f,.507f,.919f,1.948f,26,1.198f,rgb(0xffd6a7));
            for(float a:{-.35f,-.12f,.12f,.35f})box(x+a,1.246f,.524f,.026f,2.004f,.039f,wood);
            for(float h:{.631f,1.35f,1.897f})box(x,h,.526f,.981f,.044f,.092f,wood);
        }
        box(0,2.656f,.77f,10.112f,.196f,1.13f,shade);
        box(0,3.154f,1.182f,3.642f,.957f,.33f,wood);
        sign(0,3.154f,1.358f,3.452f,.886f,8,.47f);
        for(float k:{-1.f,1.f}){
            box(k*1.24f,3.141f,.68f,.076f,.304f,1.087f,trim);
            box(k*1.24f,3.677f,1.177f,.066f,.074f,.713f,iron);
            box(k*1.24f,3.661f,1.53f,.52f,.104f,.167f,trim);
            box(k*1.24f,3.61f,1.53f,.441f,.044f,.116f,lamp(0xffd397,1.34f));
        }
        for(int j=-3;j<=3;j++)box(j*.64f,2.164f,1.12f,.617f,.812f,.021f,{0x21364a,Plaster});
        sign(0,2.187f,1.14f,1.883f,.731f,38,.247f);
        for(float x:{-3.92f,-2.81f,2.81f,3.92f}){
            V q=p(x,2.068f,1.091f);
            district::set(m,district::Chochin,q.up(-.397f)-front*.164f,front,{.446f,.861f,.616f});
            m.pole(q.up(.387f),.124f,.023f,iron);
            m.light(q+front*.15f,0xff7533,3.63f,.96f);
        }
        for(float x:{-3.497f,3.497f}){
            box(x,1.102f,.642f,1.619f,.953f,.176f,wood);
            sign(x,1.098f,.737f,1.509f,.819f,31,.37f);
        }
        m.batch();
    }
};
}
