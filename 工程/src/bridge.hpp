#pragma once
#include "mesh.hpp"
namespace valley {
const Mat bronze(0x926142,WeatheredBronze,.71f,.65f),patina(0x3e4744,WeatheredBronze,.46f,.56f),gold(0xe8b671,Brass,.36f,.74f),
          beamWood(0x823c2e,RedUrushi,1.26f),buff(0xc7b69b,Scree,4),inkWood(0x4b3530,RedUrushi,1.77f);
#include "lantern_walk.inl"
#include "horizon_dial.inl"
inline void annulus(Mesh& m,float in,float out,float y,Mat mat,int n=160,float a0=0,float a1=360){
    for(int i=0;i<n;i++){
        V a=dir(mix(a0,a1,i/(float)n)),b=dir(mix(a0,a1,(i+1)/(float)n));
        V p=Y*y;
        m.quad(p+a*in,p+b*in,p+b*out,p+a*out,mat,Y);
    }
}
// Repeated brass inlay. All points are in world space, including the reflection bars.
inline void watersideSeal(Mesh& m,V p,float scale,Mat rim,Mat dark){
    auto plane=[&](float x,float z){return p+(X*x+Z*z)*scale;};
    auto trace=[&](V a,V b,float w,Mat material){
        V delta=(b-a).unit().right()*(w*.5f*scale);
        m.quad(a-delta,b-delta,b+delta,a+delta,material,Y);
    };
    auto ridge=[&](std::initializer_list<V2> pts,float height,float line,Mat material){
        V prev{};bool first=true;
        for(auto point:pts){
            V to=plane(point.x,point.y).up(height);
            if(!first)trace(prev,to,line,material);
            prev=to;first=false;
        }
    };
    V sun=plane(.28f,.39f).up(.002f);
    m.pole(sun,.002f,.112f*scale,rim,28);
    ridge({{-.8f,.033f},{-.46f,.249f},{-.343f,.199f},{-.136f,.455f},{.084f,.168f},{.178f,.229f},{.32f,.11f},{.58f,.284f},{.77f,.085f}},.004f,.034f,rim);
    ridge({{-.57f,.03f},{-.45f,.116f},{-.334f,.049f},{-.121f,.274f},{.05f,.063f},{.173f,.122f},{.29f,.032f}},.005f,.019f,dark);
    for(int i=0;i<7;i++){
        float h=-.049f-i*.085f,r=.787f-i*.068f,c=.27f*cosf(i*.714f)-.11f;
        trace(plane(-r,h),plane(c-.064f,h),i==0?.038f:.023f,rim);
        trace(plane(c+.039f,h),plane(r,h),i==0?.038f:.023f,rim);
    }
}
inline void terrace(Mesh& m){
    float y=Summit;V c=Y*y;
    size_t start=m.verts.size();
    m.cone(c.up(-23),c.up(-4),4.2f,7.35f,{0x5b5958,Cliff,9},36);
    m.cone(c.up(-4.5f),c.up(-.67f),6.8f,10.42f,inkWood,56);
    m.cone(c.up(-.8f),c.up(-.058f),10.12f,10.5f,{0x393a41,Scree},128);
    m.pole(c.up(-.063f),.056f,10.5f,{0x5f4e40,Scree},160);
    Rng g(178);Mat stone(0x90847a,InsetStone,.67f);
    m.batch();
    // The mortar follows the same crown as the inlaid slabs under the player's feet.
    for(int r=4;r<=50;++r)annulus(m,(r-1)*.207f,r*.207f,y-.013f,Mat(0x42362f,Plaster),128);
    for(int j=0;j<10;j++){
        float r0=.98f+j*.94f,r1=r0+.929f;
        int cnt=j<2?16:j<5?32:64;
        for(int k=0;k<cnt;k++){
            float a=(k+(j%2)*.5f)*360/cnt;
            Mat slab=(j==0||j==7||j==9?Mat(0x41484a,InsetStone,.61f):stone)*g.r(.921f,1.071f);
            float baseX=(k%2)*.50f+g.r(.033f,.083f),baseY=((k/2)%2)*.50f+g.r(.046f,.077f);
            float cropX=g.r(.289f,.38f),cropY=g.r(.317f,.393f);
            if((k+j)%3==0){baseX+=cropX;cropX*=-1;}
            if((k+3*j)%5==1){baseY+=cropY;cropY*=-1;}
            int steps=128/cnt;
            for(int l=0;l<steps;l++){
                V u=dir(a+l*360.f/128+(l==0?.024f:0)),v=dir(a+(l+1)*360.f/128-(l+1==steps?.024f:0));
                int cuts=(j<2||j>=8)?9:1;
                for(int h=0;h<cuts;h++){
                    float s0=mix(r0,r1,float(h)/cuts),s1=mix(r0,r1,float(h+1)/cuts);
                    V p0=c+u*s0,p1=c+v*s0,p2=c+v*s1,p3=c+u*s1;
                    m.face(p0,p1,p2,p3,Y,slab,{baseX+cropX*l/steps,baseY+cropY*h/cuts},
                           {baseX+cropX*(l+1)/steps,baseY+cropY*(h+1)/cuts});
                }
            }
        }
    }
    m.pole(c.up(-.021f),.022f,.985f,patina,64);
    annulus(m,0,.54f,y+.003f,{0x77392d,WeatheredBronze,.809f},96);
    annulus(m,.52f,.55f,y+.006f,gold,64);
    watersideSeal(m,c.up(.011f),.425f,gold,bronze);
    for(float r:{.86f,1.02f,1.8f,1.87f,7.58f,7.69f,8.44f,9.42f,10.19f})
        annulus(m,r,r+(r<3?.022f:.037f),y+.007f,gold);
    for(int j=0;j<32;j++){
        V n=dir(j*11.25f),s=n.right(),p=c.up(.009f);
        float l=j%4==0?1.66f:j%2==0?1.24f:.78f;
        for(float k:{-1.f,1.f}){
            Mat facet=k>0?gold:bronze;
            V q=p+n*.65f;
            m.tri(p+n*.476f,q+s*(k*.067f),q,facet,Y);
            for(int u=0;u<10;u++){
                float a=u*.1f,b=(u+1)*.1f;
                V t=p+n*mix(.65f,l,a),h=p+n*mix(.65f,l,b);
                m.quad(t,t+s*(k*.067f*(1-a)),h+s*(k*.067f*(1-b)),h,facet,Y);
            }
        }
        if(j%4==0){
            for(int i=0;i<16;i++){
                float a=i/16.f,b=(i+1)/16.f;
                V t=p+n*mix(1.95f,7.52f,a),h=p+n*mix(1.95f,7.52f,b);
                m.quad(t+s*(.038f*(1-a)),t-s*(.038f*(1-a)),h-s*(.038f*(1-b)),h+s*(.038f*(1-b)),bronze,Y);
            }
        }
    }
    for(int i=0;i<8;i++){
        V n=dir(Bearings[i]),s=n.right();
        V p=c.up(.011f)+n*8.042f;
        int j=i+16;
        V2 uv{j%4*.25f,float(j/4)/12};
        m.panel(p,s*1.30f,-n*.645f,Y,Mat(white,LightSign,1,.044f),uv+V2{.0004f,.0004f},uv+V2{.2496f,1.f/12-.00031f});
        for(float side:{1.f,-1.f}){
            m.tri(p+s*(side*.75f),p+s*(side*1.26f)+n*.072f,p+s*(side*1.26f)-n*.072f,gold,Y);
        }
    }
    m.batch();
    for(int k=-25;k<25;k++){
        V a=dir(k*6.f),b=dir((k+1)*6.f);
        m.plank(c+a*10.34f,c+b*10.34f,.29f,.18f,patina);
        m.plank(c.up(.106f)+a*10.34f,c.up(.106f)+b*10.34f,.24f,.044f,bronze);
        m.plank(c.up(.049f)+a*10.181f,c.up(.049f)+b*10.181f,.017f,.027f,lamp(0xffbb66,.91f));
    }
    for(int k=-8;k<=8;k++){
        V a=dir(k*(150.f/8)),b=dir((k+1)*(150.f/8));
        V p=c+a*10.35f;
        latheWalk(m,p,1,{{.117f,.028f},{.128f,.139f},{.126f,.161f},{.091f,.189f},
            {.071f,.236f},{.065f,.412f},{.087f,.439f},{.097f,.472f}},patina);
        m.pole(p.up(.177f),.021f,.105f,bronze,16);
        m.pole(p.up(.208f),.009f,.085f,gold,16,false);
        m.pole(p.up(.435f),.019f,.098f,gold,16,false);
        m.pole(p.up(.46f),.091f,.087f,lamp(0xffc471,1.417f),16);
        for(int j=0;j<6;j++)m.pole(p.up(.448f)+dir(60.f*j)*.091f,.112f,.0124f,bronze,6,false);
        m.pole(p.up(.533f),.024f,.109f,gold,16);
        latheWalk(m,p,1,{{.114f,.548f},{.116f,.572f},{.08f,.583f},{.067f,.597f},{.041f,.604f},
                 {.047f,.624f},{.037f,.641f},{.001f,.664f}},bronze);
        if(k<8)m.cable(p.up(.395f),c.up(.395f)+b*10.35f,.137f,.016f,Mat(0x705343,BeadedRope,.18f),16,8);
        m.plank(p.up(-.8f),c.up(-7)+a*5.87f,.39f,.5f,beamWood);
    }
    m.batch();
    // A continuous shallow crown reveals the landscape below the horizon from the centre.
    for(size_t k=start;k<m.verts.size();++k){
        auto& v=m.verts[k];
        v.pos.x*=Scale;v.pos.z*=Scale;
        if(v.pos.y>Summit+.132f)v.pos.y=Summit+.132f+(v.pos.y-Summit-.132f)*.53f;
        V p=v.pos;float r=p.xz().len();
        v.pos.y+=lift(r);
        V n=unpack(v.normKind)*2-white;
        V d=p.top(0).unit();
        n=(n+d*((lift(r-.02f)-lift(r+.02f))/.04f*n.y)).unit();
        v.normKind=pack(n*.5f+white*.5f,v.normKind>>24);
    }
    for(auto& b:m.batches)if(fabsf(b.center.z)<10.6f&&b.center.y>60)b.half.y+=2.41f;
}
inline void bridge(Mesh& m){
    size_t firstDeckIndex=m.indices.size();
    Rng g(103);
    constexpr int N=600;auto station=bridgeStation;
    auto atDeck=[](float z,float u,float h){return V{deckW(z)*u,deckY(z)+h,z};};
    for(int i=0;i<N;++i){
        if(i%40==0)m.batch();
        float a=station(float(i)/N),b=station(float(i+1)/N);
        V n=V{0,1,-slope((a+b)*.5f)}.unit();
        V q0=atDeck(a,-1,0),q1=atDeck(a,1,0),q2=atDeck(b,1,0),q3=atDeck(b,-1,0);
        m.quad(q0.up(-.028f),q1.up(-.028f),q2.up(-.028f),q3.up(-.028f),inkWood,n);
        // Follow each physical plank with its own UV island. Randomized lengths,
        // reversals and different rows from both scans keep figure and wear apart.
        float l=deckW(a),offset=g.r(),grain=g.r(.45f,.589f)*(g.r()>.5f?1.f:-1.f);
        Mat floorMat(mix(rgb(0x96644a),rgb(0xa08061),smooth(-130,-22,a))*g.r(.891f,1.067f),CedarWalk,2,g.r());
        V left=q3-q0,right=q2-q1;
        V a0=q0+left*.016f,a1=q1+right*.016f,b0=q3-left*.024f,b1=q2-right*.024f;
        m.face(a0,a1,b1,b0,n,floorMat,{offset,0},{offset+grain*l,1});
        V ma=q0.up(-.0046f),mb=q1.up(-.0046f);
        V mc=(q3-left*.009f).up(-.0046f),md=(q2-right*.009f).up(-.0046f);
        m.quad(ma,mb,a1,a0,floorMat*1.08f,(n-Z*.51f).unit());
        m.quad(b0,b1,md,mc,floorMat*.975f,(n+Z*.51f).unit());
        m.quad(mc,md,md.up(-.032f),mc.up(-.032f),inkWood,Z);
        for(float side:{-1.f,1.f}){
            V p=atDeck(a,side,0),q=atDeck(b,side,0);
            m.quad(p,p.up(-.53f),q.up(-.53f),q,beamWood,X*side);
            m.plank({side*min(1.63f,deckW(a)*.7f),p.y-.689f,a},{side*min(1.63f,deckW(b)*.7f),q.y-.689f,b},.48f,.45f,inkWood);
            V p0=p-X*(side*.34f),p1=q-X*(side*.34f);
            for(float dist:{0.f,.074f}){
                V t=X*(dist*side)+Y*.008f;
                m.quad(p0+t,p0+t+X*.024f,p1+t+X*.024f,p1+t,dist==0?gold:bronze,n);
            }
            m.plank(p.up(.05f),q.up(.05f),.18f,.17f,inkWood);
            if(i%2==0){
                V foot=mix(p,q,.50f)-X*(.185f*side);
                m.tube(foot,foot+n*.0053f,.029f,patina,10);
                m.tube(foot,foot+n*.0114f,.018f,bronze,6);
            }
        }
        m.quad(q0.up(-.52f),q3.up(-.52f),q2.up(-.52f),q1.up(-.52f),inkWood,-n);
    }
    for(int k=0;k<=80;k++){
        if(k%10==0)m.batch(BridgeRail);
        float a=station(k/80.f),b=station((k+1)/80.f);
        for(float side:{-1.f,1.f}){
            V p=atDeck(a,side,0),q=atDeck(b,side,0);
            float h=railCrest(a);
            float h2=railCrest(b);
            bool big=hasLamp(k);
            float thick=big?.201f:.102f;
            postShoe(m,p,thick,side,big);
            m.box(p.up(.53f*h),{thick,h,thick},Mat(0x783c30,LanternPost,1.29f));
            m.box(p.up(h+.023f),{thick*1.14f,.091f,thick*1.14f},bronze);
            if(big){
                m.box(p.up(h+.062f),{thick*1.184f,.023f,thick*1.184f},patina);
                m.box(p.up(h+.076f),{thick*1.035f,.011f,thick*1.035f},gold);
                m.box(p.up(h-.032f),{thick*1.121f,.014f,thick*1.121f},patina);
            }
            if(k<80){
                railBeam(m,p.up(h),q.up(h2),.146f,.11f,beamWood);
                m.plank(p.up(h+.054f),q.up(h2+.054f),.043f,.009f,bronze);
                m.plank(p.up(-.38f),q.up(-.38f),.235f,.139f,bronze);
                for(float v:{.34f,.69f}){
                    V l=p.up(h*v),r=q.up(h2*v),f=(r-l).unit();
                    m.tube(l,r,.016f,patina,8,false);
                    m.tube(l,l+f*(thick*.76f),.024f,bronze,8);
                    m.tube(r,r-f*.111f,.024f,bronze,8);
                    if(v>.5f)m.tube(l+f*(thick*.70f),l+f*(thick*.78f),.0248f,gold,8,false);
                }
                m.plank(p.up(-.32f),p.up(-1.53f)-X*side*1.54f,.152f,.175f,beamWood);
            }
            if(big){
                float size=bridgeLight(k).w;
                if(k==0){
                    m.box(p.up(1.19f),{.32f,2.38f,.32f},Mat(0x8a4230,LanternPost));
                    for(float u:{.4f,2.16f,2.32f})m.box(p.up(u),{.388f,.084f,.388f},bronze);
                    h=2.42f;
                }
                m.pole(p.up(h-.068f),.205f,size*.267f,bronze,9);
                lantern(m,p.up(h+.105f+size*.68f),size);
                m.batch(Glow|NoCast|Unreflected);
                m.flare(p.up(h+.105f+size*.68f),size*2.87f,0xff983b,.362f);
                m.batch(BridgeRail);
            }
        }
        if(k%8==0&&k<79&&k>0){
            V mid{0,deckY(a)-.55f,a};
            m.box(mid.up(-.18f),{deckW(a)*2+.4f,.5f,.58f},inkWood);
            for(float side:{-1.f,1.f}){
                V p=mid+X*side*1.63f;
                m.cone(p.top(-8),p,.84f,.5f,patina,10);
                m.pole(p.up(-2.4f),.24f,.68f,bronze,10);
                for(float t:{-1.f,1.f}){
                    float z=a+t*4.6f;
                    V end{p.x,deckY(z)-.69f,z};
                    m.plank(p.up(-5.2f),end,.38f,.38f,beamWood);
                }
            }
            for(float t=2.f;t+5<mid.y;t+=7.5f){
                for(float s:{-1.f,1.f})m.plank(mid.up(-t)+X*s*1.65f,mid.up(-t-7.5f)-X*s*1.65f,.28f,.28f,beamWood);
            }
        }
    }
    m.batch();
    // River emblems mark the two quiet pockets of the half-way lookout.
    for(float k:{-1.f,1.f}){
        V o{k*4.325f,deckY(-89.5f),-89.5f};
        m.pole(o.up(.002f),.005f,.971f,bronze,80);
        m.pole(o.up(.007f),.003f,.943f,inkWood,80);
        m.ring(o.up(.011f),Y,.861f,.011f,gold,96,6);
        m.ring(o.up(.011f),Y,.796f,.005f,bronze,96,5);
        watersideSeal(m,o.up(.014f),.853f,gold,bronze);
    }
    m.batch();
    // Guard against deck braces intruding into the path where the grade changes.
    // Include interior and edge points of triangles, not just their endpoints.
    unsigned tested=0;
    for(size_t j=firstDeckIndex;j<m.indices.size();j+=3){
        V a=m.verts[m.indices[j]].pos,b=m.verts[m.indices[j+1]].pos,c=m.verts[m.indices[j+2]].pos;
        for(V p:{a,(a+b)*.5f,(b+c)*.5f,(c+a)*.5f,b,c,(a+b+c)/3}){
            if(p.z<=Ramp+.04f||p.z>Mouth-.22f||fabsf(p.x)>deckW(p.z)-.345f)continue;
            tested++;
            if(p.y>deckY(p.z)+.037f){
                fprintf(stderr,"Deck intrusion at %.3f %.3f %.3f; floor %.3f\n",p.x,p.y,p.z,deckY(p.z));
                throw std::runtime_error("bridge clearance check");
            }
        }
    }
    printf("Deck clearance: %u interior samples\n",tested);
    terrace(m);
}
}
