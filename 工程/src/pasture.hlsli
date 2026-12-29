// A single soil/snow/humidity boundary follows the landscape. The dry mask is
// continuous and is not quantised to an integer texture layer.
Texture2D<float2> Track:register(t62);
Texture2D<float4> Transport:register(t34);
Texture2D<float4> DuneLight:register(t38);
Texture2D<float4> Slip:register(t56);
Texture2D<float4> Forage:register(t40);
Texture2D<float4> Sward:register(t53);
Texture2D<float2> Stubble:register(t54);
Texture2D<float4> Deposits:register(t44);
float4 windborne(float2 q){
    return Transport.SampleLevel(Edge,(q+float2(0,662))/960,0);
}
float4 stratum(float2 q,float id,float mip){
    return Surface.SampleLevel(Tile,float3(q,id),clamp(mip,0,9));
}
float2 basin(float2 q){
    return float2(dot(q,float2(.9335804,-.3583679)),dot(q,float2(-.3583679,-.9335804)));
}
void alluvium(float3 p,float d,float3 dx,float3 dy,inout float3 n,inout float3 albedo,
        inout float grass,inout float sand,inout float occ,inout float rough,inout float shine,inout float3 emission){
    float east=smoothstep(51,118,p.x)*smoothstep(999,587,p.x);
    grass=east*smoothstep(-29,48,p.z)*smoothstep(1.45,.68,p.z/max(p.x,1))*(1-sand);
    float coast=smoothstep(3.9,-.23,p.y);
    float2 gs=p.xz+float2(p.y*.11,p.y*.26);
    float mip=log2(max(.14,d*.015));
    float3 stria=Vapor.SampleLevel(Tile,p*float3(.0061,.0048,.0039),0).yzw-.5;
    float3 grain=Vapor.SampleLevel(Tile,p*float3(.021,.017,.029),0).wxy-.5;
    float2 q=float2(dot(gs,float2(.944,.33)),dot(gs,float2(-.33,.944)));
    float4 ground=stratum((q+stria.zy*2.22)/40.3,0,mip+.23);
    float4 fine=stratum((gs+grain.xy*.67)/13.87,17,mip+1.26);
    float4 scree=stratum((q+stria.xz*4.72)/25.61,16,mip+.84);
    float4 chips=stratum(gs/9+grain.xz*.14,22,mip+1.88);
    float mixed=ground.a-.5+.81*stria.x+.43*stria.z+.49*grain.z+.7*(scree.r-.5);
    float t=smoothstep(-.14,.31,mixed);
    float old=sand;
    sand=saturate(sand+mixed*1.72*sand*(1-sand));
    // The exposed riverbed has a wet fringe and a lighter, rough upper edge.
    float bar=smoothstep(2.45,.11,p.y+mixed*2.63+.42*grain.y);
    float wet=smoothstep(.74,.046,p.y+.28*mixed+.61*(chips.r-.5));
    float fan=4*sand*(1-sand);
    float pebble=saturate((.79*fan+.48*grass)*t+smoothstep(.92,.71,n.y)*(1-sand)*.62);
    float l=.63*(ground.r-.5)+1.11*(fine.r-.5)+.72*stria.z+.48*grain.x;
    float3 fern=lerp(float3(.294,.426,.195),float3(.764,.753,.32),t);
    float3 crop=lerp(albedo,fern,.64)*clamp(.98+.94*l,.63,1.32);
    crop*=lerp(float3(.88,.948,.826),float3(1.156,1.08,.92),smoothstep(-.22,.27,stria.x+fine.r-.49));
    albedo=lerp(albedo,crop,grass);
    float3 gravel=lerp(float3(.331,.325,.274),float3(.691,.572,.375),saturate(.51+stria.z+grain.y+sand*.286));
    gravel*=clamp(1+1.81*(scree.r-.5)+1.17*(chips.r-.5),.25,1.46);
    albedo=lerp(albedo,gravel,pebble);
    albedo=lerp(albedo,float3(.821,.618,.398),saturate((sand-old)*1.96));
    float2 normalMap=lerp(fine.gb-.5,scree.gb-.5,pebble);
    n=normalize(n+float3(normalMap.x*.86,0,normalMap.y*.86)*(1-sand)*(.4+grass+bar));
    occ*=1-(.19*saturate(-l*3.22)+.092*t)*(grass+pebble*.53);
    [branch] if(p.x>62&&p.x<631&&p.z>-138&&p.z<382){
        float2 ds=float2(dot(p.xz,float2(.920505,.390731)),dot(p.xz,float2(.390731,-.920505)));
        float4 bed=Forage.SampleLevel(Edge,(ds.yx+float2(256,-64))/512,max(.0,mip-1.73));
        float sward=bed.a*(1-sand);
        [branch] if(sward>.001){
            // Moving specular bands on grass use two wind scales. Advect only
            // the sheen. Roots and the routes worn in the soil remain still.
            float2 local=ds+stria.zy*2.31+grain.xz*.29;
            float2 breeze=local-float2(.994,-.218)*Eye.w*2.11;
            float gust=Noise.SampleLevel(Tile,breeze*float2(.0042,.0026),1.19).b;
            float shiver=Noise.SampleLevel(Tile,breeze*float2(.017,.0059)+.041*gust,mip+.46).r;
            float wind=smoothstep(.483,.662,.61*gust+.39*shiver);
            float4 leaflet=stratum(local*.0731,39,mip+1.64);
            float4 blades=stratum(float2(local.y+.72*local.x,local.x-.64*local.y)*.0844,41,mip+1.21);
            float4 dirt=stratum(local*.131,40,mip+1.39);
            float wear=bed.r*(1.14+.66*(leaflet.r-.5)+.44*grain.x);
            float trail=smoothstep(.112,.79,wear);
            float yellow=saturate(1.14-bed.b+.36*grain.y+.44*(ground.r-.5));
            float3 turf=lerp(float3(.333,.524,.218),float3(.766,.756,.317),yellow);
            float stem=.89*(leaflet.r-.5)+.58*(blades.r-.5)+.392*(ground.r-.5);
            float var=saturate(.48+.77*stria.z+.68*grain.z+.61*stem);
            turf*=clamp(.961+.69*stem+.261*(bed.g-.5)+.201*(var-.5),.56,1.35);
            turf*=lerp(float3(.866,.946,.971),float3(1.146,1.087,.893),saturate(.338+.518*wind+.479*(bed.g-.36)));
            float soilTexture=clamp(.97+1.36*(dirt.r-.5)+.35*grain.x,.51,1.376);
            float3 soil=lerp(float3(.439,.377,.197),float3(.793,.612,.39),smoothstep(.12,1,wear))*soilTexture;
            // The full patch is sampled once across the valley. The only
            // large-scale features in the field are the real paths in bed.r.
            float2 terrainUV=(float2(ds.y,-ds.x)+float2(164,397.68))/327.68;
            float2 bound=min(terrainUV,1-terrainUV);
            float useGrass=smoothstep(.003,.138,min(bound.x,bound.y));
            float2 axisD=float2(-.920505,-.390731);
            float2 axisS=float2(.390731,-.920505);
            float2 ux=float2(dot(dx.xz,axisS),dot(dx.xz,axisD));
            float2 uy=float2(dot(dy.xz,axisS),dot(dy.xz,axisD));
            float4 alpine=Sward.SampleGrad(Wrap,terrainUV,ux/357,uy/357);
            float localGreen=alpine.a-.5,detail=alpine.r-.5;
            float2 shadeData=Stubble.SampleLevel(Edge,(ds.yx+float2(160,-64))/320,max(.0,mip-1.52));
            float underbody=shadeData.r*sward;
            emission+=float3(.441,.177,.037)*shadeData.g*shadeData.g*(.85+.52*stem);
            float relief=sward*useGrass;
            occ*=1-.474*underbody;
            turf*=1-.156*underbody;
            float2 slopeFine=(alpine.g-.5)*axisS-(alpine.b-.5)*axisD;
            n=normalize(n+float3(slopeFine.x,0,slopeFine.y)*(.366*relief));
            turf*=1+useGrass*(.607*detail+float3(-.371,-.101,-.112)*localGreen);
            soil*=1+useGrass*.413*detail;
            turf=lerp(turf,soil,trail*.873);
            albedo=lerp(albedo,turf,sward*.781);
            float2 df=lerp(leaflet.gb-.5,dirt.gb-.5,trail);
            n=normalize(n+float3(df.x,.09*(gust-.5),df.y)*(.38*sward));
            grass=max(grass,sward*(1-.84*trail));
            occ*=1-.067*sward*(1-bed.g);
            rough=lerp(rough,.779,sward);shine=lerp(shine,.064,sward);
        }
    }
    if(sand>.01){
        float2 down=float2(dot(gs,float2(.799,.601)),dot(gs,float2(-.601,.799)));
        float2 b=basin(p.xz);
        float4 sandTex=stratum((down+stria.xy*1.88)*float2(.027,.035),18,mip+.274);
        float4 ripple=stratum((down+grain.zy*.25)*float2(.071,.125),10,mip+1.89);
        float4 exposure=windborne(p.xz);
        float2 frame=down+(grain.zy*.192+stria.xy*.495);
        float arg=frame.x*11.87+4.17*sin(frame.y*.37+.23*frame.x)+6.33*stria.x+grain.y;
        float secondary=frame.x*8.757+frame.y*5.678+stria.z*4.313;
        float crest=exposure.g;
        float broad=exposure.b*2-1;
        float limit=smoothstep(.337,.035,max(length(dx.xz),length(dy.xz)));
        float patches=smoothstep(-.291,.38,stria.z+grain.x+stria.x*.49);
        float wave=(.492+.529*patches)*limit*lerp(sin(arg),sin(secondary),patches);
        float2 along=float2(.446*down.x+.895*down.y,-.895*down.x+.446*down.y);
        float trail=Noise.SampleLevel(Tile,(along+1.22*stria.xz)*float2(.0131,.0741),mip+.823).a;
        float sweep=sin(frame.x*.337+frame.y*.564+stria.z*3.16+grain.x)*.21+trail;
        float terrace=smoothstep(-.09,.579,.51*stria.x+.31*stria.z+.51*grain.x+.73*grain.z+.48*(sweep-.5));
        float duneWind=exp2(-sq((sweep-.67)*7.3))*(.15+.85*crest);
        float wind=.064*wave+1.31*(sandTex.r-.5)+.712*(ripple.r-.5)+.421*stria.x+.212*grain.y+.119*terrace+.067*exposure.a*broad;
        float3 col=lerp(float3(.724,.436,.265),float3(.994,.772,.477),saturate(.56+.51*stria.z+.347*grain.x));
        col*=clamp(.981+.49*wind,.726,1.235);
        col*=lerp(float3(.923,.931,.962),float3(1.051,1.024,.96),saturate(.47+stria.x+grain.z+sandTex.r-.5+.145*terrace));
        float duneSoft=smoothstep(242,348,b.x);
        // A slip face receives cleaner quartz than the gravel above the caravan.
        float3 quartz=float3(.995,.725,.463)*(.961+.232*wind+.071*(sweep-.5));
        quartz*=lerp(float3(1,.977,.932),float3(1,1.036,1.057),saturate(.5+stria.x+.34*grain.y));
        col=lerp(col,quartz,duneSoft);
        col+=float3(.023,.019,.012)*duneWind;
        col=lerp(col,float3(1,.843,.557),crest*.162);
        occ*=1-.07*exposure.a*saturate(-broad*1.46);
        float shift=b.x-(150+9.24*sin(b.y*.065)+b.y*.245+1.24*sin(b.y*.184));
        float path=smoothstep(-76,-31,b.y)*smoothstep(103,38,b.y);
        float track=path*smoothstep(3.32,.236,abs(shift+grain.y*2.58+stria.x));
        col*=1-.117*track;
        float2 heel=(b-float2(128,-64))/float2(48,144);
        [branch]if(all(heel>0)&&all(heel<1)){
            float2 stepField=Track.SampleGrad(Wrap,heel,basin(dx.xz)/float2(48,144),basin(dy.xz)/float2(48,144));
            col*=clamp(1.0+.958*(stepField.x-.50196)-.392*stepField.y,.49,1.31);
            occ*=1-.372*stepField.y;
        }
        albedo=lerp(albedo,col,smoothstep(.44,1,sand)*(.87+.122*duneSoft));
        float2 dune=(sandTex.gb-.5)*.189+(ripple.gb-float2(.447,.556))*.139+float2(.027,.015)*wave;
        n=normalize(n+float3(dune.x,0,dune.y)*sand*(1-.56*duneSoft));
        // Date groves along Crescent Spring. Earth retains moisture a few
        // metres inland. A fading ochre path leads to the stairs.
        float spring=smoothstep(131,184,b.x)*smoothstep(342,311,b.x)*smoothstep(126,83,abs(b.y));
        float living=spring*smoothstep(6.22,1.15,p.y+mixed*4.78)*smoothstep(3.4,9.59,abs(b.y+1)+max(0,241-b.x));
        float3 marsh=lerp(float3(.253,.33,.154),float3(.738,.642,.343),t);
        albedo=lerp(albedo,marsh*(1+.713*l),living*.9);
        sand*=1-.69*living;
    }
    [branch] if(p.x>80&&p.x<592&&abs(p.z)<128){
        // The upland runoff converges along channels. At the margin of the
        // pasture the same old washes carry a longer band of yellow grass.
        float2 loc=(p.xz-float2(80,-128))/float2(512,256);
        float4 basinSoil=Deposits.SampleLevel(Edge,loc,max(.0,mip-2.9));
        [branch] if(basinSoil.a>.002){
            float hill=smoothstep(273,381,p.x);
            float2 groundUV=float2(1.16*gs.y+.381*gs.x,.96*gs.x-.76*gs.y)+.65*grain.yz+2.7*stria.zx;
            float4 banks=stratum(groundUV*.0324,43,mip+1.19);
            float4 fines=stratum((gs+.42*grain.xz)*.087,44,mip+2.32);
            float4 bunch=stratum(groundUV*.066,45,mip+1.83);
            float4 flakes=stratum(groundUV*.0239+.112*stria.xy,46,mip+.94);
            float run=basinSoil.b;
            float leach=basinSoil.r;
            float shadow=1-smoothstep(.063,.486,basinSoil.g);
            float grit=saturate((basinSoil.g-.325)*1.4815)-.5;
            float stone=smoothstep(.215,.816,.62*run+.54*leach+.432*grain.z+.281*stria.y+.62*(banks.r-.5));
            float bed=smoothstep(.099,.75,leach+.61*run+.27*stria.z+.52*grit);
            float mixSand=saturate(sand+.198*grain.x);
            float exposure=smoothstep(.99,.681,n.y+.13*grain.y);
            float heat=saturate(.061+mixSand*.874-.363*run+.348*stria.x-.341*grit);
            float sod=saturate(.679+.82*run+.321*grain.y+.614*stria.y-.782*mixSand-.429*hill);
            float3 dryTurf=lerp(float3(.335,.405,.191),float3(.927,.791,.402),heat);
            dryTurf*=clamp(1+.87*(bunch.r-.5)+1.21*(fines.r-.5)+.314*stria.y,.51,1.32);
            float ledge=saturate(.51*stone+.71*exposure+.47*hill);
            float4 gritTex=lerp(fines,lerp(banks,flakes,exposure*.81),ledge);
            float3 fanSoil=lerp(float3(.492,.394,.271),float3(.881,.694,.467),saturate(.37+.54*heat+.28*bed-.371*exposure+.346*grain.z));
            fanSoil*=lerp(float3(1,.924,.88),float3(.909,1,1.091),bed);
            fanSoil*=clamp(.984+1.93*(gritTex.r-.5)+.552*grit+.31*grain.y+.289*stria.z,.424,1.316);
            float weight=saturate((.584+.317*bed+.139*hill+.145*grain.z)*basinSoil.a);
            float3 shingle=lerp(fanSoil,dryTurf,sod*(1-stone*.869));
            float buff=smoothstep(.38,.76,.37+leach*.49+.224*stria.z-.31*grain.y+.43*grit);
            float duneToe=smoothstep(.11,.893,hill)*smoothstep(.39,.861,mixSand+.173*stria.y+.17*grain.z);
            shingle*=lerp(float3(1,.956,.894),float3(1.124,1.071,1.041),buff);
            weight*=1-.268*duneToe;
            float crag=hill*exposure;
            float3 outface=abs(n);outface*=outface;outface*=outface;
            outface/=dot(outface,1);
            float2 slit0=float2(p.z,-p.y+p.x*.17)+.86*grain.xz+1.23*stria.xz;
            float2 slit1=float2(p.x,-p.y-p.z*.28)+.86*grain.yz+1.11*stria.xz;
            float4 cracks=stratum(slit0/float2(32,21),14,mip+.97)*outface.x
                         +stratum(slit1/float2(39,30),15,mip+.83)*outface.z+gritTex*outface.y;
            float chip=.39*(flakes.r-.5)+1.61*(cracks.r-.5)+.48*(banks.r-.5)+.446*grain.z;
            float3 dust=lerp(float3(.37,.269,.218),float3(.889,.647,.476),
                    smoothstep(-.294,.49,chip+.16*leach+.54*grit+.49*stria.y));
            shingle=lerp(shingle,dust*clamp(.984+chip*.83,.55,1.456),crag*.931);
            gritTex=lerp(gritTex,cracks,crag);
            occ*=1-.173*crag*saturate(.64-2.45*chip);
            albedo=lerp(albedo,shingle,weight);
            float2 tilt=(gritTex.gb-.5)*(.73+.49*exposure)+.218*(bunch.gb-.5);
            n=normalize(n+float3(tilt.x,0,tilt.y)*weight);
            sand=lerp(sand,saturate(.519*heat+.251*bed-.235*sod),weight);
            float shade=shadow*smoothstep(.005,.22,basinSoil.a)*(1-.581*hill);
            occ*=1-weight*(.046+.079*stone)-.278*shade;
            albedo*=1-.213*shade;
        }
    }
    float3 bank=lerp(float3(.536,.471,.374),float3(.876,.694,.458),sand);
    bank*=clamp(1+1.82*(scree.r-.5)+1.33*(chips.r-.5)+.48*stria.x,.52,1.28);
    albedo=lerp(albedo,bank,bar*(.968-.36*grass));
    albedo*=1-.344*wet;
    rough=lerp(.839,.316,wet);shine=lerp(.023,.17,wet);
    n=normalize(n+float3(scree.g-.5,.027,scree.b-.5)*bar*.92);
}

