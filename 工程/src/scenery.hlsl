// Rivers Beyond | world coordinates in metres. Infinite reversed-Z for the eye,
// fixed light-space shadow regions. The same surface is viewed in both passes.
cbuffer Frame:register(b0) {
    float4 Eye;             // camera and local time
    float4 Right,Up,Fwd;    // basis, w = tan half FOV for axes
    float4 LastEye,LastRight,LastUp,LastFwd;
    float4 Pixel;           // inv size, size
    float4 Jitter;          // ndc offset plus previous offset
    float4 Sun;             // direction, true altitude of viewer
    float4 Mode;            // mirror, reset history, frame phase, history length
    float4 Shadow0,Shadow1,Shadow2; // origin and half-extents
    float4 AxisU,AxisV;     // light-space basis
    float4 Region;
    float4 Projected[3],RoadWarp[3],EastWarp[3];
};
Texture2D<float4> Image:register(t0);
Texture2D<float> Depth:register(t1);
Texture2D<float4> Reflection:register(t2);
Texture2D<float4> Skymap:register(t3);
Texture2DArray<float4> Surface:register(t4);
Texture2DArray<float4> Plant:register(t5);
Texture2D<float4> Print:register(t6);
Texture3D<float4> Local:register(t7);
Texture2D<float4> Noise:register(t8);
Texture2D<float> Shade0:register(t9);
Texture2D<float> Shade1:register(t10);
Texture2D<float> Shade2:register(t11);
Texture2D<float4> Bloom:register(t12);
Texture2D<float4> AO:register(t13);
Texture2D<float4> Accum:register(t14);
TextureCubeArray<float4> Environment:register(t15);
Texture2D<float4> Road:register(t16);
Texture2D<float> Contact:register(t17);
Texture2D<float> Footprint:register(t18);
Texture2DArray<float4> LeavesTex:register(t22);
Texture2DArray<float4> ForestTex:register(t23);
Texture2DArray<float4> CoachTex:register(t24);
Texture2DArray<float4> Models:register(t29);
Texture2DArray<float4> Fieldwork:register(t30);
Texture2DArray<float4> Woodlands:register(t31);
Texture2DArray<float4> Goods:register(t58);
Texture2DArray<float4> District:register(t36);
SamplerState Wrap:register(s0);
SamplerState Edge:register(s1);
SamplerState Tile:register(s2);
SamplerComparisonState Comparison:register(s3);
static const float PI=3.14159265359, NEAR=.055;
float luma(float3 c){return dot(c,float3(.25,.65,.10));}
float sq(float a){return a*a;}
float peak3(float3 a){return max(a.x,max(a.y,a.z));}
float rand(float2 p){return frac(52.982*frac(dot(p,float2(.06711056,.00583715))));}
float3 screenRay(float2 uv){
    float2 q=uv*float2(2,-2)+float2(-1,1)-Jitter.xy;
    return Fwd.xyz+Right.xyz*(q.x*Right.w)+Up.xyz*(q.y*Up.w);
}
float4 project(float3 rel){
    float z=dot(rel,Fwd.xyz);
    float2 xy=float2(dot(rel,Right.xyz)/Right.w,dot(rel,Up.xyz)/Up.w)+z*Jitter.xy;
    return float4(xy,NEAR,z);
}
float3 lightPos(float3 p){return float3(dot(p,AxisU.xyz),dot(p,AxisV.xyz),.5-dot(p,Sun.xyz)/14000);}
float4 shadowProj(float3 p,float4 reg){
    float3 q=lightPos(p);
    return float4((q.xy-reg.xy)/reg.zw,q.z,1);
}
struct Input {
    float3 p:POSITION;
    float4 n:NORMAL;
    float4 col:COLOR0;
    float2 uv:TEXCOORD0;
    float4 irr:COLOR1;
};
struct ShadowOut {float4 pos:SV_Position;float3 uv:TEXCOORD;};
bool isPlant(uint m){return (m>=20&&m<=25)||(m>=47&&m<=49)||(m>=60&&m<=91)||(m>=100&&m<=115)||(m>=170&&m<=176)||(m>=192&&m<=197);}
float plantSlice(uint m){return m>=60?m:m>46?m-41:m-20;}
ShadowOut shadowVS(Input v){
    ShadowOut a;a.pos=shadowProj(v.p,Region);
    uint mat=(uint)round(v.n.w*255);
    a.uv=float3(v.uv,!isPlant(mat)?500:mat==176?176+round(v.col.a*255):(mat>=192&&mat<=197?mat+108:plantSlice(mat)));return a;
}
void clipPS(ShadowOut i){
    float z=round(i.uv.z);
    [branch] if(z>=176&&z<296)clip(Woodlands.SampleLevel(Edge,float3(i.uv.xy,z-176),1.61).a-.241);
    else if(z>=300&&z<306)clip(Fieldwork.SampleLevel(Edge,float3(i.uv.xy,z-274),1).a-.327);
    else if(z>=170 && z<=175)clip(Fieldwork.SampleLevel(Edge,float3(i.uv.xy,z-150),1).a-.39);
    else if(z>115)return;
    else if(z>=100)clip(LeavesTex.SampleLevel(Edge,float3(i.uv.xy,z-100),1).w-.41);
    else if(z>=60)clip(ForestTex.SampleLevel(Edge,float3(i.uv.xy,z-60),1.85).w-.42);
    else clip(Plant.SampleLevel(Edge,i.uv,1).w-.55);
}
struct Sp {float4 pos:SV_Position;float2 uv:TEXCOORD0;};
Sp fullVS(uint id:SV_VertexID){
    Sp s;s.uv=float2((id<<1)&2,id&2);
    s.pos=float4(s.uv*float2(2,-2)+float2(-1,1),0,1);return s;
}
struct Pix {
    float4 pos:SV_Position;
    float3 p:TEXCOORD0;
    float4 n:TEXCOORD1;
    float3 transfer:TEXCOORD4;
    float2 uv:TEXCOORD2;
    float4 col:COLOR0;
    nointerpolation uint mat:TEXCOORD3;
    float cut:SV_ClipDistance0;
};
// Immutable geometry bypasses all wind, rigging, flock, traffic and buoyancy code.
Pix fixedVS(Input v){
    Pix q;
    q.mat=(uint)round(v.n.w*255);
    q.transfer=v.irr.b>0?float3(v.irr.rg*v.irr.rg,saturate((v.irr.b*255-1)/254)):float3(0,0,1);
    q.pos=project(v.p-Eye.xyz);
    q.cut=Mode.x>3.5?v.p.x+11.797:Mode.x>2.5?v.p.y-4.267:(Mode.x>0?v.p.y+.055:1);
    q.p=v.p;q.n=float4(v.n.xyz*2-1,v.irr.w);q.uv=v.uv;q.col=v.col;return q;
}
// Mirror the fixed lamp and post geometry about the deck's true local tangent.
// The reflected silhouettes are filtered in linear radiance. Empty pixels keep
// zero alpha so the wood can still reflect the full evening sky.
Texture2D<float4> Handrails:register(t45);
float2 gradeSegment(float z,float a,float b){
    float k=clamp(z-a,0,b-a),span=b-a,d=min(k,span-k);
    float value=k<5?.1*k*k:(span-k<5?(span-5)-.1*sq(span-k):k-2.5);
    return float2(value,saturate(d*.2))/(span-5);
}
struct Glaze {
    float4 pos:SV_Position;
    float4 col:COLOR0;
    float expose:SV_ClipDistance0;
};
Glaze railVS(Input v){
    Glaze o;
    float2 rail=53.25*(.49*gradeSegment(v.p.z,-168,-95)+.51*gradeSegment(v.p.z,-84,-2.4883));
    float above=v.p.y-4.25-rail.x;
    float3 virtualPoint=v.p-float3(0,1,-rail.y)*(2*above/(1+rail.y*rail.y));
    o.pos=project(virtualPoint-Eye.xyz);
    o.expose=above-.038;
    float3 n=v.n.xyz*2-1;
    uint id=uint(round(v.n.w*255));
    float3 lamp=v.col.rgb*v.col.rgb;
    float f=smoothstep(38,24,abs(v.p.z-Eye.z));
    float3 gloss=lamp*(float3(.19,.167,.181)+saturate(dot(n,Sun.xyz))*float3(.52,.23,.13));
    if(id==219||id==15||id==40)gloss=lamp*(id==219?4.9:2.3);
    o.col=float4(gloss*f,f);
    return o;
}
float4 railPS(Glaze i):SV_Target{return i.col;}
#include "thermal.hlsli"
#include "flight.hlsli"
Pix deformGeometry(Input v,float t,bool moving){
    Pix q;
    uint mat=(uint)round(v.n.w*255);
    q.mat=mat;
    float3 p=v.p,n=v.n.xyz*2-1;
    if(!moving&&isPlant(mat)){
        float breeze=sin(dot(p.xz,float2(.27,.49))+t*1.46)+.36*sin(p.z*1.47+p.x+t*2.53);
        float phase=sin(p.x*.34+t*1.12);
        float k=(mat==21||mat>46?.11:(mat>22?.038:.049))*(1-saturate(v.uv.y))*breeze;
        if(mat>=100)k=.062*v.col.w*v.col.w*breeze+.018*sin(p.z*6+p.y*4+t*3.67)*v.col.w;
        if(mat>=170){
            float gust=.55+.45*sin(dot(p.xz,float2(-.174,.413))+t*2.61);
            k*=mat==170?.43:(mat==175?1.87:.66);
            k*=.47+.87*gust;
            if(mat==176)k=.079*(1-saturate(v.uv.y))*breeze;
        }
        p.xz+=float2(k,k*.39+.27*k*phase);
    }
    if(!moving&&mat==253){
        // A gentle shift of weight, anchored at both shoes. Cloth and the
        // parasol move together. The market stall remains perfectly rigid.
        uint code=uint(round(v.col.w*255));
        uint choice=code/32;
        float lift=(code%32)*(1./31);
        float phase=float(choice)*2.71;
        float w=.035*sin(.86*t+phase)+.019*sin(.473*t+phase*2.73);
        float k=choice>=3?0:smoothstep(.096,.91,lift);
        p.xz+=float2(w*.674,-w)*k;
        p.y+=.006*sin(1.679*t+phase)*k;
    }
    [branch] if(moving&&mat>=206&&mat<=210){
        float lane=round(v.irr.g*255);
        bool arch=lane<2.5;
        float sense=(lane==1||lane==3)?1:-1;
        float2 axis=arch?float2(1,0):float2(-.92050485,.39073113);
        float2 center=arch?float2(43,-335):(axis*88+float2(-.39073113,-.92050485)*344);
        float span=arch?53:59;
        float top=arch?5.4:4.86;
        float interval=arch?231.3:275;
        float speed=arch?(sense>0?7.814:8.611):(sense>0?10.411:9.643);
        float distance=frac(v.irr.r+t*sense*speed/interval)*interval-(arch?171:177);
        // Evaluate the cross-section analytically, including the access ramps.
        float x=dot(p.xz-center,axis)+distance;
        float u=x/span;
        float y=top*max(0,1-u*u);
        if(!arch)y+=min(0,x+59)*.037603+max(0,x-59)*.00875;
        float pitch=abs(u)<1?-2*u*top/span:0;
        p.xz+=axis*distance;
        p.y+=y;
        n.y+=pitch*dot(n.xz,axis);n.xz-=axis*pitch*n.y;n=normalize(n);
        v.irr.rgb=0;
    }
    bool lit=v.irr.b>0&&mat!=39;
    q.transfer=lit?float3(v.irr.rg*v.irr.rg,saturate((v.irr.b*255-1)/254)):float3(0,0,1);
    if(!moving&&!lit&&v.irr.r>0){
        float phase=v.irr.r*6.283;
        float heave=v.irr.g>0?v.irr.g:1;
        p.y+=heave*(.068*sin(t*1.18+phase)+.031*sin(phase*2.3+t*1.83));
        p.x+=.081*sin(t*.76+phase);
        if(mat==38){
            // Wind pressure bows only the fabric between battens. The luff,
            // leech and each integer-height boundary stay attached to the rig.
            float2 st=v.uv;
            float gust=t*2.28+phase+st.y*.926-st.x*1.15;
            float ripple=sin(gust)+.34*sin(t*3.86+st.x*13.24-st.y*1.76);
            float knot=4*st.x*(1-st.x)*abs(sin(3.141593*st.y));
            p+=n*(.046*ripple*knot);
            n.y+=.089*knot*cos(gust);
            n=normalize(n);
        }
    }
    if(!moving&&mat>=132&&mat<=137&&mat!=136){
        float2 rig=floor(v.uv);
        float seed=rig.x*(6.2831853/127);
        p.y+=.054*(rig.y/127)*sin(t*1.22+seed)*sin(seed+t*.339);
        v.uv=frac(v.uv);
    }
    if(!moving&&mat==43){
        float phase=6.8*v.uv.x-t*3.44+p.z*.38+v.uv.y*.43;
        p.y+=sin(phase)*.211*v.uv.x;
        p.x+=.263*sin(phase*1.17)*v.uv.x;
        p.z+=.56*sin(phase+.311)*v.uv.x;
        n.z+=.24*cos(phase)*v.uv.x;
    }
    [branch] if(moving&&mat==149)glide(p,n,t);
    [branch] if(moving&&mat==39){gullFlight(v,t,p,n);v.uv/=v.irr.g*2;v.col.w=v.irr.r;v.irr.w=1;}
    [branch] if(moving&&mat==50){
        float phase=6.283185*v.col.w;
        float life=frac(t*(.052+.011*sin(phase*2))+v.col.w);
        float size=smoothstep(.03,.14,life)*smoothstep(.898,.72,life);
        float tilt=t*3.94+phase+.94*sin(t*1.7+phase);
        float2 pos=p.xz-v.uv;
        float2 angle=float2(cos(tilt),sin(tilt));
        float2 v1=v.uv*size;
        p.xz=pos+angle*v1.x+float2(-angle.y,angle.x)*v1.y*cos(tilt*.53);
        p.xz+=float2(-life*2.93+.55*sin(t*1.82+phase),.66*cos(t*.956+phase)+life*1.14);
        p.y+=4.41*(1-life)+.16*cos(t*1.22+phase)+v1.y*sin(tilt*.53);
    }
    if(!moving&&mat==42){
        p+=Right.xyz*v.uv.x+Up.xyz*v.uv.y;
        p+=normalize(Eye.xyz-p)*abs(v.uv.x)*.31;
    }
    q.pos=project(p-Eye.xyz);
    q.cut=Mode.x>3.5?p.x+11.797:Mode.x>2.5?p.y-4.267:(Mode.x>0?p.y+.055:1);
    q.p=p;q.n=float4(n,v.irr.w);q.uv=v.uv;q.col=v.col;return q;
}
Pix worldVS(Input v){return deformGeometry(v,Eye.w,false);}
Pix actorVS(Input v){return deformGeometry(v,Eye.w,true);}
struct InFlight {
    Pix now;
    float3 before:TEXCOORD5;
};
InFlight movingVS(Input v){
    InFlight q;
    q.now=actorVS(v);
    q.before=deformGeometry(v,LastEye.w,true).p;
    return q;
}
float3 horizon(float3 d){
    float sun=saturate(dot(d.xz,Sun.xz));
    float3 base=lerp(float3(.367,.245,.288),float3(.961,.461,.26),sun*sun);
    return base+float3(1.38,.68,.258)*pow(sun,17);
}
float3 sky(float3 d){
    float alt=asin(saturate(d.y))*(2/PI);
    float az=atan2(d.x,d.z)*(.5/PI);
    float t=Eye.w;
    float f=saturate(dot(d,Sun.xyz));
    float2 uv=float2(az+.5-64./360.,1-alt);
    // Cirrus moves slowly overhead. Keep the sun and the cloud centre aligned.
    float drift=sin(.012*t)+.2*sin(.035*t+4.9*d.x-4.21*d.z);
    uv.x+=.009*drift*min(1,alt*3.2);
    uv.y=clamp(uv.y+.0019*sin(.031*t+3*d.z-4*d.x)*alt,.0005,.9995);
    float lod=lerp(5.37,Mode.x>.5?1.24:.26,smoothstep(.029,.128,d.y));
    float3 light=exp2(11*Skymap.SampleLevel(Tile,uv,lod).rgb-6);
    float3 zenith=lerp(float3(.078,.119,.221),float3(.017,.057,.149),smoothstep(.212,.85,alt));
    float3 air=lerp(float3(.214,.124,.194),float3(.395,.223,.191),pow(f,4));
    float3 col=light*lerp(air,zenith,smoothstep(.04,.49,alt));
    float ledge=saturate((light.r-.71*light.b)*1.32);
    col+=float3(.102,.037,.014)*ledge*(1-smoothstep(.27,.64,alt));
    float sd=length(Sun.xyz-d);
    col=lerp(col,horizon(d),smoothstep(.111,-.031,d.y)*.93);
    col+=float3(1.74,.631,.185)*exp(-sd*8.83)+float3(.28,.09,.026)*exp(-sd*2.6);
    col=min(col,float3(4.5,2.7,1.54));
    col+=float3(38,20,9)*smoothstep(.0129,.0109,sd)+float3(3.58,1.41,.416)*exp(-sd*41);
    return col;
}
[earlydepthstencil] float4 skyPS(Sp i):SV_Target{
    return float4(sky(normalize(screenRay(i.uv))),1);
}
float compareShadow(Texture2D<float> tex,float3 q,float2 pixelWidth){
    float2 uv=q.xy;
    float s=tex.SampleCmpLevelZero(Comparison,uv,q.z);
    s+=tex.SampleCmpLevelZero(Comparison,uv+pixelWidth*float2(-.63,.56),q.z);
    s+=tex.SampleCmpLevelZero(Comparison,uv+pixelWidth*float2(.78,.42),q.z);
    s+=tex.SampleCmpLevelZero(Comparison,uv+pixelWidth*float2(.06,-.82),q.z);
    return s*.25;
}
float3 shadowCoord(float3 q,float4 reg){
    return float3((q.xy-reg.xy)/reg.zw*float2(.5,-.5)+.5,q.z);
}
// Gaps in the measured cloud bank. AxisU/AxisV are exactly the basis used
// by the sun shadow maps. An entire light ray sees one optical thickness.
float cloudBreak(float3 p){
    float2 uv=lightPos(p).xy;
    float drift=sin(.012*Eye.w)+.2*sin(.035*Eye.w+2.56);
    uv.x+=28.37*drift;
    uv.y-=58.52+.49*sin(.031*Eye.w-2.25);
    return Skymap.SampleLevel(Edge,.5+uv*float2(1./8192,-1./2048),2).a;
}
float passingShade(float3 p){
    float gap=cloudBreak(p);
    // Keep the pool of light near the bridge and under the street lamps.
    float path=smoothstep(37,166,abs(p.x)+max(p.z,0)+max(-p.z-314,0));
    float exposed=1-smoothstep(243,491,p.y);
    return (gap-.525)*path*exposed;
}
float lighting(float3 p,float3 n){
    float angle=saturate(dot(n,Sun.xyz));
    float slope=sqrt(1-angle*angle);
    float3 q=lightPos(p);
    float3 u=shadowCoord(q,Shadow0);
    float value=1;
    [branch] if(max(abs(u.x-.5),abs(u.y-.5))<.498 && abs(p.x)<78 && p.z< -131){
        u=shadowCoord(lightPos(p+.063*slope*n),Shadow0);
        u.z-=(.027+.069*slope)/14000;
        value=compareShadow(Shade0,u,float2(1./4096,1./2048));
    }else{
        u=shadowCoord(q,Shadow1);
        [branch] if(max(abs(u.x-.5),abs(u.y-.5))<.498 && abs(p.x)<262){
            u=shadowCoord(lightPos(p+.26*slope*n),Shadow1);
            u.z-=(.14+.23*slope)/14000;
            value=compareShadow(Shade1,u,1./2048);
        }else{
            u=shadowCoord(lightPos(p+n*(1.42*slope)),Shadow2);
            if(max(abs(u.x-.5),abs(u.y-.5))<=.499){
                u.z-=(1.32+1.52*slope)/14000;
                value=compareShadow(Shade2,u,1./4096);
            }
        }
    }
    return value;
}
// Directional form of a blocker search and percentage-closer filter.
// Separate distant relief from nearby contacts including the herd. A short
// fence or hoof keeps the original small footprint of compareShadow().
float hillsideShade(float3 p,float3 n,float source,float strength){
    float c=saturate(dot(n,Sun.xyz)),s=sqrt(1-c*c);
    float3 uv=shadowCoord(lightPos(p+n*(.26*s)),Shadow1);
    uv.z-=(.14+.23*s)/14000;
    float2 step0=.5/Shadow1.zw;
    float blocked=0,reach=0;
    [unroll] for(int j=0;j<9;j++){
        float r=sqrt(float(j))*.586;
        float2 offset=float2(cos(2.39996323*j),sin(2.39996323*j))*r;
        int2 at=int2(2048*(uv.xy+offset*step0));
        float diff=(uv.z-Shade1.Load(int3(at,0)))*14000;
        float weight=smoothstep(4.5,18,diff);
        blocked+=weight;
        reach+=min(diff,301)*weight;
    }
    if(blocked<.001)return source;
    float width=clamp(.168*sqrt(reach/blocked),.34,2.36);
    float3 cut=uv;
    cut.z-=5.5/14000;
    float silhouette=compareShadow(Shade1,cut,1./2048);
    float sum=0;
    [unroll] for(int k=0;k<31;k++){
        float r=sqrt((k+.37)/31.);
        float2 offset=float2(cos(2.39996323*k),sin(2.39996323*k))*r;
        sum+=Shade1.SampleCmpLevelZero(Comparison,uv.xy+offset*step0*width,cut.z);
    }
    float local=saturate(source+1-silhouette);
    return lerp(source,local*(sum/31.),strength*smoothstep(.16,2.36,blocked));
}
float3 aerial(float3 c,float3 p,float3 v,float d){
    float orient=saturate(dot(v.xz,float2(-.3907,-.9205)));
    float metropolitan=smoothstep(.82,.98,orient);
    float clarity=smoothstep(147,523,p.y)*smoothstep(-.49,.11,v.x)*smoothstep(0,.29,v.z);
    float haze=exp2(-d*(.000663+.000087*exp2(-d*.006))*(1-.424*metropolitan)*(1-.68*clarity));
    float fogbank=.5+.5*sin(.018*p.x+.021*p.z+Eye.w*.09);
    float low=exp(-abs(p.y-20-10*fogbank)*.022);
    float wetValley=smoothstep(.13,.85,-v.x)*smoothstep(-.56,.05,v.z);
    haze*=1-.147*smoothstep(118,710,d)*low;
    haze*=exp2(-wetValley*d*.000236*(1-smoothstep(1740,3470,d)));
    float focus=saturate(dot(v,Sun.xyz));
    float3 a=lerp(float3(.082,.126,.196),float3(.209,.136,.121),pow(focus,4));
    a=lerp(a,float3(.139,.163,.269),clarity*.52);
    a+=float3(.167,.059,.018)*pow(focus,24);
    // Low, warm aerosol along this path is integrated in lowCloud().
    // Leave the unlit part of the valley under the cooler ambient sky.
    float lower=pow(focus,7)*smoothstep(1,133,p.x)*(1-smoothstep(116,316,p.y))
                *smoothstep(1864,748,d);
    a=lerp(a,float3(.112,.116,.158),lower*.837);
    a*=lerp(1,.59,metropolitan);
    // In silhouette, distant limestone takes on pink skylight, while the
    // lower saddles keep the cool green-blue colour of the water below.
    float3 farKarst=lerp(float3(.157,.28,.354),float3(.329,.211,.294),smoothstep(.094,.307,v.y));
    a=lerp(a,farKarst,wetValley*smoothstep(481,2106,d)*.79);
    // The upper limestone shoulders sit above the denser river layer.
    // Clear air leaves enough colour in the exposed cliffs to separate the
    // ranges. Increasing rose skylight fills only the most distant saddles.
    float upper=wetValley*smoothstep(.044,.209,v.y)*smoothstep(114,339,p.y);
    float rim=smoothstep(1239,2349,d);
    float3 limestone=lerp(float3(.041,.083,.132),float3(.156,.167,.257),rim);
    limestone+=float3(.091,.031,.014)*smoothstep(.198,.305,v.y)*rim;
    a=lerp(a,limestone,.911*upper);
    haze+=.683*upper*haze*(1-haze);
    a=lerp(a,horizon(v),smoothstep(1940,4200,d)*.94);
    c=lerp(a,c,haze);
    // Integrate a second, exponentially stratified layer along the line of
    // sight to the mountains of western Zhejiang. Avoid a hard region boundary.
    float estuary=smoothstep(.824,.977,dot(v.xz,float2(-.8660254,-.5)));
    [branch] if(estuary>0&&d>397){
        float path=smoothstep(397,1567,d);
        float rise=max(.008,(p.y-56)*.00517);
        float depth=(1-exp2(-1.4427*rise))/rise;
        float opacity=1-exp2(-.00138*d*depth);
        float3 mistColor=lerp(float3(.18,.189,.244),float3(.319,.171,.219),smoothstep(.055,.228,v.y));
        c=lerp(c,mistColor,path*opacity*estuary*(.61-.263*upper));
    }
    // Fine particles wash the farther sand ridges in gold and lavender.
    float sandbank=smoothstep(.838,.973,dot(v.xz,float2(.93358,-.358368)));
    float dust=1-exp2(-.00092*max(0,d-478));
    c=lerp(c,float3(.403,.208,.202)+float3(.113,.086,.122)*smoothstep(.021,.18,v.y),sandbank*dust*.742);
    // Near the town the low-lying veil is optically thick at long range.
    // It recedes continuously as the walker clears the river valley.
    float h=smoothstep(52,74,Sun.w);
    float lowEye=smoothstep(5.8,55,Sun.w);
    float bankStart=164+lowEye*58;
    float layer=smoothstep(bankStart,355+lowEye*97,d)*(1-h);
    // A bank of humid air in the saddle behind the riverside apartments.
    // Along this ridge the forward shoulders are much closer to the street
    // than the rest of the ring. Sun.w rises continuously with the observer.
    float shoulder=dot(p.xz,float2(.438371,-.898794));
    float saddle=smoothstep(263,358,shoulder+14*(fogbank-.5))
                *smoothstep(125,177,p.x)*smoothstep(171,242,-p.z)
                *smoothstep(566,423,p.x);
    float shroud=saddle*(1-smoothstep(45,71,Sun.w));
    layer+=shroud*(1-layer)*.989;
    float veil=smoothstep(37,292,d)*(1-h);
    float3 mist=lerp(a,horizon(v),saturate(.75*layer+.13));
    c=lerp(c,mist,veil*.49);
    // Humid bands lie across two distant river bends. Their density depends
    // on world position, low-altitude moisture and path length, never yaw.
    [branch] if(Sun.w<64 && d>83 && p.z>-155){
        float bank=smoothstep(-155,-59,p.z+15*fogbank);
        float farSide=smoothstep(68,152,abs(p.x)+fogbank*11);
        float reach=smoothstep(83,176,d)*bank*farSide*(1-smoothstep(39,64,Sun.w));
        float3 damp=lerp(a,horizon(v),.49+.16*fogbank);
        c=lerp(c,damp,reach*(.589+.179*fogbank));
    }
    [branch] if(layer>.0001)c=lerp(c,sky(v),layer);
    return c;
}
Texture3D<float4> Vapor:register(t28);
Texture2D<float4> DisplayGlass:register(t60);
float4 glowPS(Pix q):SV_Target{
    float3 v=q.p-Eye.xyz;
    float d=length(v);
    [branch] if(q.mat==239){
        // A few moving metres of hearth smoke. Integrate a tapered volume
        // in world coordinates, with phase travel up the chimney and downwind.
        float3 origin=float3(q.uv.x,round(q.col.w*255)+q.col.g,q.uv.y);
        float3 direction=v/max(d,.01);
        float sum=0;
        float2 wind=float2(-.311,.952);
        [loop] for(int k=-22;k<=22;k++){
            float3 b=q.p-origin+direction*(k*.266);
            float h=b.y;
            float fade=smoothstep(-.091,.217,h)*smoothstep(15.7,3.46,h);
            if(fade<.003)continue;
            float time=Eye.w*.471-dot(origin.xz,float2(.05,.27));
            float2 drift=wind*((.084+.197*smoothstep(.41,4.26,h))*h+.017*h*h);
            drift+=float2(.158,-.052)*h*sin(time-h*.54);
            float3 detail=Vapor.SampleLevel(Tile,(b+origin*.49-float3(.0,time*3.19,time*1.37))*.049,0).yzw;
            float2 axis=b.xz-drift-(detail.xz-.43)*(.154*h+.336);
            float spread=.231+.163*h;
            sum+=exp2(-dot(axis,axis)*2.1/(spread*spread))*.266*fade*(.27+detail.y)/(spread+.18);
        }
        float cover=smoothstep(.08,.65,Sun.w/68)*q.col.x;
        return float4(float3(.162,.134,.137)*sum*cover,0);
    }
    if(q.mat==46){
        float3 r=reflect(normalize(v),float3(1,0,0));
        float2 tc=q.pos.xy*Pixel.xy;
        tc.x=1-tc.x;
        float2 film=float2(q.p.z+220.71,q.p.y-4.35);
        float4 streak=Noise.SampleLevel(Tile,film*float2(.716,.079),clamp(log2(.157*d),0,4));
        float2 warp=(streak.rg-.5)*.0026;
        float3 env=Environment.SampleLevel(Edge,float4(r,5),.61).rgb;
        float near=smoothstep(23,15,d);
        [branch] if(near>.0001){
            float3 mirror=DisplayGlass.SampleLevel(Edge,tc+warp,0).rgb;
            env=lerp(env,mirror,near);
        }
        float edge=abs(frac(film.x/1.52+.5)-.5);
        float a=pow(saturate(1-abs(r.x)),4);
        float reflectance=.147+.649*a;
        float haze=saturate(streak.b*.76+.047+smoothstep(.48,.28,film.y)*.534);
        float tint=.051+.023*haze+.038*smoothstep(.114,.014,edge);
        float3 c=env*reflectance*float3(1.129,1.351,1.455);
        return float4(c+float3(.006,.011,.014)*haze,saturate(reflectance+tint));
    }
    float x=length(q.uv);
    float mask=exp(-5*x)*.29+exp(-18*x)*.8;
    return float4(q.col.rgb*mask*q.col.w*smoothstep(150,38,d),0);
}

// Resolve a tangent frame from actual UV derivatives, including steep roofs and curved wood.
float3 emboss(float3 n,float3 dx,float3 dy,float2 tx,float2 ty,float2 xy){
    float3 p=cross(dy,n),q=cross(n,dx);
    float3 a=p*tx.x+q*ty.x,b=p*tx.y+q*ty.y;
    float len=rsqrt(max(1e-12,max(dot(a,a),dot(b,b))));
    return normalize(n+(a*xy.x+b*xy.y)*len);
}
#include "ranges.hlsli"
#include "escarpment.hlsli"
#include "pasture.hlsli"
#include "riverbed.hlsli"
#include "courtyard.hlsli"
#include "shanghai.hlsli"
#include "walkway.hlsli"
#include "rapids.hlsli"
#include "apartment.hlsli"
#include "coachwork.hlsli"
#include "waitan.hlsli"
float4 rangePS(Pix i):SV_Target{
    float3 ray=i.p-Eye.xyz;
    float d=length(ray);
    float3 lit=rangeColor(i.mat,i.p,i.uv,ddx(i.uv),ddy(i.uv),d);
    return float4(aerial(lit,i.p,ray/max(d,.01),d),1);
}
// Three shader variants share the same lighting model. Canopy batches include
// intertwined trunks (3), plain paint (0) and surveyed detail (158..162).
static const uint Solid=0,Canopy=1,Soil=2;
float3 asphaltView(float2 at){
    [branch] if(RoadWarp[2].w>.5){
        float3 coord=float3(clamp(at,Pixel.xy,1-Pixel.xy),1);
        float z=max(dot(coord,RoadWarp[2].xyz),.25);
        at=float2(dot(coord,RoadWarp[0].xyz),dot(coord,RoadWarp[1].xyz))/z;
    }
    return Road.SampleLevel(Edge,at,0).rgb;
}
#include "checkout.hlsli"
#include "treeline.hlsli"
float4 material(Pix i,bool mirror,uint group,bool coverage=false){
    uint m=group==Soil?26:i.mat;
    float3 p=i.p,ray=p-Eye.xyz;
    float d=length(ray);
    float3 v=ray/max(d,.001);
    float3 n=normalize(i.n.xyz);
    float occ=i.n.w;
    float2 uv=i.uv;
    float4 color=i.col;
    float3 albedo=color.rgb;
    float wetness=0,shine=.044,rough=.70;
    float3 emission=0;
    float3 dx=ddx(p),dy=ddy(p);
    float2 tx=ddx(uv),ty=ddy(uv);
    [branch] if(group==Solid&&m==253){
        uint id=uint(round(color.a*255))>>5;
        float4 glaze=Models.SampleGrad(Edge,float3(uv,20+id),tx*.64,ty*.64);
        float3 tint=glaze.rgb;
        if(id==0){
            float vermilion=saturate((tint.r-max(tint.g,tint.b))*2.71);
            tint=lerp(tint,tint*float3(1.19,.68,.67),vermilion);
            emission=tint*tint*float3(.227,.138,.099)*vermilion;
        }else if(id==3){
            tint*=.836;
        }
        albedo*=tint;
        rough=clamp(glaze.a,.46,.91);
        shine=.018;
    }
    [branch] if(group==Solid&&m==251){
        uint part=(uint)round(color.a*10);
        float4 scan=Fieldwork.SampleGrad(Edge,float3(uv,38+part),tx*.69,ty*.69);
        albedo*=scan.rgb;
        if(part==0){
            float tunic=smoothstep(.024,.139,scan.b-scan.r)*smoothstep(.07,.22,scan.b);
            albedo*=lerp(float3(1.22,1.163,1.114),float3(.836,.715,.676),tunic);
            emission=albedo*albedo*float3(.291,.181,.103);
            rough=.87;
        }else if(part>1){
            rough=part==2?.517:.837;
            shine=part==2?.091:.017;
            emission=albedo*albedo*float3(.274,.182,.097);
        }else{
            albedo*=float3(1.37,1.15,.996);
            float glint=smoothstep(-.4,.737,dot(n,Sun.xyz));
            emission=albedo*albedo*float3(.996,.398,.161)*(.22+.71*glint);
            rough=.242;
            shine=.437;
        }
    }
    [branch] if(group==Solid&&m==252){
        float detail=round(color.a*10);
        float4 plait=Surface.SampleGrad(Wrap,float3(uv,51+detail),tx*.72,ty*.72);
        float dry=smoothstep(.02,.93,p.y);
        float scale=detail==1?3.1:2.18;
        albedo*=clamp(1+(plait.r-.5)*scale,.47,1.44)*lerp(.773,1,dry);
        float3 tangent=cross(abs(n.y)<.812?float3(0,1,0):float3(0,0,1),n);
        n=normalize(n+.71*(tangent*(plait.g-.5)-cross(n,tangent)*(plait.b-.5)));
        shine=detail==1?.086:.034;
        rough=detail==1?.41:.79;
        float back=saturate(abs(dot(Sun.xyz,n)));
        emission=albedo*albedo*float3(.59,.37,.11)*(detail==2?.199:.059)*(.69+.32*back);
    }
    [branch] if(group==Solid&&m>=240&&m<=249){
        bankside(m,p,v,color,uv,tx,ty,dx,dy,n,albedo,rough,shine,emission);
    }
    [branch] if(group==Solid&&(m==237||m==238)){
        float2 weave=m==238?float2(.497,.168):float2(.817,1.076);
        float4 wool=Surface.SampleGrad(Wrap,float3(uv*weave,42),tx*weave,ty*weave);
        float fold=cos(uv.x*7.51+2.19*wool.r+.733*sin(uv.y*5.38));
        albedo*=clamp(.971+.89*(wool.r-.5)+.05*fold,.651,1.13);
        if(m==238){
            // Two interlocking stepped chevrons woven into the same belt.
            // Filter into an averaged gold thread under minification.
            float2 band=frac(uv);
            float diamond=abs(abs(band.x-.5)*2+abs(band.y-.5)*1.04-.635);
            float rim=abs(abs(band.y-.5)-.425);
            float footprint=max(length(tx),length(ty));
            float stripe=max(smoothstep(.07,.025,rim),smoothstep(.173,.086,diamond));
            float golden=lerp(stripe,.32,smoothstep(.05,.555,footprint));
            albedo=lerp(albedo,float3(.997,.804,.459),golden*.748);
        }else{
            float hem=smoothstep(.74,.0,color.a);
            albedo*=lerp(float3(.98,.993,1.01),float3(.653,.549,.438),hem);
        }
        n=normalize(n+float3(wool.g-.5,.06*fold,wool.b-.5)*.39);
        rough=.89;shine=.031;
        emission+=albedo*albedo*float3(.075,.026,.008);
    }
    [branch] if(group==Solid&&(m==235)){
        float4 blocks=Surface.SampleGrad(Wrap,float3(uv,37),tx,ty);
        float2 sxy=uv*float2(.39,.756);
        float4 stains=Surface.SampleGrad(Wrap,float3(sxy,38),tx*.756,ty*.756);
        float4 layer=Noise.SampleLevel(Tile,p.zy*float2(.063,.241),1.06);
        float waterline=.518+.473*layer.z+.327*(blocks.x-.51)+.181*stains.r;
        float wet=1-smoothstep(waterline-.22,waterline+.33,p.y);
        float runnel=Noise.SampleLevel(Tile,p.zy*float2(.503,.038),1.19).y;
        float moss=smoothstep(1.8,.61,p.y+.497*runnel);
        float age=.84+stains.r*.46-.233*runnel;
        albedo*=lerp(float3(.37,.527,.366),float3(1,1,1),1-moss);
        albedo*=age*(.38+1.25*blocks.r)*(.938+.114*color.a)*(1-.32*wet);
        n=emboss(n,dx,dy,tx,ty,(blocks.gb*2-1)*float2(.83,-.83));
        rough=.833-wet*.601;shine=.037+.226*wet;
    }
    [branch] if(group==Solid&&(m>=222&&m<=227)){
        float4 map=District.SampleGrad(Wrap,float3(uv,round(color.a*255)),tx*.824,ty*.824);
        albedo*=map.rgb;
        rough=m==222?.438:.63;
        shine=m==222?.105:.065;
        if(m==224){
            float t=smoothstep(.219,.764,albedo.r);
            emission=albedo*albedo*float3(2.21,1.03,.581)*t;
        }else if(m==225||m==226){
            float v0=.948+.022*sin(5.6*p.y+.87*Eye.w);
            emission=float3(2.88,1.463,.613)*v0;
            albedo*=.26;
        }else if(m==227){rough=.21;shine=.36;emission=albedo*albedo*.146;}
    }
    [branch] if(group==Solid&&(m>=213&&m<=221)){
        walkwaySurface(m,p,color,uv,dx,dy,tx,ty,albedo,n,rough,shine,emission);
    }
    [branch] if(group==Solid&&(m>=206&&m<=210)){
        if(m==206){rough=.23;shine=.226;}
        if(m==207){rough=.18;shine=.208;albedo*=.47;}
        if(m==208){emission=albedo*albedo*6.57;albedo*=.2;}
        if(m==209){rough=.38;shine=.175;albedo*=.671;}
        if(m==210){albedo=Fieldwork.SampleGrad(Wrap,float3(uv,0),tx,ty).rgb*.896;rough=.601;shine=.053;}
    }
    if(group==Solid&&(m==211)){
        float4 coat=Surface.SampleGrad(Wrap,float3(uv,1),tx,ty);
        albedo*=clamp(1.9*coat.r,.69,1.169);
        emission=passingLights(p,Eye.w,color.a>.5)*(.743+.466*coat.r);
        rough=.408;shine=.117;
    }
    if(group==Solid&&(m==212)){
        float4 wear=Surface.SampleGrad(Wrap,float3(uv*.428,19),tx*.428,ty*.428);
        albedo*=clamp(.747+.574*wear.r,.74,1.23);
        emission=albedo*albedo*float3(.172,.128,.083);
        shine=.158;rough=.396;
    }
    [branch] if((m>=150&&m<170)||(m>=229&&m<=234)){
        float4 src=Fieldwork.SampleGrad(Wrap,float3(uv,m>=229?m-197:m-150),tx*.89,ty*.89);
        float style=round(color.a*10);
        albedo*=src.rgb;
        if(style==0){
            albedo*=1.08;
            float wet=smoothstep(1.15,.021,p.y);
            albedo*=1-.26*wet;
            rough=.82-.41*wet;shine=.035+.11*wet;
        }
        if(style==1){rough=.294;shine=.195;}
        if(style==2){rough=.19;shine=.35;emission=albedo*albedo*.078;}
        if(style==3){rough=.58;shine=.082;}
        if(style==4){rough=.74;shine=.042;}
        if(style==6)m=18;
        if(style==7){
            emission=lerp(float3(1,.438,.112),albedo*albedo,.25)*2.7;
            albedo*=.24;
        }
    }
    [branch] if(group==Solid&&(m>=130&&m<=149)){
        float4 map=Models.SampleGrad(Edge,float3(uv,m-130),tx*.82,ty*.82);
        albedo*=map.rgb;
        rough=clamp(map.a,.17,.91);
        shine=.035+.066*(1-rough);
        if(m==132||m==133){
            // Warm diffuse forward scattering on the fleece without
            // bleaching the hooves, muzzle, or the dark face of the Suffolk.
            float fleece=smoothstep(.211,.61,luma(albedo))*smoothstep(.132,.377,color.a);
            float edge=saturate(1-abs(dot(n,v)));
            float rim=smoothstep(.023,.832,dot(n,Sun.xyz)+.32)*smoothstep(.21,.89,color.a);
            float4 pile=Surface.SampleLevel(Tile,float3(float2(p.x+p.z*.581,p.y+.33*p.z)*.648,42),max(1,log2(d*.087)));
            albedo*=1+fleece*(.173+.813*(pile.r-.5));
            shine=.022;rough=.89;
            emission+=fleece*float3(.941,.647,.348)*(.092+.272*rim+.133*edge*edge);
        }
        if(m==136){
            float coat=smoothstep(.29,.56,color.a)*smoothstep(.132,.386,map.r);
            float4 pile=Surface.SampleLevel(Tile,float3((p.xy+p.zy*.671)*.649,42),max(.2,log2(d*.038)));
            albedo*=1+coat*(.186+.736*(pile.r-.5));
            emission+=coat*albedo*albedo*float3(.354,.203,.116);
            rough=.874;shine=.016;
        }
        if(m>=134&&m<=137){
            float rim=smoothstep(.52,.982,1-abs(dot(n,v)))*smoothstep(-.54,.79,dot(n,Sun.xyz))*
                      smoothstep(.09,.58,color.a);
            emission+=float3(.289,.138,.029)*rim;
        }
        if(m==138){
            float dye=smoothstep(.11,.344,map.r-map.g);
            float blue=smoothstep(.959,.92,color.r);
            albedo=lerp(albedo,float3(.181,.364,.489)*(.53+.82*map.r),dye*blue);
            float4 fabric=Surface.SampleLevel(Tile,float3((p.xz+float2(.49,.32)*p.y)*.257,42),max(0,log2(d*.015)));
            albedo*=.991+.611*(fabric.r-.5);
            rough=.87;shine=.026;
        }
        if(m==149){
            float rim=pow(1-saturate(abs(dot(n,v))),2.36);
            float glint=smoothstep(-.21,.67,dot(n,Sun.xyz));
            emission+=float3(.71,.36,.137)*rim*(.166+.52*glint);
            emission+=albedo*albedo*float3(.251,.266,.321);
            rough=.84;shine=.016;
        }
        if(m==143){
            // Light transmitted through the red sail cloth, between the battens.
            float dye=smoothstep(.092,.281,albedo.r-1.29*albedo.g);
            float cloth=dye*smoothstep(.233,.36,color.a);
            float rib=frac(p.y*.913+dot(p.xz,float2(.041,-.061)));
            float batten=smoothstep(.927,.977,rib)-smoothstep(.978,1,rib);
            float transmitted=.33+.58*abs(dot(Sun.xyz,n));
            float swell=.872+.069*sin(dot(p.xz,float2(.278,.713))-Eye.w*1.424);
            emission+=albedo*albedo*float3(.566,.422,.263)*cloth*transmitted*swell*(1-.761*batten);
            rough=.72;shine=.023;
        }
        if(m==144){
            float coating=smoothstep(.043,.181,albedo.r-albedo.g);
            float panel=smoothstep(.54,.61,color.a)*(1-smoothstep(.21,.55,albedo.g))*(1-coating);
            albedo*=lerp(float3(.84,.906,1.01),float3(.781,.824,.798),coating);
            if(panel>.51)m=14;
            else if(coating>.21||albedo.b>.49)m=18;
            else {rough=.53;shine=.073;}
        }
        if(m>=145&&m<=148){
            float level=smoothstep(.011,1.04,p.y);
            albedo*=lerp(.53,.946,level);
            if(m==147||m==148){
                float lit=(1-smoothstep(.127,.247,luma(albedo)))*smoothstep(.217,.397,color.a)*smoothstep(.79,.648,color.a);
                float pattern=smoothstep(.38,.86,sin(.57*p.x+.73*p.z)*.5+.5);
                emission+=float3(.72,.326,.079)*lit*(.303+.81*pattern);
            }
            shine=.177;rough=.33;
        }
        if(m<132||m==140||m==141||m==142){
            float2 base=float2(.259*p.z+.484*p.x,p.y*.74);
            float4 timeworn=Surface.SampleLevel(Tile,float3(base*.277,19),max(0,log2(d*.033)));
            albedo*=.77+.376*timeworn.r;
            float gold=smoothstep(.38,.81,albedo.r)*smoothstep(.032,.264,albedo.g-albedo.b)*smoothstep(.37,.75,albedo.g);
            float scarlet=smoothstep(.07,.38,albedo.r-albedo.g)*smoothstep(.69,.19,albedo.g);
            albedo*=1-.14*scarlet;
            shine+=.26*gold;
            emission+=map.rgb*map.rgb*gold*float3(.33,.19,.074);
            occ*=.78+.255*color.a;
        }
    }
    [branch] if(group==Solid&&(m>=120&&m<=125)){
        float3 paint=CoachTex.SampleGrad(Edge,float3(uv,m>=124?m-124:m-120),tx,ty).rgb;
        albedo*=paint;
        if(m>=124)m=18;
        else if(m>=122){emission=paint*paint*float3(.096,.045,.013);shine=.39;rough=.18;}
        else {shine=.10;rough=.39;}
    }
    float grazing=1-abs(dot(v,n));
    bool leaf=group==Canopy&&isPlant(m);
    bool ground=group!=Canopy&&m>=26&&m<=31;
    float3 alight=0;
    float glacier=0,glowLine=0,snowcap=0,sand=0,grass=0;
    [branch] if(m>=1&&m<=12){
        float4 t=Surface.SampleGrad(Wrap,float3(uv,m-1),tx,ty);
        float r=t.r*2;
        albedo*=max(.12,r)*(1+(t.a-.5)*float3(.48,-.09,-.37));
        rough=m==2?.61:m==10?.50:m==5?.6:.76;
        if(!mirror){
            float2 xy=(t.gb*2-1)*(m==12?.56:.78);
            n=emboss(n,dx,dy,tx,ty,xy);
            if(m==2||m==5||m==10){
                float wet=Noise.SampleLevel(Tile,p.xz*.043,0).b;
                float a=smoothstep(.48,.72,wet)*smoothstep(.55,.71,n.y);
                float smallWet=Noise.SampleLevel(Tile,p.xz*.263,1).b;
                wetness=smoothstep(.395,.647,wet*.73+smallWet*.27)*smoothstep(.78,.96,n.y);
                rough=lerp(rough,.295,a);
                shine+=a*.085;
                albedo*=1-a*.16;
            }
        }
    }
    [branch] if(ground){
        float rock=m==26?saturate((.915-n.y)*3.25):1;
        float k=m==26?color.a:0;
        sand=k;
        float2 t0=m==26?(p.xz+p.yy*float2(.37,.58))*.044:uv;
        float2 t1=m==26?float2(p.x*.0288+p.z*.019,p.y*(-.046)-p.z*.007):uv*.55;
        float4 f=Surface.SampleLevel(Tile,float3(t0,0),clamp(log2(d*.038),0,8));
        float4 b=Surface.SampleLevel(Tile,float3(t1,m==30?8:7),clamp(log2(d*.028),0,8));
        float t=lerp(f.r,b.r,rock*(1-k));
        albedo*=max(.5,1+(t-.5)*lerp(1.28,.52,k));
        float2 slope=lerp(f.gb,b.gb,rock*(1-k))-.5;
        n=normalize(n+float3(slope.x,0,slope.y)*(.62-k*.43));
        rough=.89;shine=.022;
        [branch] if(m==26 && d<1184 && (p.x>39||p.y<4.6)){
            alluvium(p,d,dx,dy,n,albedo,grass,sand,occ,rough,shine,emission);
        }
        [branch] if(m==26&&p.z>168&&p.z<317&&abs(p.x-26)<101){
            // Meadow on top of weathering stone at the foot of the red palace.
            float bank=smoothstep(8,-14,length((p.xz-float2(23,251))*float2(.926,1.169))-82)
                      *smoothstep(.117,3.68,p.y)*smoothstep(42,21,p.y);
            float2 local=p.xz+float2(.21,.48)*p.y;
            float4 patch=Noise.SampleLevel(Tile,local*.021,1.36);
            float4 grain=Surface.SampleLevel(Tile,float3(local*.066,43),log2(d*.068));
            float4 turf=Surface.SampleLevel(Tile,float3(local*.082,40),log2(d*.076));
            float slope=smoothstep(.832,.997,n.y+.09*(turf.r-.5));
            float paths=smoothstep(.208,.63,patch.g+grain.r*.317-.136)*slope;
            float3 base=lerp(float3(.337,.293,.253),float3(.533,.486,.413),patch.r)
                       *clamp(.17+1.91*grain.r,.626,1.674);
            float3 lawn=lerp(float3(.211,.321,.203),float3(.533,.535,.241),saturate(.864*patch.b-.137))
                        *clamp(.032+2.14*turf.r,.491,1.416);
            albedo=lerp(albedo,lerp(base,lawn,paths),.871*bank);
            float2 micro=lerp(grain.gb,turf.gb,paths)-.5;
            n=normalize(n+float3(micro.x,0,micro.y)*.69*bank);
        }
        [branch] if(m==26&&p.y<4.5&&p.y>-.36&&d<892){
            cobbles(p,max(length(dx),length(dy)),sand,n,albedo,shine,rough);
        }
        [branch] if(m==26 && p.z>298 && p.y>119){
            glacier=smoothstep(120,262,p.y)*smoothstep(299,705,p.z)
                   *smoothstep(-.52,-.045,p.x/p.z)*smoothstep(2.3,1.06,p.x/p.z);
            float3 face=normalize(cross(dx,dy));
            face*=dot(n,face)<0?-1:1;
            float2 st=float2(p.x*.0079+p.z*.0044,(p.y+p.z*.235)*.0048);
            float4 stone=Surface.SampleLevel(Tile,float3(st,8),clamp(log2(d*.0073),.8,5));
            float4 strata=Noise.SampleLevel(Tile,st*float2(1.15,.5),1.73);
            float2 edge=stone.gb-.5;
            float3 roughNormal=normalize(lerp(n,face,.41)+float3(edge.x,.44*edge.y,edge.y)*.99);
            n=normalize(lerp(n,roughNormal,glacier));
            float detail=(stone.r-.5)*1.44+(strata.b-.5)*.91;
            float shelf=p.y+(n.y-.57)*228+detail*104;
            float snow=smoothstep(267,322,shelf);
            snow*=1-.89*smoothstep(.67,.21,n.y)*smoothstep(590,382,p.y);
            float3 basalt=lerp(float3(.175,.205,.266),float3(.54,.47,.424),saturate(.38+detail));
            float3 ice=lerp(basalt,float3(.941,.949,.995)*(.98+detail*.28),snow);
            albedo=lerp(albedo,ice,glacier*.93);
            snowcap=glacier*snow;
            glowLine=smoothstep(360,503,p.y+26*detail+62*n.x-29*n.z+19*sin(.0093*p.x));
        }
        [branch] if(m==26&&p.z>374&&p.z<1242&&p.x>-109&&p.x<860&&p.y>8){
            float ice=runout(p,n,dx,dy,albedo,occ);
            glacier=max(glacier,ice*.72);
            snowcap=max(snowcap,ice);
        }
        [branch] if(m==30||(m==26&&p.y>2&&n.y<.84&&((p.x< -55&&p.z> -147)||(p.x>68&&p.z< -101&&p.x<488&&p.z> -831&&sand<.41)))){
            escarpment(m,p,dx,dy,d,uv,tx,ty,color.a,color.r,n,albedo,occ);
        }
    }
    [branch] if(leaf){
        [branch] if(m==176){
            float layer=round(color.a*255);
            float4 s=Woodlands.SampleGrad(Edge,float3(uv,layer),tx*.463,ty*.463);
            float cutoff=lerp(.274,.175,smoothstep(73,426,d));
            clip(s.a-cutoff);
            float3 shape=s.rgb/max(.071,s.a);
            float2 curve=shape.gb*2-1;
            float treeLayer=floor(layer/9);
            float fir=1-step(3,treeLayer);
            float bladeDetail=saturate((s.a-.23)*1.29);
            float filigree=.72+.33*bladeDetail;
            albedo*=clamp(shape.r*2.16,.25,1.59)*filigree;
            albedo*=lerp(float3(1.014,.951,.871),float3(1.19,.937,.687),fir);
            // Treat the low trunk as dark timber even in a colourful stand.
            float trunk=smoothstep(.611,.828,uv.y)*smoothstep(.086,.029,abs(uv.x-.5));
            albedo=lerp(albedo,float3(.245,.174,.136)*(.6+.72*shape.r),trunk*.872*step(treeLayer,6.5));
            float3 side=normalize(float3(n.z,0,-n.x));
            n=normalize(n*(.77-.35*dot(curve,curve))+side*curve.x*1.39+float3(0,.286+curve.y*1.23,0));
            occ=lerp(occ,1,.123);
        }else if(m>=170){
            float4 blade=Fieldwork.SampleGrad(Edge,float3(uv,m>=192?m-166:m-150),tx*.72,ty*.72);
            clip(blade.a-lerp(.375,.21,smoothstep(19,138,d)));
            albedo*=blade.rgb/max(.095,blade.a);
            if(m==170||m==175||m==171){
                float dry=saturate(color.r-color.g+.039);
                float lum=smoothstep(.055,.58,luma(albedo));
                float3 tint=lerp(float3(.44,.531,.211),float3(.941,.703,.367),dry*2.7);
                albedo=lerp(albedo*1.478,tint*(.644+.427*lum),.467);
                n=normalize(n+.43*float3(0,1,0));
                occ=max(occ,.855);
            }else if(m>=192){
                float petal=smoothstep(.12,.41,max(albedo.r,albedo.b)-albedo.g*.7);
                n=normalize(n+float3(0,.246,0));
                albedo=lerp(albedo*1.33,albedo*1.12,petal);
                occ=max(occ,.693+.193*petal);
            }else albedo*=1.36;
        }else if(m>=100){
            float4 sprig=LeavesTex.SampleGrad(Edge,float3(uv,m-100),tx*.84,ty*.84);
            clip(sprig.w-.36);
            albedo*=sprig.rgb*1.35;
            n=normalize(n+.19*float3(0,1,0));
        }else if(m>=60){
            float4 s=ForestTex.SampleGrad(Edge,float3(uv,m-60),tx*.78,ty*.78);
            clip(s.a-.288);
            float3 shape=s.rgb/max(.048,s.a);
            float2 curve=shape.gb*2-1;
            albedo*=clamp(shape.r*1.98,.22,1.69);
            float3 side=float3(n.z,0,-n.x);
            n=normalize(n*(.90-.35*dot(curve,curve))+side*curve.x+float3(0,.36+curve.y,0));
        }else{
            float4 tex=Plant.SampleGrad(Edge,float3(uv,plantSlice(m)),tx*.759,ty*.759);
            clip(tex.w-(m>=47?.295:(m==21?.32:(m==22?.45:.41))));
            albedo*=tex.rgb*1.54;
            n=normalize(n+.27*float3(0,1,0));
        }
        rough=.92;shine=.009;
    }
    if(coverage)return 1;
    if(group==Solid&&(m==13||m==36||m==250)){shine=.49;rough=.28+(1-color.a)*.21;}
    [branch] if(group==Solid&&m==13&&abs(color.w-.37)<.003&&abs(p.x+175)<61&&abs(p.z+782)<61)
        tvSteel(p,v,n,mirror,emission,shine,rough);
    if(group==Solid&&(m==14||m==18)){shine=m==14?.69:.48;rough=.16;albedo*=m==14?.64:1;}
    if(group==Solid&&(m==15||m==40||m==37)){
        float variation=1+.037*sin(Eye.w*1.71+p.z*.19+p.x*.1)+.022*sin(Eye.w*3.7+p.y);
        emission=albedo*albedo*(8*color.a*variation);
        if(m==40)emission*=.94+.06*sin(p.y*92);
        albedo*=.25;
    }
    [branch] if(group==Solid&&(m==16||m==17)){
        float3 print=Print.SampleGrad(Wrap,uv,tx,ty).rgb;
        albedo*=print;
        if(m==17)emission=albedo*albedo*(4*color.a);
    }
    [branch] if(group==Solid&&m==38){
        float2 loom=float2(uv.x*1.72,uv.y*.394)+float2(.024,.071)*color.a;
        float4 linen=Surface.SampleGrad(Wrap,float3(loom,56),tx*float2(1.72,.394),ty*float2(1.72,.394));
        float width=max(abs(tx.x)+abs(ty.x),.00004);
        float margin=min(uv.x,1-uv.x);
        float edge=1-smoothstep(.009-width,.014+width,margin);
        float seam=abs(frac(uv.x*5+.49)-.5)/5;
        float stitch=1-smoothstep(.0007-width,.0032+width,seam);
        float roll=sin(uv.x*3.141593);
        float lateral=abs(sin(uv.y*3.141593));
        float crease=abs(frac(uv.y+.5)-.5);
        float flare=1-smoothstep(.003,.069,crease);
        // Extra layers folded over corners. Old oil and spray travel up
        // from the foot and set into the weave underneath each batten.
        float corner=margin+.195*min(uv.y,7-uv.y);
        float twoPly=1-smoothstep(.107-width,.117+width,corner);
        float cord=1-smoothstep(.019,.078,crease+margin*3);
        float band=1-.302*edge-.216*flare-.159*stitch*saturate(.009/width);
        float weather=Noise.SampleLevel(Tile,uv*float2(.46,.109)+color.aa,2.7).z;
        float grain=Noise.SampleLevel(Tile,uv*float2(1.98,.196)+color.ar,2.42).r;
        float soaked=smoothstep(.01,.59,.374-uv.y+weather*.174+grain*.204);
        float stain=.971+.194*(weather-.5)+.131*(grain-.5)+.129*(linen.a-.5);
        stain*=1-.212*soaked-.179*twoPly-.24*cord;
        albedo*=band*stain*clamp(.982+2.79*(linen.r-.5),.654,1.327);
        float3 tangent=normalize(float3(n.z,0,-n.x)+float3(0,.0001,0));
        n=normalize(n+.373*((linen.g-.5)*tangent+float3(0,linen.b-.5,0)));
        if(dot(n,v)>0)n=-n;
        float scatter=.22+.71*abs(dot(n,Sun.xyz));
        float warmth=(.36+.21*lateral+.126*roll)*(.733+.29*color.a)*scatter;
        emission+=float3(.778,.578,.324)*albedo*albedo*warmth;
        rough=.81;shine=.016;
    }
    [branch] if(group==Solid&&m==255){
        float layer=round(color.a*255);
        float4 shelf=Goods.SampleGrad(Wrap,float3(uv,layer),tx*.762,ty*.762);
        albedo*=shelf.rgb;
        rough=clamp(shelf.a*.88,.246,.66);
        shine=.062+.147*saturate(.86-rough);
        float up=saturate(.52+.48*n.y);
        float mask=saturate(.31+.845*occ);
        // Fluorescent light reaches into the display cases. Shade the back row
        // and use a long, slim reflection from the existing ceiling fixtures.
        float exposure=(layer<3?.54:layer==3?1.31:layer<8?.25:.236)*mask;
        float3 rr=reflect(v,n);
        float highlight=smoothstep(.898,.994,abs(rr.z))*.078+smoothstep(.97,.997,rr.y)*.107;
        emission=albedo*albedo*float3(.98,1,1.034)*exposure*(.756+.648*up)
                +highlight*float3(.953,.962,1)*(.785-rough)*mask;
    }
    [branch] if(group==Solid&&m==254)rowHouse(p,v,n,uv,tx,ty,color,mirror,albedo,emission,rough,shine);
    [branch] if(group==Solid&&(m==32||m==198||m==201||m==202||m==204||m==205)){
        float vSign=(tx.x*dy.y-ty.x*dx.y)*(tx.x*ty.y-ty.x*tx.y);
        glassCity(m,p,v,n,uv,tx,ty,vSign,color,mirror,albedo,emission,shine,rough);
    }else if(group==Solid&&(m==199)){
        pearlGlass(p,v,n,uv,tx,ty,mirror,albedo,emission,shine,rough);
    }else if(group==Solid&&(m==200||m==203)){
        float signal=m==203?.076+3.73*smoothstep(.784,.985,sin(Eye.w*3.27+p.x*.39)):1;
        emission=albedo*albedo*(.29+2.37*color.w)*signal;
        albedo*=.19;
    }
    [branch] if(group==Solid&&(m==33||(m>=177&&m<=189))){
        craft(m,p,d,uv,tx,ty,color,n,albedo,rough,shine,occ,emission);
    }
    float light=max(0,dot(n,Sun.xyz));
    if(leaf)light=.173+.67*max(0,dot(n,Sun.xyz))+.293*max(0,-dot(n,Sun.xyz));
    float shade=1;
    [branch] if(light>.001||leaf||m==14||m==13)shade=lighting(p,n);
    [branch] if(group==Soil&&m==26&&light>.001&&grass>.001&&p.x<262){
        float blend=smoothstep(64,103,p.x)*smoothstep(261,234,p.x)*smoothstep(-14,14,p.z);
        shade=hillsideShade(p,n,shade,blend*saturate(1.45*grass));
    }
    float3 ambient=lerp(float3(.123,.082,.096),float3(.247,.303,.48),saturate(n.y*.62+.53));
    ambient+=float3(.033,.017,.014)*saturate(dot(n,Sun.xyz));
    shade*=lerp(.38,1,i.transfer.z);
    float3 direct=float3(1.21,.562,.259)*shade*light;
    float3 indirect=ambient*occ*occ;
    if(leaf){
        float forward=pow(saturate(dot(Sun.xyz,v)),6);
        direct+=float3(.64,.49,.086)*forward*shade*(.54+.46*occ);
        indirect+=float3(.029,.043,.017)*occ;
    }
    if(m==170||m==171||m==175){
        indirect+=float3(.105,.146,.037)*occ;
        direct+=float3(.331,.179,.045)*shade*(.29+.71*color.a);
    }
    [branch] if(sand>.005){
        float e=dot(n,Sun.xyz);
        float2 dryLoc=basin(p.xz);
        float back=smoothstep(235,341,dryLoc.x)*smoothstep(1061,886,dryLoc.x)*smoothstep(.542,.413,abs(dryLoc.y)/max(1,dryLoc.x));
        float4 facies=DuneLight.SampleLevel(Edge,(dryLoc.yx+float2(480,-137))/960,0);
        float e0=facies.r*2-1;
        float2 patchUv=(dryLoc.yx+float2(200,-311))/400;
        float2 cover=min(patchUv,1-patchUv);
        float4 slip=Slip.SampleLevel(Edge,patchUv,max(0,log2(d*Up.w*.00413)));
        float ribbon=smoothstep(.017,.122,min(cover.x,cover.y));
        float edge=saturate((slip.g-.488)*2);
        float inner=slip.r*2-1;
        ribbon*=smoothstep(.523,.172,abs(inner-e0))*smoothstep(-40,-115,p.z);
        float grade=(slip.g-.5)*.51+(slip.b-.5)*.588+(slip.a-.5)*.184;
        float ridgeGlow=(.43*edge+max(0,grade)*.412)*ribbon;
        e=lerp(e,lerp(e0,inner,ribbon*.593),back*.936);
        float ridge=lerp(smoothstep(-.12,.52,e),smoothstep(-.121,.26,e),back);
        float lee=lerp(.37,1.0,smoothstep(-.88,.26,e));
        float3 desertSky=float3(.277,.206,.264)*occ+float3(.361,.141,.045)*lee;
        float4 relief=windborne(p.xz);
        float rim=relief.g*pow(saturate(1-abs(dot(n,v))),2.16);
        desertSky+=rim*float3(.343,.169,.053);
        float3 lightSand=lerp(float3(.734,.413,.199),float3(2.061,1.034,.396),shade);
        // Distinguish sunlit windward planes from diffuse skylight on lee slopes.
        float narrow=smoothstep(-.012,.183,e)*facies.g;
        float3 evening=float3(.131,.133,.274)+float3(.156,.073,.033)*lee;
        evening+=float3(.157,.071,.019)*facies.b;
        evening+=float3(.115,.047,.026)*smoothstep(.615,.953,facies.a);
        float bounce=smoothstep(-.74,-.006,e);
        float ripple=(grade*.249+.244*(slip.a-.5))*ribbon;
        desertSky=lerp(desertSky,(evening+float3(.076,.029,.017)*bounce)*(1+ripple),back);
        desertSky+=float3(.389,.162,.043)*ridgeGlow;
        lightSand=lerp(lightSand,float3(2.73,1.383,.531)*(.092+.231*facies.b+.817*narrow)*(1+.28*ripple),back);
        ridge=lerp(ridge,smoothstep(-.017,.168,e),back);
        direct=lerp(direct,lightSand*ridge*(.29+max(e,0)),sand);
        indirect=lerp(indirect,desertSky*occ*lerp(.54,1,lee),sand);
    }
    indirect+=float3(.029,.087,.018)*grass*occ;
    if(ground&&p.y>250)direct*=float3(1.34,1.15,.96);
    if(group==Solid&&(m==214)){
        indirect+=float3(.147,.147,.176)*(.61+.39*occ);
        indirect+=float3(.063,.094,.133)*smoothstep(.15,.93,1-abs(dot(v,n)));
    }
    if(group==Solid&&(m==30)&&color.a<.0101){
        direct*=float3(1.43,1.21,.871);
        indirect*=float3(.92,1.,1.073);
        indirect+=float3(.064,.032,.018)*saturate(.34+n.x)*occ;
    }
    [branch] if(glacier>0){
        // Warm grazing sunset on the exposed summit, cool light in the cirques.
        float e=saturate(dot(n,float3(.839,.374,-.192))+.08);
        float facing=.074+.926*smoothstep(.032,.864,e);
        float3 pink=lerp(float3(1.73,.378,.079),float3(3.1,1.09,.208),facing);
        direct=lerp(direct,direct*.49+pink*facing*glowLine,glacier);
        indirect=lerp(indirect,indirect*float3(.62,.77,.90),glacier);
        indirect+=float3(.068,.109,.232)*snowcap*occ*(1-glowLine);
        indirect+=float3(.49,.133,.019)*glowLine*snowcap*occ;
    }
    if(p.z< -152&&p.z> -264&&p.x<10&&p.x> -22&&p.y<15){
        float3 cell=(p-float3(-22,-1,-264))/float3(32,16,112);
        float3 a=Local.SampleLevel(Edge,cell,0).rgb;
        alight+=a*a*4;
    }
    float3 glint=0;
    [branch] if(p.z<2.8&&p.z> -173.5&&abs(p.x)<9.4&&p.y>3.4){
        float3 lamp;
        spillOnBridge(p,n,v,occ,rough,shine,lamp,glint);
        alight+=lamp;
        if(p.y>57.34&&length(p.xz)<2.88){glint=glint/(1+glint*2.87);glint*=m==221?.63:.82;}
    }
    float urban=smoothstep(-131,-174,p.z)*smoothstep(-388,-292,p.z)*smoothstep(37,0,p.y);
    direct*=1-urban*.32;
    indirect*=lerp(float3(1,1,1),float3(.61,.69,.78),urban);
    // Fluorescent ceiling bounce is confined to the shop interior.
    if(p.x<-11.754&&p.x>-22.02&&p.z<-213.5&&p.z>-227.91&&p.y>4.28&&p.y<7.68){
        float ceiling=.4+.36*saturate(n.y);
        indirect+=float3(.153,.214,.266)*ceiling*(.44+.56*occ);
        alight*=(.51+.31*occ)*(.865+.135*n.y);
        direct*=.41;
    }
    float2 l=i.transfer.xy*float2(.414,.291);
    float3 bounce=float3(l.x,.36*l.x+.51*l.y,l.y);
    indirect+=min(bounce,.42)*(.71+.29*occ);
    [branch] if(abs(p.x)>39||p.z>148||p.z< -287)alight+=reflectedLanterns(p,n,occ);
    float cloud=passingShade(p);
    float brokenLight=cloud*lerp(.824,.487,sand);
    direct*=1+brokenLight;
    indirect*=1+cloud*float3(.328,.258,.127);
    float3 diffuse=albedo*albedo*(direct+indirect+alight);
    float3 r=reflect(v,n);
    float fresnel=pow(saturate(grazing),5);
    float3 spec=0;
    if(!mirror){
        float s=pow(saturate(dot(r,Sun.xyz)),2.+3./(sq(rough*rough)+.001));
        spec=(.29+3/(.10+rough*rough))*shine*s*float3(1,.52,.22)*shade*(1+brokenLight);
        float env=(fresnel*.40+.105)*shine;
        float3 envSky=lerp(float3(.38,.18,.105),float3(.17,.25,.45),saturate(r.y));
        if(group==Solid&&(m==14||m==18)){
            envSky=lerp(float3(.055,.054,.093),lerp(horizon(r),float3(.14,.24,.46),saturate(r.y*1.7)),smoothstep(-.20,.086,r.y));
            env+=m==14?.24:(m==18?.092:.067);
            if(m==18)env+=.14*fresnel;
        }
        spec+=envSky*env*(.56+.44*shade)*occ;
        [branch] if(group==Solid&&m==214){
            // Reflected railings and paper lamps. Weight a short anisotropic
            // footprint along the view to mimic a rough, uneven wet film.
            float2 tc=i.pos.xy*Pixel.xy;
            float moisten=saturate((.516-rough)*3.92);
            float patch=smoothstep(.084,.91,moisten);
            float3 tilt=n-normalize(i.n.xyz);
            float2 bend=float2(dot(tilt,Right.xyz),-dot(tilt,Up.xyz));
            float flake=Noise.SampleLevel(Tile,p.xz*float2(1.44,5.38),clamp(log2(.96*d),1,6)).g-.5;
            bend.y+=.37*flake+.134*tilt.x;
            float2 warped=tc+bend*float2(.082,.194)*smoothstep(33,1,d);
            float level=lerp(3.74,1.63,patch)+.543*saturate(d*.043);
            float stretch=(.0156+.0198*rough)*smoothstep(28,2.13,d);
            float2 tap=float2(.432*(tc.x-.5),1)*stretch;
            float4 rail=Handrails.SampleLevel(Edge,warped,level)*.328;
            rail+=Handrails.SampleLevel(Edge,warped-tap,level+.28)*.232;
            rail+=Handrails.SampleLevel(Edge,warped+tap,level+.28)*.232;
            rail+=Handrails.SampleLevel(Edge,warped+tap*2,level+.69)*.104;
            rail+=Handrails.SampleLevel(Edge,warped-tap*2,level+.69)*.104;
            float3 heaven=min(sky(r),float3(1.56,.993,.68))*float3(.943,.842,.779);
            heaven=lerp(heaven,float3(.158,.163,.241),smoothstep(.223,-.041,r.y)*.73);
            float coverage=smoothstep(-202,-178,Eye.z)*smoothstep(-1.69,-7.6,Eye.z);
            float3 coat=heaven*(1-rail.a*coverage)+rail.rgb*coverage*float3(1.16,1,.794);
            float grazingMix=smoothstep(.03,.97,grazing);
            float weight=(.018+.133*patch)*(.406+.912*grazingMix)*(.42+.58*occ);
            spec=spec*.899+weight*coat*clamp(1+2.076*flake,.26,1.44);
            diffuse*=1-.088*patch;
        }
        if(group==Solid&&(m==13||m==36||m==217||m==218||m==221))spec*=albedo*1.24;
        [branch] if(group==Solid&&((m==216||m==217||m==218||m==221)&&p.y>57.33&&length(p.xz)<3.28)){
            // A worn sealant picks up broad colours from the same evening as the landscape.
            float f=saturate(1.27-rough*1.98);
            float3 reflection=min(sky(r),float3(1.72,1.13,.84));
            float3 metallic=m==216?float3(.065,.061,.066):albedo*.218;
            spec+=reflection*metallic*(f+.71*fresnel)*occ;
            float rim=length(p.xz);
            diffuse+=albedo*albedo*float3(.284,.131,.048)*smoothstep(2.37,2.79,rim);
        }
        if(group==Solid&&(urban>0 && (m==18||m==14||m==13||(m>=120&&m<=123)||(m>=150&&m<=153))&&p.x< -.25&&p.x> -14&&p.y<17)){
            uint id=p.z< -238.76?0:p.z< -224.11?1:p.z< -209?2:p.z< -194.78?3:4;
            bool inBay=p.x>-8.557&&p.x< -5.972&&abs(p.z-parkedCenter(id))<2.61&&p.y<6.428;
            [branch] if(inBay){
                coachFinish(id,i.mat,m,p,n,v,albedo,uv,dx,dy,tx,ty,occ,shade,diffuse,spec);
            }else{
                float3 env=Environment.SampleLevel(Edge,float4(r,id),m==13?2.66:.93).rgb;
                float3 reflectionColor=min(env,4);
                if(m==14){
                    spec=lerp(spec,reflectionColor*(.148+.29*fresnel)*float3(.67,.79,.9),urban);
                    diffuse*=.47;
                }else if(m==18){
                    spec=spec*.25+reflectionColor*((.092+.67*fresnel)*(.75+.26*albedo));
                    diffuse*=.69;
                }else spec=lerp(spec,reflectionColor*albedo*.27,urban*.63);
            }
        }
        if(urban>.01&&m<213&&p.x<3.7&&p.x> -11.12&&abs(p.y-4.236)<.131&&p.z> -264&&p.z< -167.99&&n.y>.721){
            float2 cuv=(p.xz+float2(16,264))*float2(24./512,24./2432);
            float grounding=Contact.SampleLevel(Edge,cuv,0);
            diffuse*=grounding;
            spec*=grounding;
            if(group==Solid&&((m==2||m==5)&&Eye.z< -131)){
                float4 s0=Noise.SampleLevel(Tile,p.xz*.127,1.4);
                float2 off=(s0.xy-.5)*.007+float2(n.x,n.z)*.021;
                float2 uv2=i.pos.xy*Pixel.xy+off;
                float3 reflection=asphaltView(uv2)*.44;
                reflection+=asphaltView(uv2+float2(.001,.006))*.23;
                reflection+=asphaltView(uv2+float2(-.001,-.008))*.19;
                reflection+=asphaltView(uv2+float2(.001,.014))*.14;
                float puddle=(.011+.229*wetness*wetness)*(.126+pow(saturate(1+v.y),2.4));
                float k=puddle*grounding*smoothstep(49,14,d)*smoothstep(-132,-162,Eye.z);
                diffuse*=1-.21*wetness*smoothstep(-131,-155,Eye.z);
                spec+=min(reflection,3)*k;
            }
        }
    }
    [branch] if(group==Solid&&i.n.y>.92&&abs(p.z+220.71)<7.31&&p.x<-11.145&&p.x>-22.093){
        bool counter=m==6&&abs(p.y-5.375)<.003&&abs(p.x+13.113)<.411&&abs(p.z+223.971)<1.367;
        if(counter||(m==5&&abs(p.y-4.35)<.003))lightTile(p,n,v,dx,dy,counter,diffuse,spec);
    }
    float3 col=diffuse+spec+emission+glint;
    [branch] if(group==Solid&&m==250){
        // Pressed copper on the temple lanterns. Break a broad reflection
        // up with tile ribs and tarnish, retaining the neighbouring sky.
        float3 local=p-float3(29.376,19.63,278.257);
        float along=dot(local,float3(.970296,0,-.24192));
        float ridges=cos(along*19.25);
        float4 weather=Surface.SampleLevel(Tile,float3(float2(along,p.y)*.31,36),clamp(log2(d*.059),2,6));
        float facing=saturate(.61+.48*dot(n,Sun.xyz));
        float gauge=(.67+.57*weather.r+.15*ridges)*(.421+.884*facing);
        gauge*=.89+.176*sin(p.y*3.56+.61*along);
        float3 reflected=sky(r);
        float grazing=smoothstep(.058,.779,abs(dot(r,Sun.xyz)));
        float3 sunset=lerp(float3(.38,.18,.092),float3(.87,.51,.297),saturate(.181+r.y));
        sunset+=.88*min(float3(1.63,1.07,.56),reflected)*(.4+.6*grazing);
        col=(.49*diffuse+albedo*albedo*sunset*(.447+.459*occ)+spec*albedo*.65)*gauge;
    }
    if(m==26)col*=Footprint.SampleLevel(Edge,p.xz/1024+.5,0);
    if(ground)col=whereSandMeetsHill(p,col,cloud);
    if(group==Solid&&m==26&&p.x< -256&&p.z>62&&p.y<2.48){
        // The wet fringe, including its shaded side, catches light from the river.
        float pool=smoothstep(2.07,.45,p.y)*smoothstep(-.08,.933,n.y);
        col+=pool*albedo*albedo*float3(.195,.241,.248)*(.25+.75*occ);
    }
    if(group==Solid&&(m==43))col+=float3(.183,.013,.001)*albedo*(.8+.2*shade);
    if(group==Solid&&(m==36))col+=albedo*albedo*.19;
    [branch] if(group==Solid&&m==39)col=plumage(albedo,n,v,cloud,i.col.w,i.uv,d);
    [branch] if(group==Solid&&(m==228))col=apartment(i,v,n,tx,ty,mirror);
    [branch] if(group==Solid&&m==236)col=rapids(i,v,d,n,tx,ty);
    col=aerial(col,p,v,d);
    return float4(max(col,0),1);
}
struct FlightOutput {
    float4 color:SV_Target0;
    float2 delta:SV_Target1;
};
float2 lastRaster(float3 p){
    float3 ray=p-LastEye.xyz;
    float2 q=float2(dot(ray,LastRight.xyz),dot(ray,LastUp.xyz))/float2(LastRight.w,LastUp.w);
    return q*float2(.5,-.5)/max(.001,dot(ray,LastFwd.xyz));
}
[earlydepthstencil] FlightOutput movingPS(InFlight i){
    FlightOutput o;
    o.color=material(i.now,false,Solid);
    // Store only the residual after the normal static reprojection.
    // Looping cars that wrapped past the end of the bridge have no history.
    float2 speed=0;
    [branch] if(Mode.y<.5){
        speed=(lastRaster(i.before)-lastRaster(i.now.p))*Pixel.zw;
        speed=clamp(speed,-4500,4500);
    }
    // Keep the owner bit even during warm-up and at a zero-velocity pose.
    // Otherwise the first silhouette fades across the sky after a long pause.
    o.delta=dot(speed,speed)<.000001?float2(8192,0):speed;
    return o;
}
[earlydepthstencil] float4 worldPS(Pix i):SV_Target{return material(i,false,Solid);}
[earlydepthstencil] float4 mirrorPS(Pix i):SV_Target{return material(i,true,Solid);}
[earlydepthstencil] float4 earthPS(Pix i):SV_Target{return material(i,false,Soil);}
[earlydepthstencil] float4 earthMirrorPS(Pix i):SV_Target{return material(i,true,Soil);}
// The optimizer removes all but the identical coverage tests in the
// prepass. Keep alpha clipping in the read-only pass for coplanar branches.
float4 leafCoveragePS(Pix i):SV_Target{return material(i,false,Canopy,true);}
[earlydepthstencil] float4 leafColorPS(Pix i):SV_Target{return material(i,false,Canopy);}
float4 canopyPS(Pix i):SV_Target{return material(i,false,Canopy);}
float4 canopyMirrorPS(Pix i):SV_Target{return material(i,true,Canopy);}
#include "water.hlsli"

float4 bloomPS(Sp i):SV_Target{
    float3 s=0;
    for(int k=0;k<4;k++){
        float2 v=(float2(k&1,k>>1)-.5)*2*Pixel.xy;
        float3 t=Image.SampleLevel(Edge,i.uv+v,0).rgb;
        s+=min(t,5)*smoothstep(.65,1.46,peak3(t));
    }
    return float4(s*.25,1);
}
float4 blurPS(Sp i):SV_Target{
    float2 v=Region.xy;
    float3 s=.227027*Image.SampleLevel(Edge,i.uv,0).rgb;
    s+=.316216*(Image.SampleLevel(Edge,i.uv+v*1.384615,0).rgb+Image.SampleLevel(Edge,i.uv-v*1.384615,0).rgb);
    s+=.07027*(Image.SampleLevel(Edge,i.uv+v*3.230769,0).rgb+Image.SampleLevel(Edge,i.uv-v*3.230769,0).rgb);
    return float4(s,1);
}
float3 depthPosition(float2 uv){
    float a=Depth.Load(int3(clamp(uv*Pixel.zw,0,Pixel.zw-1),0));
    return screenRay(uv)*(NEAR/max(a,.000012));
}
#include "mist.hlsli"
// Select a real depth from each 4x4 footprint. Reversed Z alternates near
// and far in a checkerboard so an edge owns taps on both sides. The samples
// represent integrated optical depth, not an opaque emissive backdrop.
Texture2D<float4> AirPath:register(t43);
#include "glacial.hlsli"
Texture2D<float4> Veil:register(t46);
struct FogField {
    float4 valley:SV_Target0;
    float4 high:SV_Target1;
};
FogField fogPS(Sp i){
    float2 d=Pixel.xy;
    float4 a=Depth.GatherRed(Edge,i.uv+float2(-d.x,-d.y));
    float4 b=Depth.GatherRed(Edge,i.uv+float2( d.x,-d.y));
    float4 c=Depth.GatherRed(Edge,i.uv+float2(-d.x, d.y));
    float4 e=Depth.GatherRed(Edge,i.uv+float2( d.x, d.y));
    float4 lower=min(min(a,b),min(c,e)),upper=max(max(a,b),max(c,e));
    float nearSample=max(max(upper.x,upper.y),max(upper.z,upper.w));
    float farSample=min(min(lower.x,lower.y),min(lower.z,lower.w));
    int2 tile=(int2)i.pos.xy;
    float z=((tile.x+tile.y)&1)?nearSample:farSample;
    float3 p=screenRay(i.uv)*(NEAR/max(z,.000012));
    float dist=length(p);
    float3 fog=lowCloud(p,dist,i.pos.xy);
    float3 v=p/max(.001,dist);
    FogField field;
    field.valley=float4(updraft(v,dist,i.pos.xy,fog),min(2292,dist));
    field.high=upperAir(v,dist,i.pos.xy);
    return field;
}
float3 columnFog(float2 uv,float3 ray,inout float3 c){
    float dist=min(2292,length(ray)*NEAR/max(.000012,Depth.Load(int3(uv*Pixel.zw,0))));
    float3 result=0;
    float closePath=smoothstep(13,17,Sun.w)*smoothstep(74,71.6,Sun.w);
    float first=lerp(89,11.7,closePath);
    [branch] if(dist>first+.4){
        float2 size=floor(.25*Pixel.zw);
        float2 p=uv*size-.5,w=frac(p);
        int2 a=clamp(floor(p),0,size-1),b=clamp(floor(p)+1,0,size-1);
        float4 A=AirPath.Load(int3(a,0)),B=AirPath.Load(int3(b.x,a.y,0));
        float4 C=AirPath.Load(int3(a.x,b.y,0)),D=AirPath.Load(int3(b,0));
        float4 paths=float4(A.w,B.w,C.w,D.w);
        float4 spatial=float4(1-w.x,w.x,1-w.x,w.x)*float4(1-w.y,1-w.y,w.y,w.y);
        float4 delta=abs(paths-dist)/(lerp(23,7.6,closePath)+.106*dist);
        float4 denom=1+delta*delta;
        float4 weights=(spatial+.019)/(denom*denom);
        // Keep a shallow path from acquiring all the radiance of a distant one
        // when even the closest receiver belongs to a different depth layer.
        float4 gate=saturate((dist-first)/max(lerp(41,8,closePath),paths-first));
        float4 factor=weights*gate/max(1.e-8,dot(weights,1));
        result=A.xyz*factor.x+B.xyz*factor.y+C.xyz*factor.z+D.xyz*factor.w;
        [branch] if(dist>856&&ray.y>.067&&ray.z>.31){
            float4 v=Veil.Load(int3(a,0))*factor.x+Veil.Load(int3(b.x,a.y,0))*factor.y
                    +Veil.Load(int3(a.x,b.y,0))*factor.z+Veil.Load(int3(b,0))*factor.w;
            c=c*(1-v.a)+v.rgb;
        }
    }
    return result;
}
float aoPS(Sp i):SV_Target{
    float2 uv=(floor(i.uv*Pixel.zw)+.5)*Pixel.xy;
    float3 p=depthPosition(uv);
    float dist=length(p);
    if(dist>380)return 1;
    float3 a=depthPosition(uv+float2(Pixel.x,0))-p;
    float3 b=p-depthPosition(uv-float2(Pixel.x,0));
    float3 c=depthPosition(uv+float2(0,Pixel.y))-p;
    float3 d=p-depthPosition(uv-float2(0,Pixel.y));
    float3 n=normalize(cross(dot(a,a)<dot(b,b)?a:b,dot(c,c)<dot(d,d)?c:d));
    float radius=clamp(.31+dist*.032,.32,6.4);
    float px=clamp(.67*radius*Pixel.w/dist,5,66);
    float phi=rand(i.pos.xy)*6.283;
    float2 r=float2(cos(phi),sin(phi));
    float e=0;
    [unroll]for(int k=0;k<10;k++){
        float2 duv=round(r*(1+px*sq((k+.62)/10)))*Pixel.xy;
        float3 h=depthPosition(uv+duv)-p;
        float l=max(.0001,length(h));
        e+=saturate(dot(n,h)/l-.105)*saturate(1-l/radius);
        r=float2(-.7374*r.x+.6755*r.y,-.6755*r.x-.7374*r.y);
    }
    return saturate(1-e*.21*smoothstep(380,145,dist));
}
// The display mapping LUT by Tomasz Stachowiak is encoded for linear Rec.709.
// The original HLSL and MIT notice accompany the LUT. Use one clamp sampler.
Texture3D<float3> Tone:register(t19);
float3 film(float3 x){
    float3 u=x/(1+x);
    float3 t=Tone.SampleLevel(Edge,(47*u+.5)/48,0);
    float3 shoulder=saturate(x*(2.51*x+.03)/(x*(2.43*x+.59)+.14));
    return lerp(t,shoulder,.47);
}
float4 finishPS(Sp i):SV_Target{
    float3 c=Image.SampleLevel(Edge,i.uv,0).rgb;
    float3 b=Bloom.SampleLevel(Edge,i.uv,0).rgb;
    float4 a=AO.SampleLevel(Edge,i.uv,0);
    float2 u=i.uv-.5;
    float3 v=normalize(screenRay(i.uv));
    c*=a.x;
    float3 fog=0;
    [branch] if(Sun.w>13)fog=columnFog(i.uv,screenRay(i.uv),c);
    c=atmosphere(c,v,fog);
    c+=b*.071;
    c*=Fwd.w>.5?1.128:1.17-.34*dot(u,u);
    c=film(max(c,0));
    c=lerp(luma(c).xxx,c,1.007);
    c=c*(.919+.14*smoothstep(.041,.68,luma(c)));
    c=pow(saturate(c),1./2.2);
    c+=float3(.005,.008,.019)*(1-c);
    return float4(saturate(c),1);
}
float3 resampleHistory(float2 p) {
    // Five bilinear taps approximate the centre and lobes of a Catmull-Rom
    // reconstruction. Retain high spatial frequencies during a very slow turn.
    float2 location=p*Pixel.zw;
    float2 centre=floor(location-.5)+.5;
    float2 f=location-centre;
    float2 l0=-.5*f*(1-f)*(1-f);
    float2 l3=-.5*f*f*(1-f);
    float2 l2=f*(.5+f*(2-1.5*f));
    float2 pair=1-l0-l3;
    float2 mid=centre+l2/pair;
    float3 color=Accum.SampleLevel(Edge,mid*Pixel.xy,0).rgb*(pair.x*pair.y);
    color+=Accum.SampleLevel(Edge,float2(centre.x-1,mid.y)*Pixel.xy,0).rgb*(l0.x*pair.y);
    color+=Accum.SampleLevel(Edge,float2(centre.x+2,mid.y)*Pixel.xy,0).rgb*(l3.x*pair.y);
    color+=Accum.SampleLevel(Edge,float2(mid.x,centre.y-1)*Pixel.xy,0).rgb*(pair.x*l0.y);
    color+=Accum.SampleLevel(Edge,float2(mid.x,centre.y+2)*Pixel.xy,0).rgb*(pair.x*l3.y);
    return color/(1-(l0.x+l3.x)*(l0.y+l3.y));
}
Texture2D<float2> Velocity:register(t42);
float4 taaPS(Sp i):SV_Target{
    float2 uv=i.uv;
    float3 current=Image.SampleLevel(Edge,uv,0).rgb;
    float a=Depth.Load(int3(i.pos.xy,0));
    // Reproject between unjittered pixel centres. Accum always represents a
    // resolved image in logical screen coordinates, not the last jittered sample.
    float2 q=uv*float2(2,-2)+float2(-1,1);
    float3 r=Fwd.xyz+Right.xyz*(q.x*Right.w)+Up.xyz*(q.y*Up.w)+(Eye.xyz-LastEye.xyz)*(a/NEAR);
    float z=dot(r,LastFwd.xyz);
    float2 previous=float2(dot(r,LastRight.xyz)/LastRight.w,dot(r,LastUp.xyz)/LastUp.w)/max(.001,z);
    previous=previous*float2(.5,-.5)+.5;
    float2 actor=Velocity.Load(int3(i.pos.xy,0));
    bool moving=any(actor!=0);
    if(actor.x>5000)actor=0;
    previous+=actor*Pixel.xy;
    // Signed FP16 history depth identifies an animated surface. Reserve
    // its four lowest mantissa bits for residual movement. On slow, almost
    // subpixel silhouettes, jitter alone should not invalidate history.
    // Depth quantization stays under 1.6%, below the 3.3% rejection ramp.
    float activity=Mode.y>.5?1:smoothstep(.018,.592,length(actor));
    uint depthBits=(f32tof16(128*a)&0x7ff0u)|(uint)(15*activity+.5);
    float owner=moving?-f16tof32(depthBits):128*a;
    if(Mode.y>.5 || max(abs(previous.x-.5),abs(previous.y-.5))>=.5 || z<=0)return float4(current,owner);
    float last=Accum.Load(int3(previous*Pixel.zw,0)).a;
    float3 avg=0,lo=current,hi=current;
    [unroll]for(int k=0;k<4;k++){
        float2 shift=(k<2?float2(0,k*2-1):float2(k*2-5,0))*Pixel.xy;
        float3 t=Image.SampleLevel(Edge,uv+shift,0).rgb;
        lo=min(lo,t);hi=max(hi,t);
        avg+=t*.25;
    }
    float motion=length((uv-previous)*Pixel.zw);
    float3 old=resampleHistory(previous);
    // A quiet camera can integrate the full jitter pattern. During a turn
    // take the regular depth-aware path, even if the camera rotates slowly.
    float steady=1-smoothstep(.006,.285,motion);
    float relaxed=.17+.83*smoothstep(.035,.95,motion);
    float3 bounded=clamp(old,lo-.011,hi+.011);
    // Accept a still silhouette at subpixel contrast, reject stale high-contrast
    // history as gulls, drifting leaves and foreground edges uncover the sky.
    float changed=smoothstep(.068,.231,peak3(abs(old-bounded)));
    float heightZ=Eye.y*a+screenRay(uv).y*NEAR;
    // For samples on the actual water plane this expression vanishes.
    // Reflection glints already change quickly and need longer integration.
    float nonwater=saturate(abs(heightZ)*30000);
    relaxed=max(relaxed,lerp(.19,a==0?.958:.68,nonwater)*changed);
    // Differentiate an uncovered surface from ordinary edge jitter.
    // Sky with locally constant colour should never carry feather trails.
    bool wasMoving=last<0;
    float z0=abs(last)*z;
    float z1=128*a;
    float depthChange=smoothstep(.033,.42,abs(z0-z1)/max(.000001,max(z1,z0)));
    float bareSky=(a==0)?1-smoothstep(.019,.126,peak3(hi-lo)):0;
    float outside=peak3(abs(old-current));
    float discardOld=max((moving!=wasMoving)?1.:0.,(moving||wasMoving)?depthChange:0.);
    float priorMotion=wasMoving?(f32tof16(abs(last))&15u)*(1./15):0;
    discardOld*=max(activity,priorMotion);
    discardOld=max(discardOld,(1-steady)*bareSky*smoothstep(.008,.037,outside));
    relaxed=lerp(relaxed,.012,steady);
    // Limit faint traces of distant tips moving rapidly over smooth sky.
    // Preserve static structure wherever samples still see strong contrast.
    // Cap the correction in case a thin cable just left the sampling footprint.
    float quiet=smoothstep(.044,.008,peak3(hi-lo))*bareSky;
    relaxed=max(relaxed,quiet*smoothstep(.004,.018,outside)*min(1,.033/max(.001,outside)));
    float3 limit=lerp(bounded,clamp(old,lo-.002,hi+.002),quiet);
    old=lerp(old,limit,relaxed);
    float diff=abs(luma(old)-luma(current));
    float movement=smoothstep(.14,8,motion);
    float feedback=lerp(.894,.759,movement)-.16*movement*smoothstep(.24,.66,diff);
    float3 local=saturate(current+.17*(current-avg));
    feedback=lerp(feedback,min(.952,Mode.w/(Mode.w+1)),steady);
    if(moving){
        float rapid=smoothstep(1.4,7.8,length(actor));
        feedback=lerp(max(.812,feedback),.302,rapid);
    }
    feedback*=1-discardOld;
    // A high-pass filter in empty sky would remember a bright fringe
    // created by an adjacent wing, whose own velocity is a pixel away.
    if(a==0||moving)local=current;
    float3 c=lerp(local,old,feedback);
    return float4(saturate(c),owner);
}
