// Baked at the actual elevation of each receiver. Blend broad area
// shadows and short-range contact, then reflect the tube lights on the tile.
Texture2D<float4> Aisle:register(t59);
void lightTile(float3 p,float3 normal,float3 v,float3 dx,float3 dy,bool counter,inout float3 base,inout float3 spec){
    float2 origin=p.xz+float2(22.12,228.06);
    float2 uv=counter?float2((p.z+225.424)/2.906,(704+200*(p.x+13.59))/896)
                     :origin*float2(1./11.,704./(14.7*896));
    float2 pitch=counter?float2(200,176.18):float2(46.5454,47.8912);
    float2 u=dx.xz*pitch,w=dy.xz*pitch;
    float mip=.5*log2(max(dot(u,u)+dot(w,w),.001));
    float4 occlusion=Aisle.SampleLevel(Edge,uv,clamp(mip,.22,2.88));
    float4 soft=Aisle.SampleLevel(Edge,uv,clamp(mip+.8,1.74,3.46));
    float3 visibility=lerp(soft.rgb,occlusion.rgb,.38);
    float ao=lerp(soft.a,occlusion.a,.78);
    float3 lum=p.x+float3(13.873,16.673,19.973);
    float3 weight=rcp(1+.122*lum*lum);
    weight=weight*sqrt(weight);
    float received=dot(weight,visibility)/max(.001,weight.x+weight.y+weight.z);
    float contact=(.042+.958*ao*ao)*(.225+.775*received);
    float3 tile=lerp(float3(.732,.774,.861),float3(.907,.964,1.02),received);
    base*=tile*contact;
    spec*=contact;
    if(v.y<-.057){
        float2 tilt=normal.xz*float2(.083,.043);
        float2 ceiling=p.xz+(v.xz+tilt)*((7.55-p.y)/max(.012,-v.y));
        float3 h=ceiling.x+float3(13.873,16.673,19.973);
        float border=abs(ceiling.y+220.71);
        float valid=smoothstep(.01,.342,border)*smoothstep(7.37,6.32,border);
        float spread=.196+.087/abs(v.y);
        float3 image=exp2(-h*h/(spread*spread));
        float polish=dot(image,visibility)*(.321+.214*saturate(1+v.y));
        spec+=float3(.851,.943,1)*ao*ao*valid*polish;
    }
}
