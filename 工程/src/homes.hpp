#pragma once
#include "eco.hpp"
#include "district.hpp"
namespace valley {
namespace town {
const Mat trim(0x515153,Metal,2,.3f),iron(0x3a393b,Metal),glass(0x254059,Glass),whiteMetal(0xb5b4b1,Metal),
    cream(0xe2d9c3,Plaster),roof(0x3b414e,RoofTile,1.22f),wood(0x63443a,Grain),shade(0x272a35),sill(0x9d9891,Cement),porcelain(0xd4d3c6,Metal);
struct House:Frame {
    Mesh& m;Rng g;
    House(Mesh& mesh,V base,V normal,int seed=0):Frame(base,normal),m(mesh),g(66731+seed){}
    void box(float x,float y,float z,float w,float h,float d,Mat col,int mask=63){
        m.localBox(p(x,y,z),front,{w,h,d},col,mask);
    }
    void pane(float x,float y,float z,float w,float h,Mat col){
        m.panel(p(x,y,z),side*w,-Y*h,front,col,{0,0},{w/col.s,h/col.s});
    }
    void sign(float x,float y,float z,float w,float h,int item,float glow=0,V tint=white){
        m.sign(p(x,y,z),front,w,h,item,glow,tint);
    }
    void tube(float x1,float y1,float z1,float x2,float y2,float z2,float radius,Mat col,int count=7){
        m.tube(p(x1,y1,z1),p(x2,y2,z2),radius,col,count);
    }
    void window(float x,float y,float z,float w,float h,int panes,bool lit,bool detail=true){
        V tint=lit?mix(rgb(0xffab67),rgb(0xffddaa),g.r()):rgb(0x2e435c);
        float intensity=lit?g.r(.48f,1.8f):0;
        bool shutter=g.coin(.17f);
        box(x,y,z+.018f,w+.141f,h+.136f,.086f,shade);
        auto apartment=[&](float level,bool screen){
            V center=p(x,y,z+.069f);
            u32 seed=hash(u32(9311+int(center.x*12.f))+u32(7805+int(center.z*10.f))*101u+u32(215+int(center.y*10.f))*871u);
            u32 code=seed%128+(screen?128u:0u);
            m.panel(center,side*w,-Y*h,front,Mat(V{w/6,h/3,level*.48f},Apartment,1,code/255.f));
        };
        if(!detail){
            if(lit)apartment(intensity*.924f,shutter);
            else pane(x,y,z+.067f,w,h,glass);
            box(x,y+h*.5f+.094f,z+.12f,w+.266f,.085f,.281f,trim);
            box(x,y-h*.5f-.04f,z+.11f,w+.232f,.073f,.191f,sill);
            if(w>1.1f)pane(x,y,z+.071f,.031f,h,trim);
            return;
        }
        if(shutter){
            sign(x,y,z+.065f,w,h,24,0,white*g.r(.48f,.90f));
        }else if(lit&&w>1.25f&&h>1.18f&&g.coin(.769f)){
            float level=intensity*g.r(.66f,1.037f);
            apartment(level,g.coin(.32f));
            for(int i=1;i<panes;i++)box(x+w*(float(i)/panes-.5f),y,z+.087f,.048f,h,.057f,trim);
            if(h>1.55f)box(x,y-.271f,z+.094f,w,.041f,.035f,trim);
        }else{
            if(!lit)apartment(0,false);
            for(int i=0;i<panes;i++){
                float a=x-w*.5f+(i+.5f)*w/panes;
                if(g.coin(.36f)&&lit)sign(a,y,z+.064f,w/panes,h,26,intensity*1.4f,tint);
                else if(lit)pane(a,y,z+.065f,w/panes,h,Mat(tint*g.r(.86f,1),Shine,1,intensity/8));
                if(i)box(a-w/panes*.5f,y,z+.087f,.06f,h,.053f,trim);
                if(lit&&g.coin(.65f))pane(a,y+h*.38f,z+.069f,w/panes,h*.238f,Mat(tint*.73f,Shine,1,intensity/11));
                if(h>1.55f)pane(a,y-h*.24f,z+.069f,w/panes,h*.49f,lit?Mat(tint*.81f,Shine,1,intensity/12):Mat(0x465261,Glass));
            }
            if(h>1.55f)box(x,y,z+.094f,w,.041f,.035f,trim);
        }
        for(float d:{-1.f,1.f}){
            box(x+d*(w*.5f+.022f),y,z+.086f,.051f,h+.11f,.086f,trim);
            box(x,y+d*(h*.5f+.022f),z+.09f,w+.13f,.053f,.126f,trim);
        }
        box(x,y-h*.5f-.083f,z+.109f,w+.24f,.073f,.21f,sill);
        box(x,y+h*.5f+.136f,z+.174f,w+.32f,.083f,.414f,trim);
        if(lit&&g.coin(.58f))m.light(p(x,y,z+.34f),0xff9d52,2.13f,intensity*.42f);
    }
    void condenser(float x,float y,float z,float size=1){
        float w=.799f*size,h=.575f*size,frontZ=z+.327f;
        box(x,y,z+.17f,w,h,.315f,{0xd4d2bc,Plaster});
        box(x+.12f,y,frontZ+.008f,.007f,h,.011f,trim);
        V center=p(x-.116f,y,frontZ);
        m.tube(center,center+front*.016f,.231f*size,iron,18);
        for(int a=1;a<=4;a++)m.ring(center+front*.019f,front,a*.051f*size,.006f,whiteMetal,16,4);
        for(int a=-3;a<=3;a++)tube(x-.116f,y+a*h*.09f,frontZ+.031f,x-.116f,y+a*h*.09f,frontZ+.043f,.015f,trim);
        for(float k:{-.24f,.24f})box(x+k,y-h*.5f-.036f,z+.17f,.069f,.068f,.365f,trim);
        tube(x+.388f,y,z+.23f,x+.533f,y,z+.095f,.026f,porcelain);
        tube(x+.533f,y,z+.095f,x+.533f,y+1.08f,z+.095f,.026f,porcelain);
    }
    void balcony(float x,float floor,float w,float depth,bool solid,bool ornament=true){
        box(x,floor-.06f,depth*.5f,w,.169f,depth,{0xe0d5c6,Cement,3.6f});
        box(x,floor-.056f,depth,w+.04f,.196f,.08f,trim);
        for(float k:{-.5f,.5f})box(x+k*(w-.076f),floor+.527f,depth*.5f,.078f,1.08f,depth,solid?cream:trim);
        box(x,floor+1.084f,depth,w,.072f,.094f,iron);
        box(x,floor+.136f,depth,w,.058f,.068f,iron);
        if(solid){
            box(x,floor+.501f,depth-.04f,w-.09f,.82f,.12f,cream);
            box(x,floor+.911f,depth-.044f,w,.048f,.17f,whiteMetal);
        }
        int posts=int(w/(solid?1.1f:.129f));
        for(int k=0;k<=posts;k++){
            float a=x+(float(k)/posts-.5f)*(w-.073f);
            box(a,floor+.61f,depth,.022f,.962f,.029f,trim);
        }
        if(ornament){
            if(g.coin(.72f)){
                tube(x-w*.35f,floor+1.912f,depth*.7f,x+w*.35f,floor+1.912f,depth*.7f,.016f,whiteMetal);
                for(float s:{-.3f,.3f})tube(x+w*s,floor+1.91f,depth*.7f,x+w*s,floor+2.33f,.036f,.017f,trim);
                if(g.coin(.63f))for(int k=0;k<3;k++){
                    V tint[]={rgb(0x96a0b3),rgb(0xe7dbc6),rgb(0x7a8d9c),rgb(0xddd2ce)};
                    float h=g.r(.55f,.91f),a=x-.62f+k*.657f,xx=g.r(.33f,.552f);
                    box(a,floor+1.91f-h*.5f,depth*.72f,xx,h,.048f,Mat(tint[g.i(0,3)],Plaster));
                }
            }
            if(g.coin(.62f))condenser(x+w*.291f,floor+.44f,.094f,.936f);
        }
    }
    void door(float x,float z,bool modern){
        box(x,1.14f,z+.036f,1.136f,2.28f,.15f,shade);
        box(x,1.103f,z+.112f,.971f,2.146f,.056f,modern?Mat(0x454444,Metal):wood);
        for(float u:{-.49f,.49f})box(x+u,1.14f,z+.155f,.044f,2.23f,.044f,trim);
        for(int k=0;k<5;k++)pane(x-.24f+k*.126f,1.42f,z+.146f,.064f,.95f,Mat(0xffcc83,Shine,1,.062f));
        tube(x+.361f,.78f,z+.212f,x+.361f,1.24f,z+.212f,.023f,whiteMetal);
        box(x,2.366f,z+.427f,1.77f,.158f,1.12f,iron);
        box(x,.068f,z+.462f,1.34f,.143f,.836f,sill);
        box(x-.871f,1.25f,z+.091f,.31f,.464f,.159f,whiteMetal);
        box(x-.871f,1.364f,z+.172f,.22f,.022f,.026f,shade);
        pane(x-.871f,1.569f,z+.045f,.226f,.117f,iron);
        box(x+.73f,1.97f,z+.078f,.18f,.336f,.184f,lamp(0xffdb9e,1.45f));
        m.light(p(x+.73f,1.95f,z+.29f),0xffb06f,2.71f,.97f);
    }
    void aerial(float x,float y,float z){
        V a=p(x,y,z),s=dir(g.r(0,360));
        m.pole(a,2.37f,.027f,trim);
        m.tube(a.up(2.32f)-s*.64f,a.up(2.32f)+s*.69f,.015f,iron,6);
        for(int k=-4;k<=4;k++){
            V b=a.up(2.326f)+s*(k*.15f);
            m.tube(b-s.right()*(.32f-.031f*k),b+s.right()*(.32f-.031f*k),.008f,trim,4,false);
        }
        for(int u=0;u<3;u++)m.tube(a.up(1.6f),a+dir(u*120.f)*.96f,.005f,iron,4,false);
    }
    void gable(float w,float h,float d,float lift,Mat c,bool detail){
        float r=w*.5f+.42f,t=-d*.50f;
        Mat tile=roof*g.r(.74f,1.23f);
        for(float s:{1.f,-1.f}){
            float z=t+s*(d*.5f+.54f);
            m.quad(p(-r,h+lift,t),p(r,h+lift,t),p(r,h-.12f,z),p(-r,h-.12f,z),tile,(Y+front*(s*lift*2/d)).unit());
            m.tri(p(s*w*.5f,h,0),p(s*w*.5f,h,-d),p(s*w*.5f,h+lift,t),c,side*s);
            m.plank(p(s*r,h+lift,t),p(s*r,h-.12f,z),.144f,.15f,iron);
            m.plank(p(-s*r,h+lift,t),p(-s*r,h-.12f,z),.144f,.15f,iron);
            box(0,h-.147f,z,r*2,.162f,.133f,trim);
            if(detail){
                int n=int(w/.32f);for(int i=1;i<n;i++){
                    float a=r*(i*2.f/n-1);
                    tube(a,h+lift+.024f,t,a,h-.082f,z,.031f,roof,5);
                }
            }
        }
        box(0,h+lift+.067f,t,2*r+.108f,.227f,.233f,trim);
    }
#include "rooftops.inl"
    void building(float w,float d,int stories,Mat facade,bool flat,bool rich,int style){
        float h=stories*2.98f+.28f;
        box(0,h*.5f-.18f,-d*.5f,w,h+.36f,d,facade);
        box(0,.169f,-d*.5f,w+.12f,.417f,d+.11f,sill);
        if(flat){
            box(0,h,-d*.5f,w+.49f,.302f,d+.51f,sill);
            box(0,h+.168f,-d*.5f,w+.52f,.062f,d+.53f,trim);
            box(0,h+.47f,.08f,w+.28f,.612f,.148f,facade);
            box(0,h+.78f,.08f,w+.36f,.07f,.215f,whiteMetal);

        }else gable(w,h,d,1.27f+g.r(0,.5f),facade,rich);
        if(rich||g.coin(.34f))aerial(-w*.347f,h+(flat?.2f:1.32f),-d*(flat?.378f:.54f));
        int count=max(2,int(w/3.291f));
        float bay=(w-.43f)/count;
        for(int i=0;i<stories;i++){
            float floor=.2f+i*2.98f;
            for(int j=0;j<count;j++){
                float a=bay*(j-(count-1)*.5f);
                bool lit=g.coin(.545f);
                if(i==0&&j==0&&rich){door(a,0,flat);continue;}
                if(!rich&&i==0&&j==0){
                    box(a,1.14f,.037f,1.084f,2.311f,.156f,shade);
                    box(a,1.11f,.125f,.97f,2.208f,.041f,wood);
                    pane(a-.222f,1.61f,.153f,.213f,.803f,lamp(0xe9ab75,.56f));
                    box(a,2.39f,.398f,1.71f,.14f,1.07f,iron);
                    box(a,.057f,.394f,1.53f,.157f,.841f,sill);
                    continue;
                }
                bool bal=i>0&&(flat||j==1||style==2);
                window(a,floor+(bal?1.156f:1.47f),0,bay*(bal?.696f:.58f),bal?2.01f:1.32f,2,lit,rich);
                if(bal&&!rich&&!flat){
                    box(a,floor+.11f,.369f,bay-.093f,.148f,.846f,sill);
                    box(a,floor+.943f,.756f,bay-.108f,.102f,.077f,trim);
                    for(int f=0;f<=7;f++)box(a+(f/7.f-.5f)*(bay-.168f),floor+.551f,.758f,.048f,.783f,.057f,iron);
                }
                if(bal&&rich)balcony(a,floor+.028f,bay-.13f,1.054f,style%2==0);
                if(!bal&&rich&&j>0&&g.coin(.6f))condenser(a-.451f,floor+.437f,0);
            }
            if(!rich&&i>0&&flat){
                box(0,floor+.1f,.513f,w,.165f,1.138f,cream);
                box(0,floor+.6f,1.063f,w,.72f,.09f,facade);
            }
            if(rich){
                for(float sideSign:{-1.f,1.f}){
                    House wall(m,p(w*.5f*sideSign,0,-d*.5f),side*sideSign,g.i(0,35157));
                    for(int j=0;j<3;j++){
                        wall.window((j-1)*d*.279f,floor+1.52f,0,j==2?.82f:1.42f,j==2?.68f:1.23f,2,g.coin(.412f),true);
                    }
                    if(i%2==1)wall.condenser(-1.32f,floor+.499f,0);
                    wall.box(0,floor,-.006f,d+.05f,.08f,.102f,trim);
                }
                if(style==3)for(int l=0;l<14;l++)pane(0,floor+l*.21f,.004f,w,.013f,facade*.63f);
                box(0,floor-.076f,.028f,w+.147f,.131f,.145f,facade*.80f);
            }
        }
        if(!rich){
            box(w*.462f,h*.48f,.097f,.108f,h*.96f,.124f,trim);
            for(int i=0;i<stories;i++)box(w*.462f,i*2.98f+.14f,.104f,.159f,.106f,.156f,whiteMetal);
            if(!flat)box(0,h-.086f,.497f,w+.71f,.128f,.163f,roof);
        }
        if(rich){
            for(float k:{-.482f,.467f}){
                tube(w*k,.12f,.129f,w*k,h-.41f,.129f,.052f,whiteMetal);
                tube(w*k,h-.41f,.129f,w*k,h-.11f,.5f,.052f,whiteMetal);
                for(int j=0;j<stories*2;j++)m.pole(p(w*k,.38f+j*1.46f,.129f),.052f,.067f,trim);
            }
            box(-w*.3f,.64f,.13f,.294f,.33f,.231f,porcelain);
            for(int j=0;j<3;j++)box(w*.45f,1.24f-j*.31f,.086f,.252f,.273f,.167f,trim);
            sign(w*.42f,1.81f,.055f,.547f,.248f,10);
            if(stories>2)sign(-w*.205f,2.62f,.146f,1.25f,.492f,9);
        }
        serviceSide(w,d,stories,h,flat,rich,facade);
        m.batch();
    }
};
}
}
