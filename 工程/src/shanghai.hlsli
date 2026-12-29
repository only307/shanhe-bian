// Camera-relative reflections are sampled from four independent captures of
// the actual skyline. Analytic room intersections below use the local window
// lattice. No background plate or city photograph is sampled.
TextureCubeArray<float> CityDepth:register(t50);
Texture2DArray<float4> Office:register(t49);
TextureCubeArray<float4> Pudong:register(t35);
float resident(int2 p){return Noise.Load(int3(p&511,0)).a;}
float3 urbanProbe(float3 p,float3 reflected,float layer,float lod,bool mirror){
    // Move the sampled ray to a volume centred on the neighbourhood. This
    // compensates for reflected objects moving down the glazing on high floors.
    const float4 centers[4]={float4(-175,142,-782,324),float4(-500,199,-1063,392),
                            float4(-639,161,-978,385),float4(-356,138,-946,398)};
    float4 c=centers[(uint)layer];
    float3 look=normalize(reflected*c.w+clamp(p-c.xyz,-257,262));
    float3 radiance;
    [branch] if(!mirror){
        // Reproject to actual foreground geometry instead of sliding the sky
        // with the near towers. Limit the correction outside the local block.
        float3 q=p-c.xyz;
        float correction=1-smoothstep(.276,.826,length(q.xz)/c.w);
        [unroll] for(int j=0;j<2;j++){
            float inverse=CityDepth.SampleLevel(Edge,float4(look,layer),0)*peak3(abs(look))/NEAR;
            float invRay=inverse*saturate(dot(look,reflected))/max(.47,1-dot(q,look)*inverse);
            float3 shift=normalize(reflected+q*min(invRay,.008));
            float rate=j==0?.567:.391;
            look=normalize(lerp(look,shift,rate*correction));
        }
        radiance=Pudong.SampleLevel(Edge,float4(look,layer),lod).rgb;
    }
    else radiance=lerp(float3(.036,.054,.095),float3(.439,.317,.417),smoothstep(-.41,.37,look.y));
    float3 vault=lerp(float3(.083,.078,.099),float3(.133,.217,.43),smoothstep(-.096,.52,look.y));
    return lerp(vault,min(radiance,4),.876);
}
// One window maps into one curtain-wall bay. The left/right walls, ceiling,
// slab and backplane are evaluated implicitly so parallax is continuous.
float room(float2 local,float3 v,float3 n,float2 pixel,float seed){
    float3 side=normalize(float3(n.z,0,-n.x));
    float2 slope=float2(dot(side,v)*1.57,v.y)/max(.062,abs(dot(v,n)));
    float2 span=lerp(local,1-local,step(0,slope));
    float2 reach=span/max(abs(slope),.0004);
    float back=.741+seed*.574;
    float dist=min(min(reach.x,reach.y),back);
    float2 q=local+slope*dist;
    float ceiling=step(reach.y,min(reach.x,back))*step(0,slope.y);
    float wall=step(reach.x,min(reach.y,back));
    float lum=.473+.291*smoothstep(.05,.78,q.y)+.51*ceiling-.219*wall;
    float w=max(pixel.x,pixel.y);
    float panel=smoothstep(.229+w,.109,abs(frac(q.x*1.6+seed)-.5))*smoothstep(.763,.974,q.y);
    lum+=panel*.664+.399*ceiling*step(.53,frac(dist*2));
    float blind=smoothstep(.04,.07,abs(frac(local.y*6)-.5));
    lum*=lerp(1,.81+.16*blind,smoothstep(.62,.783,seed));
    lum*=.44+.56*smoothstep(.064,.39,local.y+.16*seed);
    return lerp(lum,.734,smoothstep(.14,.71,w));
}
void glassCity(uint m,float3 p,float3 v,float3 n,float2 uv,float2 tx,float2 ty,float upward,float4 color,
               bool mirror,inout float3 albedo,inout float3 emission,inout float shine,inout float rough){
    bool pearl=m==205;
    bool leader=m==198||pearl||m==201||m==204;
    bool masonry=m==202;
    float layer=m==198?1:m==201?2:m==204?3:0;
    int2 tile=(int2)floor(uv);
    int2 seed=(int2)floor(color.rg*337+float2(71,119));
    if(leader)seed=int2(15*layer+55,31*layer+49);
    float city=resident(seed*3);
    float level=resident(int2(seed.x+16,tile.y+seed.y));
    float section=resident(seed+int2(floor(tile.x/3.07),tile.y));
    float suite=resident(seed*7+int2(floor(tile.x/5.),floor(tile.y*.498)));
    float personal=resident(tile+seed*2);
    float temp=resident(seed*11+int2(floor(tile.x/4.033),tile.y));
    float2 loc=frac(uv);
    float2 width=max(abs(tx)+abs(ty),.001);
    float2 margin=leader?float2(.038,.082):lerp(float2(.127,.213),float2(.069,.108),city);
    if(masonry)margin=float2(.181,.193);
    if(pearl)margin=float2(.056,.087);
    float2 opening=saturate((min(loc,1-loc)-margin)/width+.5);
    float2 avg=(1-2*margin);
    opening=lerp(opening,avg,saturate(width-.36));
    float glass=opening.x*opening.y;
    float3 base=color.rgb;
    float3 side=normalize(float3(n.z,0,-n.x));
    float cell=personal-.5;
    float3 varied=normalize(n+side*cell*.031+float3(0,section-.5,0)*.033);
    float3 eyeRay=reflect(v,varied);
    if(!leader)layer=saturate((p.y-49)*.009)>city?3:0;
    float3 bounce=urbanProbe(p,eyeRay,layer,leader?1.06:1.94,mirror);
    float horizon=smoothstep(.064,.431,eyeRay.y);
    float angle=1-abs(dot(v,n));
    float energy=.48*section+.331*level+.149*personal+.192*suite;
    float gate=lerp(.738,.549,color.a);
    if(m==198)gate=.671;
    float lit=smoothstep(gate-.021,gate+.047,energy);
    float golden=smoothstep(.238,.736,temp+.242*city-.068);
    if(m==204||masonry)golden=.94;
    if(m==198||m==201)golden*=.723;
    float3 tint=lerp(float3(.477,.74,1),float3(1,.542,.201),golden);
    tint+=float3(.14,.186,.132)*suite;
    // Resolve the direction of increasing height even for patches whose
    // original v points down. Shift lamps behind glass but keep slats near
    // the pane. Explicit gradients keep neighbouring suites out of the mip.
    float2 levelUV=float2(loc.x,upward>0?loc.y:1-loc.y);
    float depth=room(levelUV,v,n,width,personal);
    float3 unitSight=float3(dot(v,side),v.y,-dot(v,n));
    float2 interior=saturate((levelUV-margin)/avg);
    float2 lateral=unitSight.xy/max(unitSight.z,.39)*float2(.098,.147);
    float2 address=interior+lateral;
    address.y=1-address.y;
    float variant=min(15,floor(resident(seed*9+tile)*16));
    float4 bay=Office.SampleGrad(Edge,float3(address,variant),tx/avg,ty/avg);
    float darkFrame=smoothstep(.128,.692,max(width.x,width.y));
    float3 radiant=bay.rgb*float3(3.48,4.17,5.31);
    float3 interiorLight=lerp(depth.xxx,radiant,(leader?.61:.72)*(1-darkFrame*.41));
    float busy=(.224+.99*suite)*(.487+.83*personal);
    float level0=saturate((p.y-23)*.01);
    float luminous=(.153+.94*color.a)*busy*(.947+.062*sin(7.2*level+Eye.w*.179));
    float3 window=tint*lit*luminous*interiorLight;
    if(pearl)window=tint*depth*(.159+lit*.591+.113*personal);
    if(masonry)window+=float3(.496,.247,.073)*depth;
    float3 transmission=lerp(float3(.77,.796,.901),float3(.487,.753,.982),smoothstep(.056,.291,base.b-base.r));
    if(m==204)transmission=float3(.987,.828,.785);
    float reflectance=(.104+.122*angle+.23*angle*angle+.203*level0)*(.71+.43*city);
    if(leader)reflectance+=m==204?.128:.211;
    else reflectance*=.691+.297*city;
    float3 reflection=bounce*transmission*reflectance*(.932+personal*.119);
    reflection*=.61+.77*bay.a;
    // Each unit has a continuous tinted glass panel, interrupted by the
    // aluminium sill. Reflection persists across the unlit floors.
    reflection*=lerp(.123,1,glass)*(.98-.594*lit);
    float3 structure=lerp(float3(.477,.487,.508),base,.74);
    float3 pane=lerp(base,float3(.133,.194,.246),.563)*(.573+.231*level+.119*personal);
    albedo=lerp(structure,pane,glass);
    if(m==204||m==201){
        float rail=smoothstep(.117+width.x*.16,.027,abs(frac(uv.x*.52)-.5));
        albedo+=rail*.12;
        window+=rail*(m==204?float3(.346,.172,.054):float3(.044,.137,.24));
    }
    if(masonry)albedo=lerp(base,pane,glass);
    if(m==198){
        float band=1-smoothstep(.14,.66,abs(frac((uv.y+.16)/16)-.5)*16);
        window+=float3(.074,.162,.217)*band;
    }
    emission=reflection+glass*window;
    rough=.17;shine=.048;
}
// Fritted rose glass, individual panes and the cool underside of each globe.
void pearlGlass(float3 p,float3 v,float3 n,float2 uv,float2 tx,float2 ty,bool mirror,
               inout float3 albedo,inout float3 emission,inout float shine,inout float rough){
    float2 cell=frac(uv);
    float2 pixel=max(abs(tx)+abs(ty),.002);
    float2 grid=saturate((min(cell,1-cell)-float2(.033,.049))/pixel+.5);
    float pane=lerp(grid.x*grid.y,.846,saturate(max(pixel.x,pixel.y)-.23));
    // Rose-tinted laminated panes are interrupted by silver ribs and two
    // horizontal floors. Fade out inter-pane variation when a pixel spans
    // a row to avoid crawling at the top and bottom of each sphere.
    float footprint=max(pixel.x,pixel.y);
    float random=resident((int2)floor(uv)+int2(63,174));
    float spread=lerp(random,.48,smoothstep(.48,1.53,footprint));
    float3 ray=reflect(v,n);
    float3 city=urbanProbe(p,ray,0,.926+min(2,footprint*.79),mirror);
    float up=smoothstep(-.616,.851,n.y);
    float high=smoothstep(-.173,.272,ray.y);
    float side=dot(n.xz,float2(.966,-.259));
    float skyLight=smoothstep(-.616,.83,side);
    float rim=1-saturate(abs(dot(v,n)));
    float3 lamp=lerp(float3(.135,.0039,.033),float3(.415,.014,.041),up);
    float solar=1-saturate(dot(ray,Sun.xyz));
    float3 gold=float3(1,.538,.312)*(2.184*exp2(-solar*106.)+1.16*exp2(-solar*11.8));
    // Coated glass returns more of the sky above the office roofs.
    gold+=float3(.42,.231,.159)*exp2(-solar*3.52)*high;
    lamp*=lerp(.68,1.26,spread)*(.353+.94*skyLight);
    float3 glazing=lerp(float3(.878,.32,.424),float3(.995,.66,.774),rim*rim);
    float3 shell=(city*(.53+.22*high)+gold)*glazing;
    emission=lamp*(.036+.576*pane)*(.942+.056*sin(Eye.w*.246+p.y*.049));
    emission+=shell*(.144+1.04*rim*rim+pane*(.476+.409*spread));
    albedo=lerp(float3(.386,.275,.321),albedo*.356,pane);
    shine=.183;rough=.234;
}

// Brushed metal on the three inclined legs and elevator uprights picks
// up the warmer side of the sky as well as the nearby blocks.
void tvSteel(float3 p,float3 v,float3 n,bool mirror,inout float3 emission,inout float shine,inout float rough){
    float3 ray=reflect(v,n);
    float3 scene=urbanProbe(p,ray,0,2.43,mirror);
    float rim=1-saturate(abs(dot(n,v)));
    float sunset=exp2(-9.3*(1-saturate(dot(Sun.xyz,ray))));
    float front=dot(n.xz,float2(.966,-.259));
    float3 radiance=scene*float3(.845,.911,1)*(1+.732*rim);
    emission=radiance*.241+float3(.245,.126,.058)*sunset;
    emission+=float3(.023,.029,.043)*(.515+.457*front);
    shine=.427;rough=.293;
}

// Match the four traffic phases in traffic.inl. Only the nearest vehicle on
// each directed lane can reach the shading point with its low beams.
float3 passingLights(float3 p,float t,bool arch){
    float2 axis=arch?float2(1,0):float2(-.92050485,.39073113);
    float2 center=arch?float2(43,-335):(axis*88+float2(-.39073113,-.92050485)*344);
    float interval=arch?231.3:275;
    float route=dot(p.xz-center,axis)+(arch?171:177);
    float lateral=dot(p.xz-center,float2(axis.y,-axis.x));
    float3 light=0;
    [unroll]for(int j=0;j<2;j++){
        float sense=1-2*j;
        float lane=(arch?1:3)+j;
        float count=arch?7-j:9-j;
        float speed=arch?(j==0?7.814:8.611):(j==0?10.411:9.643);
        float seed=frac((route-t*sense*speed)/interval);
        float k=floor(seed*count);
        float base=(k+.51+.197*sin((13*k+lane)*1.216))/count;
        float x=sense*(seed-round(base*255)/255)*interval;
        float u=lateral*sense-(arch?9.33:8.4)*.213;
        float spread=1.32+max(x,0)*.126;
        float white=smoothstep(1.573,2.793,x)*exp2(-.276*max(0,x-2.98))*exp2(-sq(u/spread));
        float red=exp2(-.82*abs(x+2.729)-sq(u*.742));
        light+=float3(.309,.391,.487)*white+float3(.428,.022,.011)*red;
    }
    return light;
}

// Surveyed minor blocks, roughly 2--6 pixels per floor at the usual zoom.
// Integrate thin edges over the pixel footprint instead of testing hard lines.
void rowHouse(float3 p,float3 v,float3 n,float2 uv,float2 tx,float2 ty,float4 color,bool mirror,
              inout float3 albedo,inout float3 emission,inout float rough,inout float shine){
    int2 row=int2(floor(uv));
    int2 key=int2(color.rg*733+color.aa*117);
    float phase=resident(key),level=resident(key+int2(137,row.y));
    float unit=resident(key+row);
    float family=resident(key+int2(row.x>>1,row.y));
    float2 position=frac(uv);
    float2 filterWidth=max(.002,abs(tx)+abs(ty));
    float distant=saturate(max(filterWidth.x,filterWidth.y)-.31);
    float2 bars=abs(position-float2(.5,.439));
    float2 halfWindow=lerp(float2(.289,.254),float2(.402,.344),phase);
    float2 open=saturate((halfWindow-bars)/filterWidth+.5);
    open=lerp(open,2*halfWindow,distant);
    float sill=saturate((.037-abs(position.y-.809))/filterWidth.y+.5);
    float rib=saturate((.034-bars.x)/filterWidth.x+.5);
    float glass=open.x*open.y*(1-.319*rib);
    float shade=lerp(.824,1.11,saturate(.63+.341*level-.421*sill));
    float3 plaster=albedo*shade*float3(.793,.827,.873);
    albedo=lerp(plaster,float3(.088,.124,.153),glass);
    float age=resident(key+int2(23,81));
    float gate=.671-.224*color.a;
    float lit=smoothstep(gate-.038,gate+.092,.461*unit+.421*family+.137*level);
    float warmth=smoothstep(.162,.501,unit*.283+family*.47+age*.245);
    float3 lamp=lerp(float3(.368,.692,.871),float3(1,.53,.149),warmth);
    float3 view=reflect(v,n);
    float3 light=urbanProbe(p,view,p.x< -525?3:0,2.64,mirror);
    float glow=.723+.309*unit+.059*sin(Eye.w*.138+family*12.3);
    emission=glass*(lamp*lit*glow*(.337+.77*color.a)+.073*light);
    rough=lerp(.76,.329,glass);shine=.03+.046*glass;
}

