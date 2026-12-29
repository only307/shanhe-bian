// Joint timings measured by tools/wingstudy.py. The source is pigeon flight
// before a gust. Retain the relative timing, reduce sweep and excursion for a
// long-winged glider, and mix whole bouts of flapping with soaring.
float2 wingRoll(float2 q,float a){
    float c=cos(a),s=sin(a);
    return float2(q.x*c-q.y*s,q.x*s+q.y*c);
}
void gullFlight(Input v,float t,inout float3 p,inout float3 n){
    const float tau=6.283185;
    float phase=tau*v.col.w,id=tau*v.irr.b;
    float rate=.154+.007*floor(v.col.w*4),a=t*rate+phase;
    float2 pos=p.xz-v.uv+float2(27*sin(a),35*cos(a));
    float2 velocity=float2(27*cos(a),-35*sin(a))*rate;
    float2 forward=normalize(velocity),side=float2(forward.y,-forward.x);
    float lift=.582*t+phase,lull=1.115*t+id;
    float height=1.53*sin(lift)+.63*sin(lull);
    float pitch=.022+(.89*cos(lift)+.702*cos(lull))*.122;
    float bank=-.131-.059*cos(2*a)-.036*sin(.714*t+id);
    float span=v.irr.g*2.0;
    float3 q=float3(v.uv.x/span,(v.irr.w-.5)*.25,v.uv.y/span);
    float base=p.y-q.y*span,signX=sign(q.x);
    float freq=3.91-.585*span+.134*sin(id);
    float beat=t*freq*tau+id+.287*sin(2.041*t+id);
    float strength=smoothstep(.13,.78,sin(.855*t+id)+.27*cos(lift));
    float C=cos(beat),S=sin(beat);
    float4 harmonics=float4(C,S,C*C-S*S,2*C*S);
    [branch] if(v.irr.r>.5){
        // All positions along the wing are expressed in a common positive
        // half-space. Rotate normals through the same local joints.
        q.x*=signX;n.x*=signX;
        float upper=dot(harmonics,float4(.405,-.204,-.016,.016));
        float arm=dot(harmonics,float4(.561,-.247,.030,.006));
        float wrist=dot(harmonics,float4(.642,-.037,-.027,.037));
        float hand=dot(harmonics,float4(.959,.064,.068,-.067));
        float aft=dot(harmonics,float4(.288,-.579,-.149,-.004));
        float shoulder=strength*upper*.90+.037*sin(1.49*t+id);
        float elbow=strength*(arm-upper)*.98;
        float outboard=smoothstep(.206,.317,q.x);
        float carpal=strength*(hand-arm)*.81*outboard;
        float drawBack=strength*(.315*aft-.043)*outboard;
        float twist=(arm-wrist)*strength*.97*smoothstep(.035,.198,q.x);
        q.xz=wingRoll(q.xz-float2(.239,.035),-drawBack)+float2(.239,.035);
        n.xz=wingRoll(n.xz,-drawBack);
        q.zy=wingRoll(q.zy-float2(.019,.041),twist)+float2(.019,.041);
        n.zy=wingRoll(n.zy,twist);
        q.xy=wingRoll(q.xy-float2(.251,.055),carpal)+float2(.251,.055);
        float bend=elbow*smoothstep(.105,.18,q.x);
        q.xy=wingRoll(q.xy-float2(.133,.045),bend)+float2(.133,.045);
        q.xy=wingRoll(q.xy-float2(.031,.016),shoulder)+float2(.031,.016);
        n.xy=wingRoll(n.xy,shoulder+bend+carpal);
        q.x*=signX;n.x*=signX;
    }else{
        // Tail trim opposes the pitch of the torso.
        float trim=-pitch*.63*smoothstep(.078,.192,-q.z);
        q.zy=wingRoll(q.zy-float2(-.083,.008),trim)+float2(-.083,.008);
        n.zy=wingRoll(n.zy,trim);
    }
    q.xy=wingRoll(q.xy,bank);n.xy=wingRoll(n.xy,bank);
    q.zy=wingRoll(q.zy,pitch);n.zy=wingRoll(n.zy,pitch);
    p.xz=pos+(q.x*side+q.z*forward)*span;
    p.y=base+height+(q.y-.0108*strength*C)*span;
    n.xz=n.x*side+n.z*forward;
}
float3 plumage(float3 rgb,float3 n,float3 v,float cloud,float wing,float2 uv,float d){
    [branch] if(wing>.5 && d<57){
        // Local span / chord coordinates stay attached to the feathers, even
        // on the tented upstroke. Fine markings fade before subpixel aliasing.
        float x=abs(uv.x),z=uv.y;
        float detail=smoothstep(39,9,d);
        float inner=smoothstep(.2,.279,x);
        float row=(x-.043-z*.26)*58;
        float fan=atan2(x-.235,.144-z)*9.61;
        float seam=lerp(cos(row*6.283),cos(fan*6.283),inner);
        float vane=smoothstep(.052,-.06,z-.021*inner);
        float covert=smoothstep(.002,.021,z+.016*inner-.0028*seam);
        float tone=.801+.203*smoothstep(.031,.125,x);
        tone*=1+detail*((.036*seam-.028)*vane+.037*covert+.013*cos(7*row+94*z)*covert);
        tone+=.060*smoothstep(.273,.31,x)*smoothstep(.398,.337,x)*smoothstep(.03,-.051,z);
        rgb*=tone;
        float mirror=length(float2((x-.472)*.61-.21*(z+.061),z+.044));
        rgb=lerp(rgb,float3(.855,.842,.808),smoothstep(.008,.003,mirror)*detail);
    }
    // Upward sky reflection, warm bounced light under the wing, and
    // some forward scattering by the keratin near the thin trailing edge.
    if(dot(v,n)>0)n=-n;
    float nl=dot(n,Sun.xyz);
    float3 hemi=lerp(float3(.18,.166,.175),float3(.425,.420,.506),n.y*.5+.5);
    float through=.171*saturate(-nl)+.32*pow(saturate(dot(v,Sun.xyz)),6);
    float rim=pow(1-saturate(-dot(n,v)),3);
    float3 sun=float3(.988,.533,.261)*(.43+.57*cloud);
    return rgb*rgb*(hemi+sun*(saturate(nl*.88+.12)+through+.23*rim))+.013*rim;
}
