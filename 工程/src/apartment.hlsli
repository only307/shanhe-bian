// A single simulated room spans all the panes of an opening. Intersect the
// *world-space* eye ray with its box and look up the result from the centre.
// All distances here are metres. No view-angle transitions or fades between rooms.
Texture2DArray<float4> Rooms:register(t37);
float3 apartment(Pix i,float3 v,float3 n,float2 tx,float2 ty,bool mirror){
    float2 dims=i.col.rg*float2(6,3);
    float intensity=i.col.b/.48;
    uint style=(uint)round(i.col.a*255);
    uint id=style&7;
    float setting=(style&127)*.75487766;
    float3 random=frac(setting*float3(1.0,1.3627,1.7311));
    n=normalize(round(n*100)/100);
    float3 dir=float3(dot(v,float3(-n.z,0,n.x)),v.y,max(-dot(n,v),.0001));
    float3 dim=float3(max(dims.x*.64,1.57)+random.x*.544,1.49,1.689+random.y*.724);
    float2 opening=(i.uv-.5)*float2(1,-1)*dims;
    float3 start=float3(opening+float2((random.y-.5)*.419,dims.y<1.58?.124:-.148),-dim.z);
    float3 exitAt=(sign(dir)*dim-start)/(dir+1e-7);
    float dist=min(min(exitAt.x,exitAt.y),exitAt.z);
    float3 hit=normalize(start+dist*dir);
    float2 sampleUV=.5+float2(atan2(hit.x,hit.z)*(.5/PI)+(random.z-.5)*.08,-asin(clamp(hit.y,-.999,.999))/PI);
    float dd=max(length(tx*dims),length(ty*dims));
    float level=clamp(log2(max(.01,dd*137)),.19,6);
    float3 colour=Rooms.SampleLevel(Tile,float3(sampleUV,id),level).rgb;
    colour*=colour;

    // A thin curtain floats behind the glazing. Intersect its own plane so
    // its folds shift in front of furniture as the player walks down the street.
    float2 curtain=opening+dir.xy*(.145/max(.09,dir.z));
    float halfspan=dims.x*.5;
    float xpos=curtain.x+(.03*curtain.y+.026*sin(i.p.y*2.39+setting))*sign(curtain.x);
    float occ=smoothstep(.004,.092,halfspan-abs(opening.x));
    occ*=smoothstep(.004,.12,dims.y*.5-abs(opening.y));
    float fold=sin(xpos*47+setting+.25*sin(curtain.y*3.12));
    float cloth=smoothstep(-.014,.016,abs(xpos)-halfspan*(.54+.39*random.x));
    float ring=1-saturate((dd-.014)*25);
    float weave=(.51+.38*fold+.089*sin(xpos*98+setting))*ring+.539*(1-ring);
    float3 linen=lerp(float3(.167,.139,.121),float3(.77,.65,.52),weave);
    colour=lerp(colour,(linen+colour*.22)*(.76+.21*random.y),cloth*.863);
    if(style>=128){
        // Translucent paper with a timber lattice, lit by the same furnishings.
        float2 pitch=float2(.31,.219);
        float2 v2=abs(frac((curtain+float2(halfspan,.77))/pitch+.5)-.5)*pitch;
        float2 f=smoothstep(.004,.012+dd,v2);
        colour=lerp(.28+colour*.29,colour,.443)*(.249+.751*f.x*f.y);
    }else if(random.y>.548){
        float band=curtain.y-dims.y*(.481-(random.y-.5)*.67);
        float slats=frac(curtain.y*21.567);
        float blind=.86+.072*sin(slats*6.283)*ring;
        colour=lerp(colour,lerp(colour,.175,.54)*blind,.88*smoothstep(-.004,.004,band));
    }
    float on=step(.01,intensity);
    float3 tint=lerp(float3(1,.49,.211),float3(1,.79,.521),random.z);
    float3 radiance=colour*lerp(float3(.033,.043,.067),tint*(1.81*intensity+.29),on);
    float edge=pow(saturate(1-dir.z),3);
    radiance*=(.54+.46*occ)*(1-.73*edge);
    if(!mirror){
        float3 r=reflect(v,n);
        uint probe=i.p.z< -238.76?0:i.p.z< -224.11?1:i.p.z< -209?2:i.p.z< -194.78?3:4;
        float3 reflection=lerp(float3(.069,.063,.107),horizon(r)*.57,smoothstep(-.108,.279,r.y));
        if(i.p.x>-17&&i.p.x<0&&i.p.y<18)
            reflection=min(Environment.SampleLevel(Edge,float4(r,probe),1.057+level*.35).rgb,3);
        radiance+=reflection*(.136+.527*edge-.054*on)*float3(.72,.874,1)*i.n.w;
    }
    return radiance;
}
