// A common wet / dry bank material follows the current water level. We sample
// these cobbles from the same world coordinates on both sides of the waterline.
float gravelReach(float2 q){
    float valley=smoothstep(-171,-53,q.y)*smoothstep(521,377,q.y);
    float upland=max(valley,smoothstep(123,207,q.x)*smoothstep(-285,-105,q.y));
    float west=smoothstep(173,238,-q.x)*smoothstep(-245,-101,q.y);
    return max(upland,west)*smoothstep(38,74,length(q));
}
float3 streambed(float2 q,float footprint,float wet,float moss,out float2 slope){
    float4 a=Surface.SampleLevel(Tile,float3(float2(.712*q.x+.702*q.y,.712*q.y-.702*q.x)/12.11,47),clamp(log2(81*footprint),0,8.6));
    float4 b=Surface.SampleLevel(Tile,float3(q/7.15,48),clamp(log2(129*footprint),0,8.6));
    float4 c=Surface.SampleLevel(Tile,float3(q/17.4,49),clamp(log2(59*footprint),0,8.6));
    float4 lichen=Surface.SampleLevel(Tile,float3(q/7.13,50),clamp(log2(133*footprint),0,8.4));
    float2 amin=a.gb-.5;
    a.gb=.5+float2(.712*amin.x-.702*amin.y,.712*amin.y+.702*amin.x);
    float4 stones=lerp(b,a,.13+.61*wet);
    stones=lerp(stones,c,.117+.58*smoothstep(.36,.66,c.r));
    stones=lerp(stones,lichen,.46*moss);
    float3 grey=lerp(float3(.392,.416,.433),float3(.625,.551,.431),saturate(stones.a*1.57-.181));
    float3 base=lerp(grey,float3(.353,.416,.271),.649*moss);
    slope=stones.gb-.5;
    return base*clamp(1+1.41*(stones.r-.49)+.37*(c.r-.5),.511,1.537)*lerp(1.16,.941,wet);
}
void cobbles(float3 p,float footprint,float sand,inout float3 n,inout float3 albedo,inout float shine,inout float rough){
    float2 q=p.xz+p.y*float2(-.119,.31);
    float reach=gravelReach(q);
    float4 patch=Noise.SampleLevel(Tile,q*.019,2.08);
    float2 strata=float2(.311*q.x+.911*q.y,.911*q.x-.311*q.y);
    float4 seam=Noise.SampleLevel(Tile,strata*.077,1.72);
    float limit=.713+1.77*patch.b+.919*patch.g+.781*seam.r;
    float height=max(0,p.y)+(seam.z-.49)*.751+(patch.r-.47)*1.06;
    float amount=reach*smoothstep(limit,.31,height)*smoothstep(.261,.81,n.y);
    float wet=smoothstep(1.29,.052,height);
    float moss=smoothstep(.382,.721,patch.g+.192*seam.b)*(1-wet*.82);
    float2 bumps;
    float3 rock=streambed(q,footprint,wet,moss,bumps);
    rock=lerp(rock,float3(.721,.458,.271)*(.434+patch.b),.61*sand);
    albedo=lerp(albedo,rock,amount);
    n=normalize(n+.941*float3(bumps.x,0,bumps.y)*amount);
    rough=lerp(rough,.348,amount*wet);
    shine=lerp(shine,.119,amount*wet);
}
