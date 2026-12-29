#pragma once
#include "mesh.hpp"
#include "meltwater.hpp"
#include <thread>
#include <atomic>
namespace valley {
// All eight watersheds share the same sampled surface. Angles are just a convenient
// coordinate system for placing ridges and rivers, never a visibility switch.
constexpr float Jiang=-112,Guilin=-67,Forest=-22,Xizang=22,Pasture=67,Oasis=111,Wall=154,City=-157;
constexpr float Bearings[]={Jiang,Guilin,Forest,Xizang,Pasture,Oasis,Wall,City};
inline float da(float a,float b){return std::remainder(a-b,360.f);}
inline float dist(V p,V q){return (p-q).xz().len();}
inline float gauss(float x){return expf(-x*x);}
inline float slopeMask(float s,float x){return smooth(s+8,s-8,fabsf(x));}
inline float liRiver(float d){return 31*sinf(.016f*d-2.04f)+6.53f*sinf(.041f*d)+.027f*d*sinf(.025f*d);}
inline float brook(float d){
    return 8.4f+.024f*d+16.7f*sinf(.034f*d-.51f)+7.71f*sinf(.055f*d+.71f)-51*smooth(205,112,d);
}
inline float crescent(float d,float s){
    // Two curved banks taper toward the two horns of the crescent.
    float t=(s-1.5f)/108.f;
    // Stop the parabola at both tips. Its continuation used to cut a trench
    // hundreds of metres beyond the oasis, in the next watershed.
    float arc=std::clamp(t,-1.f,1.f);
    float bank=173+131*arc*arc+5*arc+1.62f*sinf(.129f*s);
    float inside=253+51*arc*arc+5*arc+.97f*sinf(.102f*s);
    float u=max(bank-d,d-inside)/(75.f*sqrtf(1+.77f*arc*arc));
    float out=max(0.f,fabsf(t)-1.f)*2.21f;
    return out>0?sqrtf(out*out+sq(u)):u;
}
inline constexpr V pitches[]={{251,-37,1.196f},{267,-54,1.22f},{256,-67,1.15f},{237,-57,1.077f},{226,-36,1.14f},
    {188,59,1.17f},{174,46,1.12f},{335,71,1.24f},{343,88,1.115f}};
inline float barkhan(float phase){
    float f=fract(phase);
    float k=f-.312f;
    float v=sqrtf(k*k+.00171f)-.011f;
    return powf(sat(1-v/(k<0?.312f:.688f)),k<0?1.42f:1.26f);
}
constexpr float cityScale=1.82f;
inline float canalOffset(float d){return 12.5f*sinf((d-131)*.023f)+14.32f*sinf((d-176)*.0105f);}
inline float channelAxis(float d){
    return 36+154*smooth(246,527,d)+171*smooth(539,767,d)+17*sinf(d*.019f);
}
inline float pearl(float s){return 363+57*sinf(.009f*s+.55f)+.00029f*s*s;}
inline float ridgeAxis(float d){return 21+65*sinf(.016f*d+.9f)+d*.154f*sinf(.0086f*d-2.42f);}
inline float ridgeH(float d){return 65+smooth(145,510,d)*78+20*sinf(.025f*d)+17*sinf(.041f*d-.8f)+smooth(530,1130,d)*105;}
inline float riverbank(float z){return 92+10*sinf(z*.039f)+.024f*(z+215);}
inline float peakNoise(float x,float z,int oct=6){
    float r=0,k=1,m=0,weight=1;
    for(int i=0;i<oct;++i){
        float t=1-fabsf(noise(x,z)*2-1);
        t=t*t*weight;weight=sat(.21f+t*1.83f);
        r+=k*t;m+=k;k*=.536f;
        float q=x*1.36f+z*1.53f;
        z=z*1.36f-x*1.53f+8.75f;x=q+29.4f;
    }
    return r/m;
}
struct Formation {V p,a;float rx,rz,h,k;};
inline vector<Formation> karstPeaks(){
    vector<Formation> peaks;
    Rng g(6482);
    for(int i=0;i<170;i++){
        float a=g.r(-94,-43),r=g.r(248,1521);
        V p=polar(a,r);
        float x=p.dot(dir(Guilin).right()),z=p.dot(dir(Guilin));
        float size=g.r(22,54)+r*.041f;
        if(fabsf(x-liRiver(z))<size*.7f+g.r(24,62))continue;
        peaks.push_back({p,dir(g.r(0,360)),size,size*g.r(.71f,1.77f),
                         (size*g.r(1.37f,3.01f)+28)*smooth(106,250,r),g.r(.36f,.84f)});
    }
    for(auto f: {V{-85,83,255},V{-49,106,273},V{-77,109,398},V{-88,137,449},V{-58,107,423},V{-64,108,607},V{-76,145,714},V{-84,149,610}}){
        peaks.push_back({polar(f.x,f.z),dir(Guilin),f.y*.356f,f.y*.462f,f.y,.65f});
    }
    return peaks;
}
inline vector<V> rampart(){
    vector<V> cp={{321,24,-220},{292,40,-253},{282,66,-298},{249,74,-331},
       {196,95,-329},{172,84,-359},{180,104,-414},{229,128,-436},{281,119,-454},
       {338,149,-447},{382,168,-498},{360,164,-542},{327,181,-572},{275,175,-603},
       {218,188,-648},{191,179,-708},{234,207,-752},{297,235,-783},{305,239,-842},
       {366,226,-913},{465,213,-984},{556,252,-965},{617,237,-984},{718,257,-969},
       {816,231,-1014},{921,251,-995},{1010,226,-1010}};
    vector<V> track;
    for(int k=0;k+1<(int)cp.size();k++){
        V a=cp[max(0,k-1)],b=cp[k],c=cp[k+1],d=cp[min(k+2,(int)cp.size()-1)];
        for(int j=0;j<16;j++){
            float t=j/16.f;
            track.push_back(b+((c-a)+(a*2-b*5+c*4-d+(b*3-a-c*3+d)*t)*t)*(.5f*t));
        }
    }
    track.push_back(cp.back());
    return track;
}
struct TerrainSample {float h;V color;float dry;};
struct World {
    static constexpr int Half=496,N=2*Half+1;
    const vector<Formation> peaks=karstPeaks();
    const vector<V> route=rampart();
    vector<float> xx;
    static constexpr int Field=1025;
    vector<float> erg,longjing,ranwu,benches,timber;
    vector<V> october;
    static float shoulder(V p){
        return smooth(-48,30,p.x)*smooth(256,151,p.x)*smooth(538,667,-p.z)*smooth(1511,1312,-p.z);
    }
    V fall(V p)const{
        float u=std::clamp(p.x+64,0.f,319.999f),v=std::clamp(-p.z-496,0.f,1023.999f);
        int i=int(u),j=int(v);
        const auto* k=&october[j*321+i];
        return mix(mix(k[0],k[1],u-i),mix(k[321],k[322],u-i),v-j);
    }
    float duneHeight(float d,float s)const{return sampleField(erg,d-150,s);}
    static float sampleField(const vector<float>& field,float d,float s){
        float x=std::clamp(512+s,0.f,Field-1.001f),y=std::clamp(d,0.f,Field-1.001f);
        int i=int(x),j=int(y);x-=i;y-=j;
        const auto* q=&field[j*Field+i];
        return mix(mix(q[0],q[1],x),mix(q[Field],q[Field+1],x),y);
    }
    vector<TerrainSample> map;
    vector<V> normals;
    vector<float> occlusion;
    // Planting restrictions for plinths, paths and individually modelled sites.
    mutable vector<V> clearings;
    void clear(V p,float r)const{clearings.push_back(p.top(r));}
    bool open(V p,float gap=0)const{
        for(auto q:clearings)if(sq(q.x-p.x)+sq(q.z-p.z)<sq(q.y+gap))return false;
        return true;
    }
    static float coord(int i){return copysignf(154*(expf(abs(i)/146.f)-1),float(i));}
    static float index(float x){return std::clamp(Half+copysignf(log1pf(fabsf(x)/154)*146,x),0.f,float(N)-1.001f);}
    int ix(int i,int j)const{return std::clamp(j,0,N-1)*N+std::clamp(i,0,N-1);}
    float height(float x,float z)const{
        float a=index(x),b=index(z);int i=int(a),j=int(b);a-=i;b-=j;
        auto p=&map[j*N+i];
        return a+b<=1?p[0].h+(p[1].h-p[0].h)*a+(p[N].h-p[0].h)*b:
          p[N+1].h+(p[N].h-p[N+1].h)*(1-a)+(p[1].h-p[N+1].h)*(1-b);
    }
    float height(V p)const{return height(p.x,p.z);}
    V on(V p,float up=0)const{return p.top(height(p)+up);}
    V norm(V p)const{return normals[ix(int(.5f+index(p.x)),int(.5f+index(p.z)))];}
    float altitude(float x,float z)const{return height(x,z);}
    // Sample the complete footprint. Houses on the sloped banks have real plinths.
    bool plinth(Mesh& m,V& center,V f,float width,float depth,float maxRise,float shore=.42f)const{
        float lo=1e6f,hi=-1e6f;
        for(int z=-2;z<=2;++z)for(int x=-2;x<=2;++x){
            V q=center+f.right()*(x*width*.26f)+f*(z*depth*.26f);
            float h=height(q);
            hi=max(h,hi);lo=min(h,lo);
        }
        if(lo<shore||hi-lo>maxRise)return false;
        center.y=hi+.053f;
        clear(center,sqrtf(width*width+depth*depth)*.52f);
        float ht=hi-lo+.724f;
        m.localBox(center.up(-ht*.5f),f,{width+.469f,ht,depth+.52f},{0x7c7063,Scree,3.2f});
        m.localBox(center.up(-.097f),f,{width+.81f,.241f,depth+.77f},{0xa59b89,Cement,3.77f});
        return true;
    }
    TerrainSample eval(float x,float z) const {
        V p{x,0,z};
        float r=p.len(),a=atan2f(x,z)/Rad;
        float n=fb(x*.0072f,z*.0072f,5),q=fb(81+x*.019f,z*.019f,4);
        float coarse=fb(x*.0021f+12,z*.0021f-4,5);
        float high=peakNoise(x*.0044f+32,z*.0044f,6);
        float az=a+n*8+coarse*6;
        auto w=[&](float c,float b=23,float k=10){return smooth(b+k,b-k,fabsf(da(az,c)));};
        float fj=w(Forest),sn=w(Xizang,25,12),xm=w(Pasture),du=w(Oasis),gw=w(Wall),ci=w(City),jn=w(Jiang),gl=w(Guilin);
        float hill=.4f+.93f*n+.49f*coarse+.17f*q;
        float far=smooth(350,1800,r),deep=smooth(1200,3160,r);
        float h=-7+hill*36+far*(83+high*206+coarse*95)+deep*(160+coarse*300+high*270);
        float valley=-12+26*hill+high*9 +smooth(192,720,r)*(44+26*hill);
        float crag=hiCrags(x,z,r,coarse);
        float hmount=valley+crag*.54f+far*(119+high*227+coarse*147);
        h=mix(h,hmount,fj);
        if(sn>0||xm>0){
            // Eroded high-range spurs, with a lower saddle left for the setting sun.
            float snowridge=(176+253*high+106*coarse+102*n)*smooth(750,1470,r)+deep*(118+226*high);
            V t=dir(Xizang);
            float d=p.dot(t),s=p.dot(t.right());
            float peak=0;
            for(auto b:{V{-28,635,1420},V{-306,442,1280},V{258,508,1340},V{603,457,1580},V{-527,341,1270},V{113,310,1170}}){
                float dx=s-b.x+n*81+36*q,dz=d-b.z+coarse*157;
                float m=sqrtf(sq(dx*1.23f)+sq(dz));
                float ribs=.76f+.25f*fabsf(sinf(atan2f(dx,dz)*3.5f+.18f*q+.0073f*dz));
                peak=max(peak,b.y-m*ribs);
            }
            peak+=min(1.f,peak/230)*(high*118-50+n*86+q*31);
            float snowbase=mix(1.f,33+39*hill+58*high,smooth(403,820,r))+.23f*snowridge;
            float snow=max(max(peak,snowbase),snowridge*.922f);
            snow-=smooth(505,673,r)*smooth(1054,710,r)*(71-71*high+42*q);
            float lake=1-smooth(138,211,fabsf(s-41*sinf(d*.014f)-8)-.064f*d+n*85);
            snow=mix(snow,-12+6*q,lake*smooth(642,401,d)*smooth(55,170,d));
            snow=mix(snow,26*hill-6+24*high,smooth(472,220,r)*smooth(130,222,fabsf(s)));
            h=mix(h,snow,sn);
            float grass=12+26*sinF(x,z)+20*coarse+17*n+q*1.16f
                      +smooth(120,455,r)*47+smooth(344,862,r)*(42+50*hill);
            grass+=smooth(580,1380,r)*(308*high+235+coarse*186)*(.27f+.73f*smooth(3,20,fabsf(da(a,SunYaw))));
            grass+=deep*(170+120*high);
            grass*=1-.55f*gauss(da(a,SunYaw)/8)*smooth(210,710,r);
            float glen=20+44*sinf(x*.019f)+19*sinf(x*.038f);
            grass-=smooth(80,0,fabsf(z-glen))*18;
            h=mix(h,grass,xm*(1-sn*.53f));
        }
        if(du>0){
            V t=dir(Oasis);float d=p.dot(t),s=p.dot(t.right());
            float ax=d+.27f*s+18*sinf(.032f*s+.009f*d)+28*sinf(.021f*s-.005f*d)+25*coarse+q*3;
            float phase=fract(ax/107);
            float slip=phase<.24f?powf(phase/.24f,.85f):.5f+.5f*cosf((phase-.24f)/.76f*Pi);
            float dune=13+(.19f+.81f*smooth(105,400,r))*(44+48*coarse+10*sinf(s*.03f))*slip
                      +n*8+q*.82f+max(r-238,0.f)*.126f+deep*(164+180*high+122*coarse);
            // The hollow at Crescent Spring crosses the water datum.
            float shape=crescent(d,s);
            float lake=std::clamp(shape*21.f,-6.f,13.f)+.41f*q;
            h=mix(h,mix(dune,lake,smooth(.94f,.18f,shape)),du);
        }
        if(gw>0){
            V f=dir(Wall);
            float d=f.dot(p),s=f.right().dot(p),delta=fabsf(s-ridgeAxis(d));
            float g=11+47*hill+high*46+far*(191+246*high+97*coarse);
            float crest=ridgeH(d)-delta*(.71f+.12f*n)+n*18+q*5;
            float ledge=mix(max(g,crest),ridgeH(d)+q*1.3f,smooth(36,4,delta));
            h=mix(h,ledge,gw);
        }
        if(ci>0){
            V f=dir(City);float d=f.dot(p),s=f.right().dot(p);
            float river=fabsf(d-pearl(s/cityScale)*cityScale+n*10)/cityScale;
            float base=4.4f+3*n+smooth(1610,3030,r)*(42+134*high+136*coarse);
            base=mix(-5.f,base,smooth(55,66,river));
            h=mix(h,base,ci);
        }
        if(jn>0){
            float plain=6+21*n+28*coarse+smooth(350,1160,r)*(56+110*high+110*coarse)+deep*(300+175*high);
            h=mix(h,plain,jn);
        }
        if(gl>0||a<-80&&a>-105||a<-31&&a>-52){
            float hills=0;
            for(auto &e:peaks){
                V t=p-e.p;
                if(fabsf(t.x)>e.rx+e.rz||fabsf(t.z)>e.rx+e.rz) continue;
                float rr=sq(t.dot(e.a)/e.rx)+sq(t.dot(e.a.right())/e.rz);
                rr=rr*(1+q*.33f+n*.17f);
                if(rr<1){
                    float top=1-rr*.885f-sqrtf(rr)*.115f;
                    float rim=fb(t.x*.094f+32.f,t.z*.087f+17.f,3);
                    float ribs=peakNoise(x*.049f-z*.016f,z*.063f,4);
                    float weather=(.112f*rim+.131f*(ribs-.53f))*smooth(.03f,.36f,rr);
                    float ht=powf(max(.0001f,top),e.k*.93f)*e.h*(1+.248f*q+.161f*n+weather);
                    ht*=1-.156f*smooth(115,176,ht)*smooth(635,347,r);
                    hills=max(hills,ht);
                }
            }
            V f=dir(Guilin);
            float d=f.dot(p),s=f.right().dot(p),toChannel=fabsf(s-liRiver(d)+n*16);
            float base=6+18*n+smooth(810,1830,r)*(88*high+30+89*coarse)+deep*152;
            float gh=base+hills*(.773f-.31f*smooth(338,871,r));
            gh=mix(-9.f,gh,smooth(25,46,toChannel)*.97f+.03f);
            float strength=smooth(17,71,gh)*smooth(801,323,r);
            float scarp=fb(x*.041f+z*.018f,z*.029f,3);
            float ribs=peakNoise(x*.066f,z*.084f,4);
            gh+=(6.4f*scarp+6.3f*(ribs-.369f)+3.1f*fb(x*.153f,z*.117f,3))*strength;
            h=mix(h,gh,gl);
        }
        // Common near catchment, crossed by streams and dotted with rocky islets.
        float edge=104+41*n+22*coarse+13*q-19*xm-21*fj+14*ci;
        h=mix(-10+14*n,h,smooth(edge-30,edge+27,r));
        h=max(h,-17+24*n+12*high+8*coarse+smooth(148,100,r)*3);
        if(x<0&&z<90){
            V t=dir(Jiang);
            float d=p.dot(t),s=p.dot(t.right());
            float u=s-canalOffset(d);
            float edgeJ=smooth(69,117,d)*smooth(481,386,d)*smooth(188,113,fabsf(u));
            float low=-6+3*q;
            float w0=50+smooth(161,233,d)*26;
            float outer=smooth(w0-11,w0+19,fabsf(u)+n*26+q*11);
            float shore=1.17f+q*4.16f+n*6.78f+5.11f*smooth(56,142,fabsf(u));
            float hJ=mix(low,shore,outer);
            float bank=smooth(127,148,d)*smooth(207,182,d)*smooth(18,48,fabsf(u)+q*13);
            hJ=mix(hJ,1.32f+q*1.69f,bank);
            hJ=max(hJ,mix(-7.f,3.43f+9*q,smooth(293,384,d)*smooth(12,33,fabsf(u+4))));
            h=mix(h,hJ,edgeJ);
        }
        if(z<0){
            // The southern river is a tributary of the central lake.
            float b=riverbank(z);
            float south=smooth(90,174,-z)*smooth(490,351,-z);
            float xx=smooth(-97,-60,x)*smooth(b+39,b+6,x);
            float urban=mix(3.72f+n*1.1f,-5.4f,smooth(-2,2,x));
            urban=mix(urban,5.f+6*n,smooth(b-4,b+4,x));
            urban=mix(urban,-7.f,smooth(-186,-139,z));
            h=mix(h,urban,xx*south);
            float marsh=smooth(6,18,x)*smooth(b+15,b-24,x)*smooth(-33,-97,z)*smooth(-440,-312,z);
            h=mix(h,-6.f,marsh);
            if(z< -130)h=mix(h,-4.f,smooth(107,75,fabsf(x))*smooth(-128,-163,z)*smooth(-190,-164,z));
            h=mix(h,-8.f,smooth(-185,-158,z)*smooth(-13,-4,x)*smooth(42,18,x)*smooth(-45,-102,z));
        }
        if(x>0){
            // Long diagonal valley beyond the town: leave an open line to the sunset.
            float basin=smooth(81,107,x)*smooth(475,312,x)*smooth(161,73,fabsf(z+205-x*.487f));
            h=mix(h,min(h,4+max(0.f,x-115)*.08f+n*6+q*3),basin);
            float shore=smooth(riverbank(z)-4,riverbank(z)+6,x)*smooth(179,128,x)*smooth(-55,-138,z)*smooth(-462,-360,z);
            h=mix(h,4+n*2+q,shore);
            V t=dir(Oasis);float s=p.dot(t.right()),d=p.dot(t);
            float shape=crescent(d,s);
            float hollow=std::clamp(shape*24.f,-8.f,12.f)+q*.53f;
            float mw=smooth(1.07f,.1f,shape);
            h=mix(h,hollow,mw);
            h=mix(h,min(h,2+q*1.4f+n*1.9f+max(0.f,202-d)*.08f),smooth(93,23,fabsf(s))*smooth(230,183,d)*smooth(75,110,d));
        }
        h*=1-smooth(533,1774,r)*.45f*(1-sn)*(1-gl*.38f);
        if(z< -247&&z> -732){
            float course=fabsf(x-(40+57*sinf((-z-310)*.0086f)));
            float channel=smooth(-247,-382,z)*smooth(-732,-557,z)*smooth(79,39,course+n*17);
            h=mix(h,-6+q*3,channel);
        }
        // The river drains the western canals into the meander in front of the Bund.
        if(x<0&&z<0){
            V axis=dir(City);float d=p.dot(axis),u=p.dot(axis.right());
            float offset=fabsf(u-channelAxis(d)+q*3.6f+n*7.1f);
            float width=21+33*smooth(240,493,d);
            float river=smooth(width+14,width-7,offset)*smooth(45,116,d)*smooth(863,725,d);
            h=mix(h,-6+q*3,river);
            float valleyFloor=smooth(52,114,u)*smooth(190,338,d)*smooth(476,354,u)*smooth(850,570,d);
            h=mix(h,min(h,12+max(0.f,u-240)*.047f+n*11+q*6),valleyFloor);
        }
        if(x< -26&&z<104&&z> -350){
            V t=dir(Jiang);
            float d=p.dot(t),u=p.dot(t.right())-canalOffset(d);
            float edge=72+24*smooth(182,229,d)-22*smooth(338,384,d);
            float section=smooth(100,141,d)*smooth(439,391,d)*smooth(edge+26,edge-4,fabsf(u)+n*19+q*7);
            h=mix(h,min(h,1.24f+q*1.14f),section);
            float width=11+2.1f*n;
            float water=smooth(94,134,d)*smooth(426,384,d)*smooth(width+7,width-3,fabsf(u));
            for(float side:{135.f,207.f,271.f,344.f}){
                water=max(water,smooth(14,6,fabsf(d-side))*smooth(edge+15,edge-7,fabsf(u)));
            }
            h=mix(h,-4.8f+.31f*q,water);
            h=mix(h,-4.f,smooth(30,15,dist(p,at(Jiang,106,5))));
        }
        float ridgeWeight=0,ridgeHeight=0;
        if(x>18&&x<1180&&z< -35&&z> -1170){
            float falloff=smooth(32,141,x)*smooth(-49,-155,z);
            float d2=2.e5f,level=0;
            for(size_t i=1;i<route.size();i+=4){
                V t=route[i-1],v=route[i+3]-t;
                V u=p-t;
                float f=sat(u.xz().dot(v.xz())/sq(v.xz().len()));
                V delta=u-v*f;
                float g2=sq(delta.x)+sq(delta.z);
                if(g2<d2){d2=g2;level=t.y+v.y*f;}
            }
            float dt=sqrtf(d2);
            float crest=level-.847f*dt+(q*11+6*n+high*8)*smooth(3,33,dt);
            float shoulder=level-min(54.f,dt*.69f)+q*9+n*14;
            h=mix(h,min(h,shoulder),smooth(162,22,dt)*falloff);
            h=mix(h,max(h,crest),smooth(143,61,dt)*falloff);
            h=mix(h,level-.18f*dt,smooth(19,5,dt));
            // Reserve the stone footing before the wind field and distant
            // foothills are blended. Keep the leeward bank irregular.
            float farWall=smooth(722,1261,r);
            float rugged=smooth(7,39,dt)*(14*q+7*n+8*high+4*sinf(x*.112f+z*.124f+q*6));
            ridgeWeight=smooth(88+farWall*86,15+50*farWall,dt)*falloff;
            ridgeHeight=level-dt*mix(.173f,.736f,smooth(5,33,dt))+rugged;
            ridgeHeight=max(ridgeHeight,level-.936f*dt);
        }
        // Continuous Li channel. A sloping terrace separates the fast water and the
        // limestone faces, with room at each bend for moorings, willows and fields.
        if(x< -21&&z> -125){
            V f=dir(Guilin);
            float d=p.dot(f),s=p.dot(f.right());
            float off=fabsf(s-liRiver(d)+n*9.4f+q*3.6f);
            float half=29.31f+12.7f*smooth(710,296,d)+6.35f*sinf(.037f*d)+4.12f*n;
            float field=3.2f+n*4.31f+q*2.68f+smooth(half+7,half+53,off)*15;
            float h0=mix(-7.3f+n*2,field,smooth(half-4,half+13,off));
            float fwd=smooth(56,94,d)*smooth(1384,816,d);
            float toe=smooth(half+49,half+13,off);
            float river=smooth(half+17,half-2,off);
            h=mix(h,mix(min(h,field),h0,river),fwd*toe);
            if(d<209&&d>78)h=mix(h,h0,smooth(76,119,d)*smooth(215,184,d)*smooth(half+35,half+14,off));
        }
        if(z>70&&z<808){
            V f=dir(Xizang);float a=f.dot(p),s=f.right().dot(p);
            float c=sqrtf(sq((a-269)*1.15f)+sq((s+77)*.77f));
            float roof=22.3f-.72f*max(0.f,c-24)+(9*q+12*n+9*high)*smooth(20,46,c);
            float toe=8.1f+15*q+9*n-.29f*max(0.f,c-37);
            float island=max(roof,toe);
            h=mix(h,max(h,island),smooth(109,72,c));
            // Glacial stream running behind the monastery to the head of the lake.
            float notch=smooth(397,491,a)*smooth(764,531,a)*smooth(137,81,fabsf(s-41-n*65));
            h=mix(h,min(h,2+q*14+n*12),notch);
        }
        float meadow=0,wind=0;
        if(x>54&&z> -153){
            V f=dir(Pasture);
            float d=p.dot(f),s=p.dot(f.right()),u=s-brook(d);
            float w=39+d*.276f;
            meadow=smooth(75,159,d)*smooth(763,445,d)*smooth(w+36,w-25,fabsf(s)+n*31+q*10);
            float wave=sinf(d*.032f+s*.0174f)+.59f*sinf(s*.052f+d*.01f)+.38f*sinf(d*.061f-s*.032f);
            float land=13.3f+wave*4.9f+6.72f*n+q*1.87f+max(0.f,d-103)*.080f;
            land+=smooth(272,496,d)*(11+12.7f*wave+23*n);
            float running=smooth(66,128,d)*smooth(494,298,d);
            float gentle=smooth(94,23,fabsf(u)+n*13);
            land=mix(land,6.63f+3.48f*wave+max(0.f,d-162)*.038f+q*1.34f,gentle*.785f);
            float limit=fabsf(u)+n*6.4f+q*5+high*7-3.66f;
            float hollow=smooth(46,4,limit);
            float stream=mix(-4.9f,land,1-hollow);
            float terrace=smooth(3.5f,.18f,fabsf(stream-.56f));
            stream+=terrace*(.37f*fb(.111f*x,.087f*z,4)+.55f*q);
            float bed=mix(land,stream,running);
            h=mix(h,bed,meadow);
            float cut=smooth(419,335,d)*smooth(77,121,d)*smooth(36,4,fabsf(u)+q*2.6f);
            h=mix(h,min(h,stream),cut);
            h=melt::cut(h,d,s,q);
        }
        if(x>75){
            V f=dir(Oasis);
            float d=p.dot(f),s=p.dot(f.right()),pond=crescent(d,s);
            float width=55+d*.241f;
            wind=smooth(96,204,d)*smooth(width+48,width-49,fabsf(s)+n*48+q*17)*smooth(1620,917,d);
            float reserve=smooth(.942f,.079f,pond);
            float bands=.836f*s+.578f*d+33*sinf(.017f*d+.011f*s)+21*sinf(.008f*d-.027f*s)+26*coarse;
            float axis=d-.45f*s+44*sinf(.013f*s-.011f*d)+n*27+q*2;
            float accum=barkhan(bands/103.f+.124f);
            float shoulder=barkhan(axis/165.f+.627f);
            float extent=smooth(133,414,d);
            float ridge=(39+9*sinf(.031f*d)+17*coarse)*accum;
            float massif=(54+38*n)*shoulder;
            float sum=max(ridge,massif)+.043f*min(ridge,massif);
            float fine=barkhan((bands+d*.721f+q*5)/67.f);
            float sand=4.1f+.365f*q+(.25f+extent*.75f)*sum+4*extent*fine;
            sand+=max(0.f,d-311)*.123f+smooth(406,1020,d)*(47*n+24*coarse);
            float basin=smooth(11,66,fabsf(z+213-x*.49f));
            sand=min(sand,8+x*(.128f+.351f*basin));
            float dune=mix(sand,min(sand,7.f+.07f*fabsf(s)+n*7),smooth(220,126,d));
            // Front ripples on the drier southern shore.
            float ripples=(.56f+.44f*sinf(d*.071f+s*.023f))*barkhan((s+.69f*d+15*sinf(.031f*d+s*.017f))/63);
            dune+=ripples*smooth(210,159,d)*5.2f;
            // Measured wind-sculpted crests, blended into both adjacent watersheds.
            float fan=smooth(279,351,d)*smooth(1030,782,d)*smooth(.512f,.332f,fabsf(s)/max(d,1.f));
            wind=max(wind,fan);
            if(fan>0)dune=mix(dune,duneHeight(d,s),fan);
            float opening=hypotf(s-106,(d-379)*.85f);
            float desert=wind*smooth(9,66,opening);
            h=mix(h,dune,desert);
            float shore=std::clamp(pond*22.f,-6.f,9.f)+q*.76f+n*.69f;
            h=mix(h,shore,reserve);
            float rim=smooth(1.11f,.31f,pond);
            h=mix(h,max(h,min(6.41f,pond*24.1f)+q*.35f),rim);
            float temple=smooth(48,32,fabsf(s+6))*smooth(32,14,fabsf(d-286));
            h=mix(h,7.981f+.55f*q,temple);
            float steps=smooth(12,4.75f,fabsf(s+1))*smooth(245,252,d)*smooth(274,268,d);
            h=mix(h,min(h,7.811f-(271-d)*.42f),steps);
            float fore=smooth(209,179,d)*smooth(112,151,d)*smooth(98,58,fabsf(s));
            h=mix(h,min(h,3.63f+1.24f*ripples+q),fore);
            float lee=smooth(295,328,d)*smooth(446,389,d)*smooth(141,77,fabsf(s));
            h=mix(h,min(h,10.14f+max(0.f,d-308)*.526f+q*1.93f+n*3.2f),lee*.517f);
            wind=max(wind,reserve);
            // A fan of wind-scoured gravel and alluvium between the steppe
            // and the singing sands. Preserve the water at the western tip.
            float cut=smooth(308,390,x)*smooth(722,524,x)*smooth(84,19,fabsf(z+n*62+q*25));
            float terrace=19.f+.104f*(x-312.f)+21*n+17*coarse+35*high+q*3.6f;
            h=mix(h,max(h,terrace),cut*(1-reserve));
            h+=.67f*meadow*q+.41f*meadow*fb(x*.074f,z*.057f,3);
        }
        // Level the far-bank river walk and the low approach to the town bridge.
        if(x>53&&x<186&&z< -71&&z> -370){
            float offset=x-riverbank(z);
            float bank=smooth(-7,2,offset)*smooth(53,26,offset)*smooth(-82,-135,z)*smooth(-362,-304,z);
            float level=3.82f+.049f*max(0.f,offset-7)+.37f*q+.54f*n;
            h=mix(h,level,bank);
            // The far quay front is 2.62 metres east of the nominal bank.
            // Leave the riverbed submerged until *behind* its masonry face;
            // the cut also clears the floating stages and both fishing boats.
            float berths=smooth(-311,-293,z)*smooth(-128,-161,z)
                        *smooth(-19,-13,offset)*smooth(7.9f,4.2f,offset);
            float invert=-3.72f+.23f*n+.16f*q+7.48f*smooth(2.87f,6.07f,offset);
            h=mix(h,min(h,invert),berths);
            wind*=1-bank;
            if(z< -298)h=mix(h,min(h,4.62f+.29f*n),smooth(21,6,fabsf(z+335))*smooth(106,96,x));
        }
        // A wooded spur stands behind the settlement and overlaps the watchtowers
        // when seen from below. It tapers away before the setting sun's light path.
        if(x>80&&x<209&&z< -175&&z> -498){
            float d=-z;
            float ridge=146+4*sinf((d-247)*.059f)+3*sinf((d-231)*.109f)-10*smooth(314,399,d)+3*n;
            float crest=20+32*smooth(208,257,d)+43*smooth(252,324,d)+6*smooth(342,381,d)+22*smooth(390,452,d);
            crest*=smooth(193,242,d)*smooth(492,419,d);
            // Lower the saddle behind the town, leaving the bluff at the
            // bridge intact. A wall rampart climbs the next ridge, beyond a
            // band of lower trees that remains in front from street level.
            float saddle=smooth(236,288,d)*smooth(416,355,d)*smooth(113,142,x);
            crest*=1-.449f*saddle;
            float ledge=mix(riverbank(z)+14.4f,83.f,smooth(311,376,d));
            float erosion=fb(x*.051f+12,z*.078f,4);
            float toe=smooth(ledge,ridge,x+(q*7+high*6+erosion*6.5f)*smooth(9,29,x-ledge));
            toe=powf(toe,.879f);
            float roll=toe*smooth(ridge+49,ridge+2,x);
            // A nearer, skewed spur shields the saddle along the length
            // of the market street. From above it falls to the right.
            float bend=132.67f+3.62f*sinf(d*.031f+.5f)-smooth(296,337,d)*10.35f;
            float soft=smooth(230,291,d)*smooth(402,346,d);
            float y=soft*(86.5f+6.8f*smooth(319,343,d)*smooth(404,366,d)+3.7f*sinf(d*.071f)+q*5.1f+high*6.2f+5.6f*erosion);
            // A shallow saddle in the foreground shoulder lets the path
            // descend between the two watchtowers above the tree line.
            y-=11.91f*expf(-sq((d-291.87f)/19.87f)-sq((x-134.13f)/16.072f));
            float foot=min(ledge-1.42f,bend-16.8f);
            float t=sat((x-foot+2.25f*erosion)/(bend-foot));
            float sec=(.64f*t+.36f*t*t*(3-2*t))*smooth(bend+26,bend+.56f,x);
            float mouth=smooth(22,8,fabsf(d-335));
            sec*=1-mouth*smooth(116,101.4f,x);
            // A zero-weight spur must leave the submerged berth intact.
            if(sec>0&&y>0)h=max(h,sec*y);
            if(roll>0&&crest>0){
                float land=(crest+q*12+n*7+23*high+8*erosion)*roll;
                land*=smooth(98,115,x)+smooth(13,26,fabsf(d-335))*(1-smooth(98,115,x));
                h=max(h,land);
            }
            // Keep the red bridge and the first length of road visible all
            // the way to the stone arch. The shoulder covers the rear wall.
            if(mouth>0)h=mix(h,min(h,4.33f+.15f*n),mouth*smooth(109,103.51f,x));
        }
        // A low headland between the near river and the caravan trail. The
        // walker first sees its canopy from the landing, then over its crown.
        if(x>34&&x<154&&z< -33&&z> -153){
            float track=z+80-.172f*(x-75)+3.7f*sinf(x*.093f)+q*5.44f;
            float a=gauss((x-73)/22.3f)*gauss(track/25.3f);
            float b=gauss((x-111)/26.1f)*gauss((track+12.5f)/21.2f);
            float lip=gauss((x-76)/22.f)*gauss((track-13.f)/11.f);
            float ridge=17.1f*a+10.7f*b+10.1f*lip+4.2f*q+4.73f*n+5.68f*high-3.93f;
            float u=smooth(35,60,x)*smooth(151,122,x)*smooth(-148,-118,z)*smooth(-33,-56,z);
            h=mix(h,max(h,ridge),u);
            wind*=1-u;
        }
        // Lower the old distant procedural forms into foothills. Keep planted
        // terraces, the rampart, fishing clearings and every traversable point.
        // The independent continuous DEM surfaces emerge from behind these.
        {
            float alpine=smooth(45,26,fabsf(da(a,19+n*5)));
            float grass=smooth(32,17,fabsf(da(a,67+n*4)));
            float south=smooth(52,27,fabsf(da(a,-71+n*6)));
            float gorge=smooth(37,18,fabsf(da(a,Forest)));
            float aeolian=smooth(31,18,fabsf(da(a,Oasis)));
            float ridge=smooth(35,19,fabsf(da(a,Wall)));
            float limit=min(h,117+42*n+66*high+.036f*(r-995));
            h=mix(h,limit,alpine*smooth(540,1028,r));
            h=mix(h,min(h,102+59*n+68*high+.034f*(r-720)),grass*smooth(476,935,r));
            h=mix(h,min(h,130+69*n+.02f*(r-630)),gorge*smooth(744,1450,r));
            h=mix(h,min(h,86+48*n+.038f*(r-447)),south*smooth(377,751,r));
            h=mix(h,min(h,96+37*n+.040f*(r-697)),aeolian*smooth(613,1270,r));
            h=mix(h,min(h,227+112*n+.022f*(r-1375)),ridge*smooth(1440,2045,r));
        }
        if(ridgeWeight>0){
            h=mix(h,max(h,ridgeHeight),ridgeWeight);
            wind*=1-.67f*ridgeWeight;
        }
        // Let the built-up plain widen beyond the two embankments. Retain
        // the headland in front, and keep the fortress ridge untouched.
        if(z< -412){
            V axis=dir(City);
            float depth=p.dot(axis);
            float distance=fabsf(da(a,City)+1.73f*n+q*.81f);
            float fan=smooth(28.3f,16.21f,distance)*smooth(726,932,depth)*(1-ridgeWeight);
            float delta=max(0.f,depth-1873.f);
            float terraces=8.14f+q*2.13f+n*4.37f+high*6.1f+delta*(.043f+n*.04f+.074f*high);
            h=mix(h,min(h,terraces),fan);
            float central=smooth(31,16,fabsf(da(a,-122.f)+2*n+q));
            float low=37+n*27+high*26+.012f*max(0.f,r-824);
            h=mix(h,min(h,low),central*smooth(829,1418,r));
            float fade=smooth(47,21,distance)*smooth(1923,3701,r)*(1-ridgeWeight);
            h=mix(h,min(h,64+n*72+high*88+.013f*(r-2719)),fade);
        }
        // Autumn forest runs down to the plain. Leave the river, foundations
        // on the fortress ridge and the low tunnel approach at the original height.
        float spur=shoulder(p)*(1-smooth(.0f,.38f,ridgeWeight))*smooth(8,36,h);
        if(spur>0){
            V field=fall(p);
            h=mix(h,field.x+3.6f*q,.81f*spur);
        }
        // Middle distance behind the canal town. Preserve the original
        // islands and waterline while replacing the conical shoulder with
        // surveyed folds. A wider fade at the inlet avoids a dam face.
        if(x< -296&&z<107&&z> -1054){
            V axis=dir(-116);
            float d=p.dot(axis),u=p.dot(axis.right());
            float edge=smooth(-414,-236,u+n*27)*smooth(303,127,u+23*coarse);
            float amount=edge*smooth(510,648,d+31*n)*smooth(1368,1066,d+38*coarse);
            if(amount>0){
                float folds=sampleField(longjing,d-400,u);
                float retain=smooth(-4.81f,8,h);
                float patch=smooth(862,963,d);
                h=mix(h,folds+q*.97f+n*2.3f,amount*mix(retain,1.f,patch));
            }
        }
        // Recut only the innermost basin. The long axis of the cropped
        // glacial lake meets the original outflow behind the monastery.
        if(z>385&&z<613&&x>53&&x<393){
            float weight=smooth(53,139,x)*smooth(393,318,x)*smooth(385,447,z)*smooth(613,550,z);
            float delta=sampleField(ranwu,2*(z-221),2*(x-224));
            float ledge=.137f+.136f*smooth(5,27,delta)+.151f*smooth(43,88,delta);
            float cut=delta>0?delta*ledge:max(-11.f,delta*.266f);
            cut+=(6.78f*n+4.5f*q+3.3f*high)*smooth(3,27,fabsf(delta));
            cut+=.974f*fb(.107f*x,.118f*z,4);
            float bank=1-smooth(24,66,delta);
            h=mix(h,mix(max(h,cut),cut,bank),weight);
        }
        // Align measured folds behind Ranwu with the same axes as the
        // Sentinel shoreline. Preserve the original water, paths and pastures.
        if(x>-128&&x<896&&z>346&&z<1312){
            float autumn=smooth(548,677,x);
            float weight=smooth(-128,74,x)*smooth(896,645,x)*smooth(1312,975,z);
            float ridge=sampleField(benches,z-288,x-384);
            float north=mix(506.f+29.f*gauss((x-401)/93.f),362.f,autumn);
            weight*=smooth(north,north+106,z)*smooth(55,39,fabsf(da(a,19)));
            h=mix(h,ridge+1.04f*q+.825f*n,weight);
        }
        // Foot of the summit crag. A steep rock anchors the open deck.
        float base=54-1.06f*r+q*14+n*11+high*9;
        float spine=32+q*7+n*15-r*.43f;
        spine-=14*gauss((x+9)/19.f);
        h=max(h,max(base,spine)-(72.f-Summit)*smooth(69,14,r));
        if(r<130)h=min(h,61.f+smooth(35,130,r)*100);
        V col=mix(rgb(0x496046),rgb(0x7c9656),sat(.55f+n*.94f+q*.54f));
        col=mix(col,rgb(0x3e6650),sat(.63f*gl+.7f*fj+.39f*jn));
        col=mix(col,mix(rgb(0x525247),rgb(0x83836a),sat(.37f+n)),sn);
        col=mix(col,mix(rgb(0x739547),rgb(0xc5be63),sat(.42f+coarse*1.1f+n*1.45f+q*.12f)),xm);
        col=mix(col,mix(rgb(0x9c593b),rgb(0x7a7539),sat(.46f+n*1.5f)),gw);
        col=mix(col,mix(rgb(0xd08a54),rgb(0xffcf86),sat(.47f+coarse+n*.55f)),du);
        float dry=du;
        if(x>0){float d=p.dot(dir(Oasis));float s=p.dot(dir(Oasis).right());dry=max(dry,smooth(99,48,fabsf(s))*smooth(136,212,d)*smooth(430,339,d));col=mix(col,rgb(0xedb261),dry*.39f);}
        if(z<-135&&x<riverbank(z)+32&&x>-65)dry*=smooth(170,135,-z);
        V clover=mix(rgb(0x45663b),rgb(0xb5b94e),sat(.46f+1.48f*n+.82f*coarse+q*.44f));
        col=mix(col,clover,meadow*.91f);
        dry*=1-meadow;
        dry=max(dry,wind);
        dry*=1-.477f*ridgeWeight;
        float aridity=fb(61+x*.032f,z*.026f,4);
        dry=sat(dry+dry*(1-dry)*(1.84f*aridity+.61f*q-.27f));
        float gab=4*dry*(1-dry);
        V reg=mix(rgb(0x91713c),rgb(0xd3af60),sat(.54f+1.24f*q+aridity));
        col=mix(col,reg,.81f*gab);
        col=mix(col,mix(rgb(0xbf743d),rgb(0xffc279),sat(.58f+n*.69f+coarse*.21f)),dry*dry*.926f);
        if(x>31&&z< -42){
            float cover=smooth(54,101,-z)*smooth(183,137,x+n*14+q*8)*smooth(398,290,-z);
            dry*=1-cover;
            col=mix(col,mix(rgb(0x807038),rgb(0x607347),sat(.5f+n*1.2f+q)),cover);
        }
        return {h,col*(1+.13f*q+.075f*n),dry};
    }
    static float sinF(float x,float z){
        return .51f*sinf(z*.031f+x*.014f)+.21f*sinf(.067f*z-.004f*x+.9f)+.35f*sinf(.029f*x+z*.009f);
    }
    static float hiCrags(float x,float z,float r,float n){
        return smooth(100,390,r)*(7+36*n+28*peakNoise(x*.021f,z*.021f));
    }
    template<typename F> static void rows(F fn){
        std::atomic<int> row=0;vector<std::thread> jobs;
        unsigned threads=std::clamp(std::thread::hardware_concurrency(),2u,8u);
        for(unsigned k=0;k<threads;k++) jobs.emplace_back([&](){for(int j;(j=row.fetch_add(1))<N;)fn(j);});
        for(auto& t:jobs)t.join();
    }
    template<typename Loose> void generate(Loose& fan){
        map.resize(N*N);normals.resize(N*N);occlusion.resize(N*N);
        for(int i=-Half;i<=Half;++i)xx.push_back(coord(i));
        rows([&](int j){for(int i=0;i<N;++i)map[j*N+i]=eval(xx[i],xx[j]);});
        // Anti-alias distant sand crests on the progressively coarser height grid.
        vector<float> filtered(N*N);
        for(int pass=0;pass<4;pass++){
            rows([&](int j){
                for(int i=0;i<N;i++){
                    int k=j*N+i;
                    float a=map[k].h;
                    float amount=smooth(.48f,.98f,map[k].dry)*smooth(315,571,hypotf(xx[i],xx[j]));
                    if(amount>0){
                        V pos{xx[i],0,xx[j]};
                        float d=pos.dot(dir(Oasis)),s=pos.dot(dir(Oasis).right());
                        amount*=1-.922f*smooth(277,351,d)*smooth(925,751,d)*smooth(.49f,.321f,fabsf(s)/max(d,1.f));
                        float b=0;
                        for(int dx=-1;dx<=1;dx++)for(int dz=-1;dz<=1;dz++)
                            b+=map[ix(i+dx,j+dz)].h*(dx?1.f:2.f)*(dz?1.f:2.f);
                        a=mix(a,b/16,amount);
                    }
                    filtered[k]=a;
                }
            });
            for(int i=0;i<N*N;i++)map[i].h=filtered[i];
        }
        fan.incise(*this);
        // Keep the final terrain mesh below the pavement, including triangles
        // that start just outside it. Both triangles interpolate their heights
        // from the same four corners, so a bound on these corners is sufficient.
        int west=int(index(-11.41f)),east=int(index(3.41f))+1;
        int south=int(index(-296.01f)),north=int(index(-167.99f))+1;
        for(int j=south;j<=north;j++)for(int i=west;i<=east;i++){
            auto& h=map[ix(i,j)].h;
            h=min(h,Harbour-.142f);
        }
        // Protect the traffic lanes as far as the inside wall of the arch.
        for(int j=int(index(-340.2f));j<=int(index(-329.8f))+1;j++)
            for(int i=int(index(86.f));i<=int(index(103.45f))+1;i++)
                map[ix(i,j)].h=min(map[ix(i,j)].h,4.452f);
        // Level each tent footprint and slope the edge back into the original
        // hill before generating normals, contacts or river data.
        for(const V& site:pitches){
            V f=dir(Pasture),pos=f*site.x+f.right()*site.y;
            float floor=height(pos)-.091f;
            if(floor<1.54f)continue;
            int ix=int(index(pos.x)),iz=int(index(pos.z));
            for(int y=iz-11;y<=iz+11;y++)for(int x=ix-11;x<=ix+11;x++){
                float dist=hypotf(xx[x]-pos.x,xx[y]-pos.z);
                auto& h=map[y*N+x].h;
                h=mix(h,floor,smooth(12.76f,5.05f*site.z,dist));
            }
        }
        float gap=1.e6f;
        for(int j=south;j<=north;j++)for(int i=west;i<=east;i++)
            gap=min(gap,Harbour-.0285f-map[ix(i,j)].h);
        printf("Minimum terrain clearance beneath street: %.1f mm\n",gap*1000);
        if(gap<.048f)throw std::runtime_error("Street surface intersects ground");
        rows([&](int j){
            for(int i=0;i<N;++i){
                auto& t=map[j*N+i];
                int l=max(i-1,0),r=min(i+1,N-1),b=max(j-1,0),f=min(j+1,N-1);
                V n=V{(map[ix(l,j)].h-map[ix(r,j)].h)/(xx[r]-xx[l]),1,
                      (map[ix(i,b)].h-map[ix(i,f)].h)/(xx[f]-xx[b])}.unit();
                normals[j*N+i]=n;
                float block=0;
                for(int a=0;a<8;a++){
                    int dx[]={1,1,0,-1,-1,-1,0,1},dz[]={0,1,1,1,0,-1,-1,-1};
                    float highest=0;
                    for(int step:{2,5,11,22,45}){
                        int px=std::clamp(i+dx[a]*step,0,N-1),pz=std::clamp(j+dz[a]*step,0,N-1);
                        V ray{xx[px]-xx[i],map[ix(px,pz)].h-t.h,xx[pz]-xx[j]};
                        highest=max(highest,ray.dot(n)/(ray.len()+.2f));
                    }
                    block+=highest;
                }
                occlusion[j*N+i]=std::clamp(1.f-block*.108f,.36f,1.f);
                float x=xx[i],z=xx[j],a=atan2f(x,z)/Rad;
                float m=fb(x*.014f+5.8f,z*.017f,4),v=noise(x*.15f,z*.15f);
                float rock=smooth(.88f,.53f,n.y+m*.21f+(v-.5f)*.14f);
                float kar=smooth(44,20,fabsf(da(a,Guilin)));
                V stone=mix(rgb(0x66584e),rgb(0xac9b88),sat(m+.43f+.16f*v));
                stone=mix(stone,rgb(0x827c69),kar*.4f);
                float alpine=smooth(54,25,fabsf(da(a,Xizang)));
                stone=mix(stone,mix(rgb(0x394155),rgb(0x9c8780),sat(m+.42f)),alpine);
                float height=t.h;
                float alpineRock=smooth(151,289,height)*alpine;
                float snow=smooth(229,274,height+59*m+21*v+(n.y-.76f)*182)*smooth(76,45,fabsf(da(a,Xizang)));
                float stripe=smooth(.77f,.38f,n.y);
                snow*=1-.80f*stripe*smooth(566,297,height);
                t.color=mix(t.color,stone,sat(rock+alpineRock)*(1-t.dry));
                t.color=mix(t.color,rgb(0xf7f6f2)*(.95f+.05f*v),snow);
                t.color=mix(t.color,mix(rgb(0x877563),rgb(0xc4b18a),v),smooth(2.35f,-.2f,height)*(1-t.dry)*.83f);
                t.color=t.color*(.958f+.091f*v+.044f*m);
            }
        });
    }
    void emit(Mesh& m)const{
        constexpr int Step=31;
        for(int y=0;y<N-1;y+=Step)for(int x=0;x<N-1;x+=Step){
            m.batch(Terrain);u32 o=(u32)m.verts.size();
            int w=min(Step+1,N-x),h=min(Step+1,N-y);
            for(int j=0;j<h;j++)for(int i=0;i<w;i++){
                int k=(j+y)*N+x+i;
                auto &p=map[k];
                V pos{xx[x+i],p.h,xx[j+y]};
                m.vert(pos,normals[k],{p.color,Ground,1,p.dry},pos.xz()*.036f,occlusion[k]);
                if(i&&j){
                    u32 e=o+j*w+i;
                    m.id3(e-w-1,e-1,e-w);m.id3(e-1,e,e-w);
                }
            }
        }
        m.batch();
    }
};
}
