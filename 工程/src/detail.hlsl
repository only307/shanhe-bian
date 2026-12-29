// Full resolution only. Run CAS after (never inside) the temporal feedback loop.
// Uses AMD FidelityFX CAS FP32 path, see third_party/FidelityFX-CAS/LICENSE.txt.
Texture2D<float4> Resolved:register(t0);
#define A_GPU 1
#define A_HLSL 1
#define CAS_BETTER_DIAGONALS 1
#define CAS_SLOW 1
#include "../third_party/FidelityFX-CAS/ffx_a.h"
AF3 CasLoad(ASU2 p){
    uint w,h; Resolved.GetDimensions(w,h);
    return Resolved.Load(int3(clamp(p,int2(0,0),int2(w,h)-1),0)).rgb;
}
void CasInput(inout AF1 r,inout AF1 g,inout AF1 b){r*=r;g*=g;b*=b;}
#include "../third_party/FidelityFX-CAS/ffx_cas.h"
// A subpixel car lamp or feather covers a fraction of a pixel between
// jitter samples. Apply a small, symmetric reconstruction filter to fast
// silhouettes only. The result is displayed once, never fed into history.
float4 sampleResolved(int2 p){
    uint w,h; Resolved.GetDimensions(w,h);
    return Resolved.Load(int3(clamp(p,int2(0,0),int2(w,h)-1),0));
}
float speedClass(float depth){
    return depth<0?(f32tof16(-depth)&15u)*(1./15):0;
}
float3 movingEdge(int2 p,float3 base){
    float4 c=sampleResolved(p);
    float4 x=sampleResolved(p+int2(-1,0)),y=sampleResolved(p+int2(1,0));
    float4 a=sampleResolved(p+int2(0,-1)),b=sampleResolved(p+int2(0,1));
    float depth=min(c.w,min(min(x.w,y.w),min(a.w,b.w)));
    float3 resolved=base;
    [branch] if(depth<0){
        float m=speedClass(c.w);
        float4 w=max(m,float4(speedClass(x.w),speedClass(y.w),speedClass(a.w),speedClass(b.w)));
        float s=max(max(w.x,w.y),max(w.z,w.w));
        float3 blur=x.rgb*w.x+y.rgb*w.y+a.rgb*w.z+b.rgb*w.w-c.rgb*dot(w,1);
        float interior=max(c.w,max(max(x.w,y.w),max(a.w,b.w)))<0?1:0;
        float clear=smoothstep(.11,.61,max(max(c.r,c.g),c.b));
        float cover=1-interior*(.86-.41*clear);
        resolved=lerp(base,c.rgb,.82*s*cover)+blur*(.104*cover);
    }
    return resolved;
}
float4 detailPS(float4 pos:SV_Position):SV_Target{
    uint4 c0,c1;
    uint w,h; Resolved.GetDimensions(w,h);
    CasSetup(c0,c1,.49,float(w),float(h),float(w),float(h));
    float3 crisp;
    CasFilter(crisp.r,crisp.g,crisp.b,uint2(pos.xy),c0,c1,true);
    float3 raw=CasLoad(int2(pos.xy));
    float3 result=lerp(raw,sqrt(saturate(crisp)),.56);
    result=movingEdge(int2(pos.xy),result);
    float dither=frac(52.982*frac(dot(pos.xy,float2(.06711056,.00583715))))-.5;
    return float4(saturate(result+dither*(.91/255)),1);
}

