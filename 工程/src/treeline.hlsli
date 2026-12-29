// The low forests, scree and ribbons of late snow below the high massifs
// share a single terrain surface. Match the metre grid in lakeside.py.
Texture2D<float4> Snowline:register(t61);
float runout(float3 p,inout float3 n,float3 dx,float3 dy,inout float3 color,inout float occ){
    float2 tc=(p.xz+float2(128.5,-287.5))/1025;
    float4 f=Snowline.SampleGrad(Edge,tc,dx.xz/1025,dy.xz/1025);
    float falloff=smoothstep(-109,69,p.x)*smoothstep(860,644,p.x)*
                  smoothstep(374,539,p.z)*smoothstep(1242,970,p.z);
    falloff*=smoothstep(521,633,length(p.xz))*smoothstep(8,27,p.y);
    float ribs=f.a-.5;
    float3 axes=n*n;
    axes*=axes;
    axes/=max(.001,axes.x+axes.y+axes.z);
    float3 cloud=Vapor.SampleLevel(Tile,p*.0038,0).yzw-.5;
    float3 q=p+cloud*float3(5,4,6);
    float2 e=float2(q.z+.16*q.y,-q.y-.061*q.z);
    float2 h=float2(q.x-.15*q.y,-q.y-.096*q.x);
    float2 g=float2(.868*q.x-.497*q.z,.868*q.z+.497*q.x);
    float lod=clamp(log2(max(.02,length(dx)+length(dy))*4.6),.39,5.5);
    float4 aside=Surface.SampleLevel(Tile,float3(e/float2(45,57),12),lod);
    float4 turf=Surface.SampleLevel(Tile,float3(g/61,15),lod);
    float4 front=Surface.SampleLevel(Tile,float3(h/float2(59,68),12),lod);
    float4 stone=aside*axes.x+turf*axes.y+front*axes.z;
    float3 bump=float3(front.g-.5,.5-front.b,0)*axes.z+float3(0,.5-aside.b,aside.g-.5)*axes.x;
    bump+=float3(turf.g-.5,0,turf.b-.5)*axes.y;
    n=normalize(n+falloff*bump*1.16);
    float flake=(f.x-.5)*(.653+.46*axes.y)+(stone.r-.5)*2.31+cloud.y*.452;
    float slope=smoothstep(.83,.484,n.y);
    float forest=smoothstep(.017,.632,f.z)*(1-.72*slope);
    float variation=saturate(.49+.317*ribs+.59*flake+.437*slope);
    float3 granite=lerp(float3(.254,.241,.273),float3(.597,.539,.477),variation);
    float3 exposed=lerp(granite*.833,color,.241+.33*slope);
    float3 needlebed=lerp(float3(.105,.182,.157),float3(.316,.345,.158),variation);
    exposed=lerp(exposed,needlebed,forest);
    float snow=smoothstep(.063,.856,f.y+.173*flake-.118*ribs)*smoothstep(57,115,p.y);
    snow*=lerp(.073,.742,smoothstep(.209,.93,n.y+.112*flake));
    snow*=smoothstep(-.147,.247,flake+.216);
    float3 ice=lerp(float3(.536,.593,.736),float3(.779,.797,.832),saturate(.37+flake));
    float3 base=lerp(exposed,ice,snow)*clamp(.95+.59*flake+.28*ribs,.36,1.32);
    color=lerp(color,base,falloff);
    occ*=lerp(1,clamp(.973+.476*ribs,.67,1.13),falloff);
    return snow*falloff;
}
