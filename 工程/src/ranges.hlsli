// Extra real-world relief. All layers share camera, sun and depth with the valley.
// Ranges have no language- or direction-dependent runtime switching.
Texture2DArray<float4> Geology:register(t20);
Texture2DArray<float> Outcrop:register(t21);
Texture2D<float> RootShade:register(t47);
Texture2D<float4> Gilding:register(t55);
Texture2D<float4> Foothill:register(t57);
// A common material at the physical intersection between two surveyed
// heightfields. No material selection from eye direction or camera altitude.
float3 whereSandMeetsHill(float3 p,float3 source,float cloud){
    float2 uv=(p.xz+float2(-294,845))/1280;
    float3 result=source;
    [branch] if(all(uv>.014) && all(uv<.986)){
        float4 mask=Foothill.SampleLevel(Edge,uv,.84);
        float amount=mask.r*smoothstep(23,6.,abs(p.y-360*mask.a));
        [branch] if(amount>=.003){
            float e=mask.g*2-1;
            float high=mask.b*2-1;
            float flow=p.z/max(p.x,1);
            float sand=smoothstep(.127,-.145,flow)*smoothstep(-.937,-.663,flow);
            float grain=Vapor.SampleLevel(Tile,p*float3(.004,.008,.005),0).z-.5;
            float4 stone=Surface.SampleLevel(Tile,float3((p.xz+p.y*float2(-.331,.52))/47,16),3.67);
            float veining=.198*(stone.r-.5)+.163*grain;
            float3 stoneTone=lerp(float3(.399,.331,.231),float3(.779,.572,.418),saturate(.52+.314*high+grain));
            float3 albedo=lerp(stoneTone,float3(.945,.687,.468),sand);
            float skylight=.782+.424*saturate(.49+e)+.148*high;
            float3 bounce=float3(.342,.219,.303)*skylight*(1+cloud*float3(.328,.258,.127));
            float3 sun=float3(1.821,.964,.36)*smoothstep(-.133,.363,e)*(.166+max(0,e));
            sun+=float3(.142,.062,.011)*saturate(.34+high);
            float3 sharedTint=albedo*albedo*(bounce+sun*(1+.497*cloud));
            result=lerp(source,sharedTint*(1+veining),amount);
        }
    }
    return result;
}
float3 rangeColor(uint m,float3 p,float2 uv,float2 tx,float2 ty,float d){
    float4 rock=Geology.SampleGrad(Edge,float3(uv,m-51),tx*.81,ty*.81);
    float signal=Outcrop.SampleGrad(Wrap,float3(uv,m-51),tx*.84,ty*.84);
    float resid=signal-Outcrop.SampleLevel(Edge,float3(uv,m-51),3.71);
    float2 o=rock.rg*2-1;
    float r2=dot(o,o);
    float3 n=float3(2*o.x,1-r2,2*o.y)/(1+r2);
    float ridge=rock.b*2-1;
    float occ=rock.w;
    float h=p.y;
    // Blend square metres on three local planes. The old oblique projection
    // stretched a single fissure across a whole side of the Himalayan massif.
    float3 blendAxes=n*n;blendAxes*=blendAxes;
    blendAxes/=max(.0001,blendAxes.x+blendAxes.y+blendAxes.z);
    float3 warp=Vapor.SampleLevel(Tile,p*float3(.00092,.00061,.00111),0).yzw-.5;
    float3 fissure=Vapor.SampleLevel(Tile,p*float3(.00457,.0027,.00421),0).wyz-.5;
    float3 local=p+warp*float3(24,17,19)+fissure*float3(6,4,6);
    float2 e=float2(local.z+.132*local.y,-local.y-.098*local.z);
    float2 f=float2(local.x-.176*local.y,-local.y-.093*local.x);
    float2 g=float2(.84*local.x-.542*local.z,.84*local.z+.542*local.x);
    float lod=clamp(log2(d*.00331*Up.w),.0,6.6);
    float4 cliffX=Surface.SampleLevel(Tile,float3(e/float2(77,125),12),lod);
    float4 cliffZ=Surface.SampleLevel(Tile,float3(f/float2(92,136),12),lod);
    float4 slope=Surface.SampleLevel(Tile,float3(g/123,15),lod);
    float4 t=cliffX*blendAxes.x+cliffZ*blendAxes.z+slope*blendAxes.y;
    float4 small=Surface.SampleLevel(Tile,float3((g+local.yy*float2(.22,-.42))/52,15),lod+1.17);
    float weather=.56*warp.x+.34*fissure.x+.117*warp.z;
    float variation=weather+(t.r-.5)*1.36+(small.r-.5)*.91+resid*.77;
    float3 bump=float3(cliffZ.g-.5,-(cliffZ.b-.5),0)*blendAxes.z+float3(0,-(cliffX.b-.5),cliffX.g-.5)*blendAxes.x;
    bump+=float3(slope.g-.5,0,slope.b-.5)*blendAxes.y+.467*float3(small.g-.5,fissure.y*.42,small.b-.5);
    float3 normal=normalize(n+bump*(.61+.374*(1-n.y)));
    if(m==54)normal=normalize(n+.11*bump);
    float shading=lighting(p,n);
    float side=dot(normal,Sun.xyz);
    float sky=saturate(.42+normal.y*.57);
    float3 ambient=lerp(float3(.064,.049,.056),float3(.176,.243,.368),sky);
    float3 sun=float3(1.52,.684,.271)*shading*max(.0,side+.012);
    float3 albedo=float3(.26,.26,.26);
    [branch] if(m==51||m==53){
        // A variable snow line and wind-scoured exposed ribs. The strongly
        // self-shadowed couloirs hold snow at lower elevations than the ridges.
        float iceLine=m==51?211:290;
        float depthSnow=signal*1.35+resid*.65;
        float catchment=h+(n.y-.53)*157+variation*94-ridge*33+(depthSnow-.42)*111
                     +19*saturate(-n.x)+14*fissure.y;
        float deep=smoothstep(iceLine-51,iceLine+77,h);
        float snow=smoothstep(iceLine-43,iceLine+38,catchment);
        float steep=smoothstep(.62,.15,normal.y+variation*.26-ridge*.046+.13*resid);
        snow*=1-steep*lerp(.973,.47,smoothstep(iceLine+99,iceLine+348,h));
        snow*=.36+.64*smoothstep(.091,.66,depthSnow+.21*smoothstep(431,611,h));
        float3 granite=lerp(float3(.091,.117,.175),float3(.415,.381,.371),saturate(.53+variation+ridge*.299));
        float3 ice=lerp(float3(.649,.764,.873),float3(.985,.988,.98),saturate(.72+variation+.27*ridge));
        float snowVein=smoothstep(-.132,.371,ridge-weather-.21*fissure.y);
        float shadowed=smoothstep(.27,.87,depthSnow)*smoothstep(.1,.87,normal.y);
        albedo=lerp(granite,ice,snow)*clamp(.986+resid*.78+.37*variation-.117*snowVein,.38,1.31);
        albedo+=float3(.013,.024,.061)*shadowed;
        float flank=saturate(dot(normal,float3(.922,.33,-.184)));
        float glow=smoothstep(iceLine+47,iceLine+227,h+ridge*47+variation*24);
        float west=pow(flank,.70)*(.47+.53*shading);
        float3 sunset=lerp(float3(1.54,.394,.081),float3(3.86,1.46,.409),flank);
        sun=lerp(sun*.42,sun*.41+sunset*west,glow);
        ambient=lerp(ambient,ambient*float3(.643,.734,.95),deep);
        ambient+=float3(.088,.135,.241)*snow*(1-.77*glow)+float3(.201,.052,.011)*glow*(.4+.6*flank);
        if(m==51){
            // At the very top the air is clear enough for the grazing sun to
            // reach the convex ice lips. The couloirs retain blue skylight.
            float crown=smoothstep(366,587,h+ridge*35+variation*36);
            float frost=smoothstep(.27,.818,snow+.14*ridge+.21*shadowed);
            float rim=smoothstep(.214,.844,flank)*(.619+.381*shading);
            float3 colour=lerp(float3(.611,.683,.877),float3(1.23,.625,.363),crown*.73*rim);
            sun*=lerp(1,colour,crown*.83);
            sun+=crown*(.382+.646*frost)*rim*float3(3.87,.986,.116);
            float3 reflected=reflect(normalize(p-Eye.xyz),normal);
            float flash=pow(saturate(dot(reflected,Sun.xyz)),42)*snow*shading;
            sun+=flash*float3(1.8,.634,.248);
            ambient*=float3(.714,.824,1.177);
            ambient+=float3(.034,.077,.158)*frost*(1-rim);
        }
        if(m==53){
            float green=smoothstep(303,140,h)*smoothstep(.37,.9,normal.y);
            albedo=lerp(albedo,float3(.371,.427,.277)*(.831+variation*.61),green);
        }
    } else if(m==54){
        // The measured ridge normal and four-angle sun horizon are tied to
        // the same survey coordinates as the silhouette. Distant silhouettes
        // of other ranges are still allowed to shadow these dunes.
        float2 at=(uv*1025-.5)/1024;
        float4 dune=Gilding.SampleLevel(Edge,(at*2047+.5)/2048,max(0,log2(d*Up.w*.00179)));
        float2 on=dune.rg*2-1;
        float u2=dot(on,on);
        float3 facet=float3(2*on.x,1-u2,2*on.y)/(1+u2);
        side=dot(facet,Sun.xyz);
        ridge=.59*ridge+.94*(dune.b*2-1);
        float w=Noise.SampleLevel(Tile,p.xz*.00176,1.4).z;
        float loose=smoothstep(-.22,.87,ridge);
        float lit=smoothstep(-.06,.16,side);
        float f=dune.w*lerp(.483,1,shading);
        float bloom=saturate(.71+.21*max(0,side)+.173*loose);
        albedo=lerp(float3(.815,.451,.279),float3(1,.786,.478),saturate(.413+w*.367+.14*ridge));
        sun=float3(2.77,1.408,.521)*f*lit*(.175+max(0,side));
        ambient=float3(.284,.196,.325)*(.657+.63*saturate(.55+side));
        ambient*=bloom;
        // Warm irradiance crosses the upper lip even for grazing incidence.
        sun+=float3(.393,.154,.047)*smoothstep(-.138,.203,side)*(.57+.43*f);
        sun+=float3(.481,.209,.061)*smoothstep(.17,.839,ridge)*(.646+.354*f);
        albedo*=1+.214*resid+.211*(signal-.5);
        occ=lerp(occ,1,.392);
    } else if(m==52){
        // Shallow shelves support dense cover. On the steeper faces the
        // moisture follows short, discontinuous fissures in weathered karst.
        float4 ashX=Surface.SampleLevel(Tile,float3(e/float2(27,83),13),lod+1.276);
        float4 ashZ=Surface.SampleLevel(Tile,float3(f/float2(36,106),13),lod+1.14);
        float4 flutes=ashX*blendAxes.x+ashZ*blendAxes.z+slope*blendAxes.y;
        float fringe=(flutes.r-.5)*.791+.47*fissure.z+.61*fissure.x;
        float lichen=.42+flutes.a*.4-.81*signal+.68*fringe-.35*variation;
        float cover=smoothstep(.126,.663,n.y+.38*lichen+.085*warp.y);
        float cracks=smoothstep(.347,.575,flutes.r+.117*ridge+.24*fissure.y);
        float3 chalk=lerp(float3(.252,.256,.244),float3(.618,.619,.594),cracks);
        chalk*=clamp(.927+variation*.927+resid*.64,.26,1.55);
        float3 foliage=lerp(float3(.109,.177,.146),float3(.333,.431,.239),saturate(.467+weather*1.17+fissure.x));
        foliage*=clamp(.934+variation*.78+resid*1.52-.247*fringe,.443,1.73);
        float2 groundUv=(p.xz+float2(2180,475))/float2(2048,1536);
        float patch=RootShade.SampleLevel(Edge,groundUv,clamp(log2(d*Up.w*.0038),0,5));
        float gate=smoothstep(0,.047,min(min(groundUv.x,groundUv.y),min(1-groundUv.x,1-groundUv.y)));
        patch*=gate;
        float bed=smoothstep(.083,.517,patch+.051*variation+.072*fringe);
        cover=max(cover,bed*.711);
        albedo=lerp(chalk,foliage,cover);
        occ*=1-.372*patch;
        sun*=1-.268*patch;
        sun*=lerp(.69,.43,cover);
        ambient*=float3(.713,.902,1.019);
        ambient+=float3(.029,.043,.026)*cover;
        occ*=.783+.217*smoothstep(.211,.652,flutes.r+.24*cover);
    } else {
        float2 macro=p.xz*.00231;
        float w=Noise.SampleLevel(Tile,macro,1.9).z;
        float forest=saturate((n.y-.326)*1.61+.553+w*.18+variation*.48);
        float3 scrub=lerp(float3(.087,.193,.181),float3(.325,.426,.253),saturate(w*1.02+.66*variation));
        if(m==55)scrub=lerp(float3(.195,.219,.14),float3(.74,.334,.117),smoothstep(.31,.78,w+.37*variation));
        albedo=lerp(float3(.442,.421,.382)*(.9+variation*.83),scrub,forest);
        albedo*=clamp(.91+resid*1.27+variation*.73,.36,1.54);
        sun*=.46;
        sun+=float3(.087,.063,.029)*shading*forest;
        ambient*=float3(.742,1,1.11);
    }
    float shade=(.97+.16*ridge)*(.42+.58*occ);
    float gaps=passingShade(p);
    sun*=1+gaps*(m==54?.487:.824);
    ambient*=1+gaps*float3(.328,.258,.127);
    float3 result=albedo*albedo*(ambient*shade*shade+sun*shade);
    if(m==53||m==54||m==55)result=whereSandMeetsHill(p,result,gaps);
    return result;
}

