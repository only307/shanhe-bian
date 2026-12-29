// Flowing mountain water. Packed channels from the Waterways textures
// (Kasper Arnklit Frandsen, MIT). UV.y is travel time along the bed.
Texture2D<float4> Falls:register(t39);
float3 rapids(Pix i,float3 v,float d,float3 n,float2 tx,float2 ty){
    float steep=i.col.x,rough=i.col.y,deep=i.col.z;
    float t=Eye.w;
    float2 a=i.uv;
    float2 span=float2(.842,.667);
    float4 eddy=Falls.SampleGrad(Wrap,a*span+float2(0,.4573*t),tx*span,ty*span);
    a+=float2(.172,.125)*(eddy.ba-.5);
    float2 freq=float2(1.775,.941);
    float4 curl=Falls.SampleGrad(Wrap,a*freq+float2(.12,.6455*t),tx*freq,ty*freq);
    float4 ripple=Falls.SampleGrad(Wrap,a*.413+float2(-.071*t,.251*t),tx*.413,ty*.413);
    float2 detail=1.45*(eddy.zw-.5)+1.21*(curl.zw-.5)+1.5*(ripple.zw-.5);
    float3 ray=normalize(n+float3(detail.x,0,detail.y)*(.42+.76*rough));
    float3 r=reflect(v,ray);
    float skyWeight=.12+.622*pow(saturate(1+dot(v,ray)),3.7);
    float3 clear=lerp(float3(.029,.067,.079),float3(.016,.088,.117),deep);
    float3 glow=min(sky(r),float3(2.41,1.62,.89));
    float3 stream=clear+skyWeight*glow*.416;
    float light=lighting(i.p,n);
    float turbulent=rough*.547+.69*(eddy.r-.51)+.487*(curl.r-.5)+.617*(ripple.g-.47);
    float opacity=smoothstep(.183,.79,turbulent)*(.72+.28*steep);
    float3 silk=float3(.478,.592,.699)*(.442+.741*eddy.r);
    silk+=float3(.498,.223,.061)*(.24+.74*light);
    float3 lit=lerp(stream,silk,opacity*i.col.w);
    lit+=float3(1,.68,.364)*pow(saturate(dot(r,Sun.xyz)),187)*(.41+light)*2.11;
    return lit;
}

