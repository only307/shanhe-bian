// Built once on device initialisation. CloudNoiseGen by Felix Westin (MIT)
// contains Stefan Gustavson's periodic gradient noise, Keijiro Takahashi's
// shader translation, and the cellular distance implementation. See licenses.
#include "../third_party/CloudNoiseGen/CloudNoiseLib.cginc"
RWTexture3D<unorm float4> Out:register(u0);
[numthreads(4,4,4)]
void cloudCS(uint3 id:SV_DispatchThreadID){
    float3 p=(id+.5)/128.;
    float3 warp=float3(.16,.34,.91);
    float a=pnoise(p,4);
    float b=pnoise(frac(p+warp),9);
    float d=pnoise(frac(p+warp.yzx),17);
    float e=pnoise(frac(p+warp.zxy),32);
    float w=1-worley(p,1,false,5).x;
    float x=1-worley(frac(p+.161),1,false,11).x;
    float y=1-worley(frac(p+.762),1,false,23).x;
    float u=.52+.51*a+.282*b+.123*d+.07*e;
    float v=.61*w+.26*x+.13*y;
    float clump=saturate(.73*u+.55*v-.12);
    float shape=.51+.48*b+.33*d+.18*e;
    Out[id]=float4(clump,shape,.56*x+.33*y+.11*e,.50+.56*a+.21*b);
}

