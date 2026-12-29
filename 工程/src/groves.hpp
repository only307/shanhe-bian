#pragma once
#include "land.hpp"
#include "eco.hpp"
#include "woodland.hpp"
#include "fieldwork.hpp"

namespace valley::groves {
struct Tree {V p;float h;V c;u32 id;};
#include "branchwork.inl"
#include "teagarden.inl"
#include "alpine_forest.inl"
inline float glacialRim(V p);
inline void sapling(Mesh& m,Rng& g,V p,float h,V c,u32 id,int planes=2,float spread=1){
    const float radius=p.xz().len();
    const bool near=radius<168 || (p.z<-65&&p.z>-307&&fabsf(p.x)<117);
    float aim=atan2f(-p.x,-p.z-146*smooth(-55,-180,p.z)*smooth(223,43,fabsf(p.x)))/Rad;
    aim=balancedYaw(p,aim);
    int wide[]={0,1,2,3,5,0,1,5,6,3,4};
    int species=id==Fir?(g.coin(.162f)?13:(g.coin()?8:9)):id==Pine?(g.coin(.57f)?11:(g.coin()?10:12)):wide[g.i(0,10)];
    float width=spread*g.r(.76f,1.22f);
    if(species==4)width*=.72f;
    int k=g.i(0,1);
    float tilt=g.r(-.13f,.13f);
    float angle=aim+g.r(-18,18);
    float slant=-.46f*smooth(172,41,radius)*smooth(44,0,p.y);
    // Lateral movement near the foot of the bridge requires branches
    // at several actual depths. Never turn tree geometry with the camera.
    bool pine=(id==Pine||id==Fir);
    Rng rng(hash(u32(int(1071*p.x))^hash(u32(int(1187*p.z)))));
    float rim=smooth(569,265,radius);
    float prairie=smooth(36,138,p.x)*smooth(-86,16,p.z)*smooth(1.43f,.78f,p.z/max(.2f,p.x));
    float dune=smooth(143,220,p.x)*smooth(0,-60,p.z)*smooth(-270,-155,p.z);
    float autumn=smooth(-127,-249,p.z)*smooth(49,151,p.x)*smooth(1117,847,radius);
    float ravine=smooth(-77,-164,p.x)*smooth(-288,-123,p.z)*smooth(141,22,p.y)*smooth(920,613,radius);
    float shoulder=World::shoulder(p);
    bool intricate=(radius<1117||(shoulder>.001f&&radius<1360))&&rng.coin(sat(.996f*shoulder+.73f*rim+.38f*prairie+.81f*dune+.997f*autumn+.701f*ravine+.891f*tea::undergrowth(p)+1.027f*glacialRim(p)+(near?.19f:0)));
    Rng form(hash(rng.s^6574663));
    bool volume=!pine&&sprayTree(m,p,h,c,width,form);
    if(volume){
        // Stems and sprays are already complete.
    }else if(intricate){
        int kind=pine?(rng.coin(.582f)?0:(rng.coin(.072f)?2:1)):
            (dune>.55f?(rng.coin(.62f)?5:3):(rng.coin(.21f)?6:(rng.coin(.48f)?3:5)));
        if(!pine&&autumn>.2f&&rng.coin(.19f))kind=4;
        int pitch=(radius<124&&p.y<37&&p.z>-106)?2:(radius<358?(rng.coin(.26f)?0:1):k);
        float yaw=aim+rng.r(-7.2f,7.2f);
        float sz=width*(pine?1.141f:.96f);
        V hue=mix(c,mix(rgb(0x344b2b),rgb(0x848c45),rng.r()),dune*.543f);
        wood::grow(m,kind,p.up(-h*.026f),h,hue*(pine?1.21f:1.138f),sz,yaw,pitch,tilt*.64f);
        if(pine&&rng.coin(.52f+.29f*prairie)){
            wood::grow(m,0,p.up(-h*.024f),h*rng.r(.62f,.91f),c*1.051f,sz*rng.r(.88f,1.41f),
                       aim+rng.r(-21,21),pitch==2?2:1-k,-tilt*.41f);
        }else if(dune>.31f||(!pine&&rng.coin(.48f))){
            wood::grow(m,rng.coin()?3:5,p.up(-.11f),h*rng.r(.26f,.68f),hue*.88f,sz*1.28f,
                       aim+rng.r(-21,21),pitch,tilt);
        }
    }else nursery::crown(m,species,p,h,c,width,angle,k,tilt,slant);
    if(near&&planes>1){
        float off=g.r(-36,-22)*(p.x>0?1.f:-1.f);
        float shift=g.r(.78f,.98f);
        if(!volume&&((p.z<-71&&p.z>-269&&fabsf(p.x)<112)||(!intricate&&radius<157)))
            nursery::crown(m,species,p,h*.925f,c*shift,width*.91f,aim+off,k^1,-tilt,-.22f);
    }
}
inline bool onRampart(const World& w,V p){
    if(p.x<139||p.z> -191||p.z< -1064||p.x>1064)return false;
    for(size_t k=0;k<w.route.size();k+=2){
        V t=w.route[k];
        if(fabsf(t.x-p.x)<17&&sq(t.x-p.x)+sq(t.z-p.z)<(k%16==0?225.f:91.f))return true;
    }
    return false;
}
inline bool reserved(const World& w,V p){
    V t=dir(Jiang);
    float d=p.dot(t);
    if(d>139&&d<396){
        float u=fabsf(p.dot(t.right())-canalOffset(d));
        if(u<=(d<207?68.f:d<345?96.f:74.f))return true;
    }
    if(p.x<109&&fabsf(p.z+335)<9.41f&&p.y<13.2f)return true;
    if(p.x>-23&&p.x<8&&p.z<-155&&p.z>-305)return true;
    if(p.z< -132&&p.z> -311&&fabsf(p.x-riverbank(p.z))<9.7f)return true;
    if(p.z< -130&&p.z> -363&&p.x>riverbank(p.z)+9&&p.x<riverbank(p.z)+33&&p.y<5)return true;
    if(p.z< -2&&p.z>Ramp-2&&fabsf(p.x)<8.1f)return true;
    if(p.x<0&&p.z<0){
        V f=dir(City);
        float u=p.dot(f.right())/cityScale,d=p.dot(f)/cityScale;
        if(d>pearl(u)-102&&fabsf(u)<min(271.f,d*.363f))return true;
    }
    if(p.z< -245&&city::streets::urban(p))return true;
    return onRampart(w,p)||!w.open(p,.77f);
}
#include "october.inl"
// Keep the original scatter and its random stream intact when replacing the
// low-resolution stones. Submerge part of the scanned asset into the slope.
inline void outcrop(Mesh& m,Rng& scatter,const World& w,V p,float r,Mat old,int rings,int sides){
    Rng g(hash(scatter.s^0xa153192bu));
    scatter.s+=4+(rings+1)*(sides+1);
    float width=r*g.r(1.28f,2.132f);
    V c=mix(white,old.c*1.96f,.251f);
    int group=width<1.18f?1:g.coin(.373f)?2:0;
    if(group==0)c=c*V{1.019f,.98f,.859f};
    V q=w.on(p);
    if(q.x<-162&&q.z>6&&q.z<352&&q.y>7&&w.norm(q).y<.62f){
        V along=dir(Guilin);
        float bank=fabsf(p.dot(along.right())-liRiver(p.dot(along)));
        float cliff=smooth(165,103,bank);
        // Match wet rock to adjacent shady, moss-covered limestone.
        c=mix(c,c*V{.493f,.632f,.612f},cliff);
        width*=1-.274f*cliff;
    }
    size_t first=m.verts.size();
    field::rock(m,g,q,w.norm(q),width,group,c);
    // Protect small, tilted shelves between the steepest river facets.
    float lo=1.e6f,hi=-1.e6f;
    for(size_t k=first;k<m.verts.size();k++){
        V a=m.verts[k].pos;
        float gap=a.y-w.height(a);lo=min(lo,gap);hi=max(hi,gap);
    }
    float zone=.129f*(hi-lo);
    float lift=max(zone-hi,0.f)-max(lo+zone,0.f);
    if(fabsf(lift)>0)for(size_t k=first;k<m.verts.size();k++)m.verts[k].pos.y+=lift;
}
#include "glacial_rim.inl"
inline void reedGroup(Mesh& m, Rng& g,const World& w,V p,float h){
    V tint=mix(V{.733f,.928f,.64f},V{1.042f,.828f,.483f},g.r());
    if(g.coin(.611f)){
        int kind=g.coin(.59f)?field::Rush:field::Plumes;
        field::put(m,kind,p.up(-.146f*h),dir(g.r(0,360)),{0,h*1.27f,0},tint);
    }
    for(int j=0;j<5;j++){
        V q=w.on(p+dir(g.r(0,360))*g.r(.12f,1.052f));
        if(q.y<-.36f)continue;
        float size=h*g.r(.318f,.782f);
        field::put(m,field::Sward0+g.i(0,5),q.up(-.147f*size),dir(g.r(0,360)),{.611f*size,size,.716f*size},tint);
    }
}
// Shorter wind-stunted trees grow on the exposed shoulders of the wall.
// Work in world space at bake time. No foliage changes when the viewer turns.
inline float shelter(const World& w,V p,float h){
    if(p.x<98||p.z> -179||p.x>531||p.z< -718||p.y<16)return h;
    float distance=p.xz().len();
    V axis=p.top(0).unit(),right=axis.right();
    float low=h;
    for(int k=0;k<=263;k++){
        V target=w.route[k];
        float end=target.dot(axis);
        float separation=end-distance;
        if(separation<1||separation>198)continue;
        float lateral=fabsf(target.dot(right))*distance/end;
        if(lateral>13)continue;
        float height=59.125f+(target.y+5.91f-59.125f)*(distance/end)-p.y;
        if(height>h*1.09f||height< -5.7f)continue;
        float margin=smooth(11.5f,4.07f,lateral)*smooth(198,125,separation);
        float limit=max(h*.426f,min(h,height*.932f));
        low=min(low,mix(h,limit,margin*.89f));
    }
    return low;
}
inline void create(Mesh& m,const World& w){
    const int step=112;
    size_t count=0;
    vector<float> understorey(World::N*World::N,1);
    auto contact=[&](V p,float r,float dark){
        int l=int(w.index(p.x-r)),h=int(w.index(p.x+r))+1;
        int b=int(w.index(p.z-r)),f=int(w.index(p.z+r))+1;
        for(int j=b;j<=f;j++)for(int i=l;i<=h;i++){
            float k=sat(1-(sq(w.xx[i]-p.x)+sq(w.xx[j]-p.z))/sq(r));
            auto& occ=understorey[j*World::N+i];
            occ=max(.42f,occ*(1-k*k*dark));
        }
    };
    // A jittered grid is sampled in world coordinates. No vegetation is regenerated on a turn.
    for(int bz=-13;bz<13;bz++)for(int bx=-13;bx<13;bx++){
        float radial=V2{bx+.5f,bz+.5f}.len()*step;
        if(radial>1410)continue;
        int n=radial<338?38:radial<683?31:radial<962?22:17;
        Rng g(hash((bz+17)*128+bx+17)^46131);
        vector<Tree> trees;
        vector<V> scree;
        for(int j=0;j<n;j++)for(int i=0;i<n;i++){
            float x=(bx+(i+g.r(.037f,.969f))/n)*step;
            float z=(bz+(j+g.r(.037f,.969f))/n)*step;
            V p=w.on({x,0,z});
            float r=p.xz().len(),y=p.y;
            if(y<.13f||y>302||r<10||r>1430)continue;
            if(x>311&&z>81){
                float d=p.dot(dir(Pasture));
                if(d>364&&d<554&&fabsf(p.dot(dir(Pasture).right())-melt::centre(d))<melt::half(d)+.81f)continue;
            }
            V normal=w.norm(p);
            float a=atan2f(x,z)/Rad;
            float v=fb(x*.0082f,z*.0082f,4),u=fb(x*.036f+3,z*.036f,3),patch=noise(x*.027f,z*.027f+51);
            auto zone=[&](float ax,float half,float fade=10){return smooth(half+fade,half-fade,fabsf(da(a+v*8,ax)));};
            float wall=zone(Wall,23,8),desert=zone(Oasis,21,9),snow=zone(Xizang,23,9);
            float jungle=zone(-45,44),field=zone(Pasture,23,8),town=zone(City,26,11);
            float coast=zone(Jiang,24);
            float dry=sat(desert+.34f*field);
            float slope=smooth(.174f,.72f,normal.y+u*.31f);
            float karst=zone(-69,20,9)*smooth(12,55,y)*smooth(1120,667,r);
            float ivy=smooth(.27f,.61f,noise(x*.076f,z*.055f+32.f)+patch*.27f+u*.52f);
            slope=max(slope,karst*ivy*(.18f+.79f*smooth(.081f,.43f,normal.y+u*.18f)));
            if(r<72){dry*=.16f;field*=.24f;snow*=.47f;town*=.41f;jungle=max(jungle,.53f);}
            if(x>0&&z<0){
                float d=p.dot(dir(Oasis)),s=fabsf(p.dot(dir(Oasis).right()));
                dry=max(dry,smooth(139,199,d)*smooth(401,320,d)*smooth(123,58,s+v*32+u*9));
            }
            if(x>70&&x<300&&fabsf(z+205-x*.487f)<71){
                dry*=smooth(151,243,x);
                dry=max(dry,smooth(151,209,x+u*17));
            }
            if(x>79&&z<6){
                float d=p.dot(dir(Oasis)),s=p.dot(dir(Oasis).right());
                dry=max(dry,smooth(82,125,d)*smooth(360,241,d)*smooth(127,74,fabsf(s)+11*v+12*u));
            }
            float cover=sat(.36f+.60f*jungle+.51f*wall-.57f*town-.29f*coast);
            // Open grass between groves, with isolated bands of spruce along the ridges.
            float line=sin(.041f*x-.012f*z+v*7)*.5f+.5f;
            float meadow=smooth(.63f,.91f,.39f*patch+.56f*line+u*.34f)*smooth(154,270,r);
            cover=mix(cover,.027f+.76f*meadow,field);
            cover=mix(cover,.14f+.33f*patch,snow*smooth(210,357,r));
            if(coast>.12f||town>.21f)cover=max(cover,smooth(14,68,y)*.62f+.068f+.091f*coast);
            if(x<-23&&x>-92&&z< -160&&z> -349)cover=.14f;
            if(x>75&&x<190&&z< -90&&z> -392)cover=mix(.32f,.87f,smooth(9,45,y));
            if(r<86)cover=max(cover,.71f);
            if(y<2.66f)cover*=.75f;
            if(x>77&&x<160&&z< -89&&z> -246&&y<13){
                float belt=smooth(153,134,x+u*8)*smooth(-89,-126,z);
                dry*=1-belt;
                cover=max(cover,belt*(.26f+patch*.28f));
            }
            if(x>97&&z>-50&&r<508){
                float d=p.dot(dir(Pasture)),s=p.dot(dir(Pasture).right());
                float clearing=smooth(116,67,fabsf(s))*smooth(480,264,d)*smooth(94,162,d);
                cover*=1-.944f*clearing;
            }
            if(p.x>115&&p.z<75){
                float sand=w.map[w.ix(int(World::index(p.x)+.5f),int(World::index(p.z)+.5f))].dry;
                dry=max(dry,sand*smooth(266,329,p.dot(dir(Oasis))));
            }
            float alpine=mountainBand(p);
            if(alpine>0)cover*=mix(1.f,.037f+.351f*planting(w,p),alpine);
            cover*=slope*(1-smooth(.09f,.786f,dry))*smooth(293,139,y+u*47-smooth(.22f,.97f,wall)*73);
            cover*=smooth(1430,1080,r)*std::clamp(.91f+v*.53f+u*.83f,.18f,1.49f);
            bool rock=(y<2.f&&g.coin(.094f)||normal.y<.68f&&g.coin(.032f)||r<72&&g.coin(.174f))&&r<640&&dry<.46f;
            if(!rock&&!g.coin(cover))continue;
            if(reserved(w,p))continue;
            if(rock){
                if(snow<.64f&&r>63&&normal.y<.24f)continue;
                scree.push_back(p);continue;
            }
            bool conifer=g.coin(.062f+.951f*field+.72f*snow+.15f*jungle+.18f*wall);
            float k=1+smooth(420,1030,r)*.56f;
            float h=g.r(4.61f,11.96f)*k*(.93f+.46f*u+.18f*patch);
            if(x>71&&x<175&&z< -109&&z> -377&&y<8)h*=.74f;
            if(r<71)h*=.773f;
            h*=.52f+.48f*slope;
            if(conifer)h*=1.28f;
            h*=1-karst*(.17f+.42f*smooth(.56f,.13f,normal.y));
            if(r>232&&p.y>13)h*=.88f;
            if(r<197&&jungle>.56f)h*=.81f;
            float warm=wall*smooth(.01f,.54f,.26f+v*.69f+u*.38f+g.r(-.26f,.43f));
            float yellow=smooth(.16f,.84f,patch+.38f*v+g.r(-.28f,.28f));
            V color;u32 species;
            if(conifer){
                species=g.coin(.28f-.24f*field)?Pine:Fir;
                color=mix(rgb(0x183f39),rgb(0x527450),g.r())*(.96f+.31f*u);
                if(wall>.71f&&patch>.64f)color=mix(color,rgb(0xb08531),.65f);
            }else{
                color=forestColor(warm,yellow,g)*g.r(.83f,1.2f);
                color=mix(color,mix(rgb(0x254739),rgb(0x77874d),g.r(.09f,.84f)),.734f*jungle);
                species=g.coin(.57f)?Elm:Maple;
            }
            float blend=World::shoulder(p)*smooth(12,39,p.y);
            if(blend>.001f){
                Rng take(hash(g.s^31741999u));
                V autumn=w.fall(p);
                V hue=pigment(autumn,u,take);
                h*=1-.249f*blend;
                color=mix(color,skylight(w,mix(color,hue,conifer?.457f:.89f),p,h),blend);
            }
            h=shelter(w,p,h);
            if(tea::tended(w,p,.051f))continue;
            contact(p,h*(conifer?.404f:.58f)+.79f,.52f);
            p=p.up(-.025f*h);
            trees.push_back({p,h,color,species});
        }
        if(trees.empty()&&scree.empty())continue;
        m.batch();
        for(auto p:scree)outcrop(m,g,w,p,g.r(.77f,2.62f),Mat(mix(rgb(0x444845),rgb(0x92876c),g.r()),Scree,4),3,6);
        if(radial<596){
            for(auto t:trees){
                V p=t.p;
                m.cone(p.up(-.18f),p.up(t.h*.524f),t.h*.022f,t.h*.009f,Mat(0x473c31),3,false);
            }
        }
        m.batch(Leaves);
        for(auto t:trees){
            int passes=(t.p.xz().len()<200||t.p.y<16&&t.p.xz().len()<341)?3:2;
            sapling(m,g,t.p,t.h,t.c,t.id,passes);
            if(t.p.xz().len()<400&&g.coin(t.id==Fir?.18f:.47f)){
                nursery::crown(m,g.coin()?4:0,t.p.up(-.092f*t.h),t.h*.47f,t.c*.84f,1.14f,
                    balancedYaw(t.p,atan2f(-t.p.x,-t.p.z)/Rad)+g.r(-27,27),g.i(0,1),g.r(-.16f,.16f),-.34f);
            }
        }
        m.batch();count+=trees.size();
    }
    upland(m,w,contact);
    treeline(m,w);
    tea::cultivate(m,w);
    hillside(m,w,contact);
    // Irregular stands of taller evergreens and a shorter, denser tier of
    // scanned bushes in the sheltered folds of the Zhejiang foothills.
    for(int belt=-5;belt<=4;belt++){
        Rng grove(83648+belt);
        m.batch(Leaves);
        for(int i=0;i<2040;++i){
            float u=grove.r(0,88)+88*belt,d=grove.r(491,1232);
            V p=w.on(tea::site(u,d));
            if(p.y<.41f||p.y>147||tea::tended(w,p,-.007f)||w.norm(p).y<.24f)continue;
            float nest=fb(.01f*u,d*.012f,3);
            float scatter=sat(.52f+nest*.691f+fb(u*.058f,d*.056f,3)*.321f);
            if(!grove.coin(tea::undergrowth(p)*scatter))continue;
            bool fir=grove.coin(.137f+nest*.25f);
            bool bush=grove.coin(.389f)&&!fir;
            float h=grove.r(5.73f,14.28f)*(fir?1.28f:bush?.571f:1);
            float w0=grove.r(.77f,1.26f);
            V c=mix(rgb(0x1e4233),rgb(0x778345),sat(grove.r(.18f,.96f)+nest*.67f))*(fir?.839f:1.157f);
            float a=atan2f(-p.x,-p.z)/Rad+grove.r(-14,14);
            int species=fir?0:bush?grove.i(7,10):grove.i(3,6);
            if(fir||bush)wood::grow(m,species,p.up(-h*.063f),h,c,w0,a,grove.i(0,1),grove.r(-.12f,.12f));
            else wood::scrub(m,species,p.up(-h*.101f),h,c,w0,a,grove.i(0,1),grove.r(-.12f,.12f));
            contact(p,h*.442f+1.2f,.35f);
        }
        m.batch();
    }
    // A lower layer of alder and scrub breaks up the bank behind the Japanese homes.
    // Leave the sun's reflection and the large dune saddle open.
    for(int row=0;row<4;row++){
        Rng g(45101+row);
        m.batch(Leaves);
        for(int j=0;j<2261;j++){
            float z=g.r(-453,-215),x=g.r(100,130)+row*30;
            V p=w.on({x,0,z});
            if((x<109&&fabsf(z+335)<9.41f&&p.y<13.2f)||p.y<7.1f||!w.open(p,1.3f)||w.norm(p).y<.112f||onRampart(w,p))continue;
            float pattern=fb(x*.027f,z*.027f,4);
            if(noise(x*.091f,z*.087f)+pattern*.46f<.158f)continue;
            float h=g.r(3.11f,7.45f);
            V foliage=mix(rgb(0x353f2b),rgb(0x947934),sat(.43f+pattern+g.r(-.19f,.27f)));
            if(g.coin(.19f))foliage=mix(foliage,rgb(0x9e4630),.53f);
            sapling(m,g,p.up(-.33f),h,foliage,g.coin(.71f)?Elm:Maple,2,1.28f);
            contact(p,h*.61f,.29f);
        }
        m.batch();
    }
    // The broken evergreen silhouette hides the desert floor from the lay-by.
    {
        Rng g(64239);
        m.batch(Leaves);
        for(int j=0;j<980;j++){
            float x=g.r(49,118),z=g.r(-121,-50);
            V p=w.on({x,0,z});
            if(p.y<1.31f||!w.open(p,1.06f)||w.norm(p).y<.37f)continue;
            float fall=smooth(117,93,x)*smooth(-48,-60,z)*smooth(-125,-89,z);
            if(fall<.02f||!g.coin(fall*(.63f+.32f*noise(x*.174f,z*.146f))))continue;
            float h=g.r(3.25f,7.25f)+1.45f*fb(x*.071f,z*.071f,3);
            bool pine=g.coin(.22f);
            V col=mix(rgb(0x394e36),rgb(0x989446),sat(.46f+.53f*fb(x*.061f,z*.061f,3)+g.r(-.28f,.28f)));
            if(g.coin(.13f))col=mix(col,rgb(0xb9612e),.81f);
            sapling(m,g,p.up(-.33f),h*(pine?1.18f:1.f),col,pine?Pine:Elm,3,1.17f);
            contact(p,h*.59f,.33f);
        }
        m.batch();
    }
    // Willow windbreak and stony scrub between the settlement and the caravan trail.
    {
        Rng g(10939);
        m.batch(Leaves);
        for(int j=0;j<830;j++){
            float x=g.r(84,178),z=g.r(-161,-89);
            V a=w.on({x,0,z});
            if(a.y<.42f||a.y>24||!w.open(a,1.93f)||w.norm(a).y<.43f)continue;
            float u=a.dot(dir(Oasis).right()),d=a.dot(dir(Oasis));
            if(u<33||d>184)continue;
            float fade=smooth(33,69,u);
            float fit=fade*(.48f+.53f*noise(x*.139f,z*.091f));
            if(!g.coin(fit))continue;
            float h=g.r(2.7f,8.25f)*(.51f+.57f*fade);
            V col=mix(rgb(0x526744),rgb(0xa88839),g.r(.059f,.89f));
            sapling(m,g,a.up(-.085f),h,col,g.coin(.74f)?Elm:Maple,3,g.r(.56f,1.24f));
            contact(a,h*.59f,.42f);
        }
        m.batch();
        for(int j=0;j<191;j++){
            V a=w.on({g.r(81,161),0,g.r(-152,-83)});
            if(a.y<.24f||a.y>12||!w.open(a,1.69f)||a.dot(dir(Oasis).right())<39)continue;
            outcrop(m,g,w,a,g.r(.55f,1.77f),Mat(mix(rgb(0x5c5147),rgb(0xb99667),g.r()),Scree,3.32f),2,6);
        }
    }
    // Water-level boulders and rushes are grounded on the actual sampled
    // banks. Their clustered footprints break the otherwise smooth shoreline.
    for(int side:{1,-1}){
        Rng g(87072+side);
        vector<V> rushes;
        m.batch();
        for(int j=0;j<(side>0?9200:11500);j++){
            float x=side*(side>0?g.r(30,112):g.r(49,194)),z=g.r(-151,-32);
            V p=w.on({x,0,z});
            if(p.y<-.62f||p.y>1.53f||!w.open(p,2.06f))continue;
            float chance=noise(.146f*x,.177f*z)+.46f*fb(.051f*x,.093f*z,3);
            if(chance>.32f&&p.y>-.27f&&p.y<.79f&&g.coin(.39f))rushes.push_back(p);
            else if(chance<.38f||g.coin(.31f)){
                float r=g.r(.32f,1.09f)*g.r(.91f,1.76f);
                V c=mix(rgb(0x514b47),rgb(0x93856e),g.r(.04f,.94f));
                outcrop(m,g,w,p,r,Mat(c,Scree,2.53f),3,7);
                contact(p,r*1.14f,.38f);
            }
        }
        m.batch(Leaves);
        for(auto p:rushes)reedGroup(m,g,w,p,g.r(.82f,1.72f));
        m.batch();
    }
    // The terrain stores diffuse occlusion at its shared grid points. Update both
    // copies at tile joins so trunks never hover over a brightly lit hillside.
    for(size_t b=0;b<m.batches.size();b++){
        auto& a=m.batches[b];if(!(a.flags&Terrain))continue;
        u32 first=m.indices[a.start],last=first+32*32;
        for(u32 j=first;j<last;j++){
            auto& v=m.verts[j];
            int i=w.ix(int(w.index(v.pos.x)+.5f),int(w.index(v.pos.z)+.5f));
            v.irradiance=pack({},byte(understorey[i]*w.occlusion[i]));
        }
    }
    printf("Watershed trees: %zu. Solid crowns: %u\n",count,spatialCrowns);
    m.report("groves");
}
}
