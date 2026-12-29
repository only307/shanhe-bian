float2 rotatePlane(float2 p,float a){
    float s,c;
    sincos(a,s,c);
    return float2(c*p.x-s*p.y,s*p.x+c*p.y);
}
void glide(inout float3 p,inout float3 n,float t){
    // The mesh is centred on the breastbone, with the beak along local Z.
    const float3 pivot=float3(-39,81,89);
    float3 b=p-pivot;
    float reach=abs(b.x);
    float side=sign(b.x);
    float a=t*.129+.18*sin(.106*t)-1.41;
    float w=.129+.01908*cos(.106*t);
    // Gentle orographic lift on the mountain side of the loop.
    float3 offset=float3(68*sin(a)+6.64*sin(2.118*a+.8),
        8*cos(a)-4.84*sin(.157*t)+3.21*sin(.054*t),65*cos(a)+8.31*sin(.065*t+1));
    float3 vel=float3(68*w*cos(a)+14.06352*w*cos(2.118*a+.8),
        -8*w*sin(a)-.75988*cos(.157*t)+.17334*cos(.054*t),
        -65*w*sin(a)+.54015*cos(.065*t+1));
    float lift=smoothstep(.791,.936,.704*sin(1.176*t+.316*a)+.326*cos(.647*t));
    float cycle=17.49*t+.397*sin(.894*t);
    float arm=(lift*.441*sin(cycle)-.047+.029*sin(2.39*t))*side;
    float wrist=(lift*.568*sin(cycle-1.173)-.087+.056*cos(1.43*t))*side;
    // Fold the toes back beneath the tail in flight.
    float fold=smoothstep(-.111,-.244,b.y)*smoothstep(.174,.086,reach);
    b.z-=fold*.194;b.y+=fold*.096;
    float2 hinge=float2(side*.489,.099);
    float bend=smoothstep(.427,.579,reach)*wrist;
    b.xy=rotatePlane(b.xy-hinge,bend)+hinge;
    n.xy=rotatePlane(n.xy,bend);
    hinge=float2(side*.104,.034);
    bend=arm*smoothstep(.092,.219,reach);
    b.xy=rotatePlane(b.xy-hinge,bend)+hinge;
    n.xy=rotatePlane(n.xy,bend);
    float fan=smoothstep(-.114,-.321,b.z)*smoothstep(.291,.152,reach);
    b.y+=fan*.067*sin(1.13*t)+.023*lift*cos(cycle);
    b.x+=fan*.035*cos(1.38*t);
    float roll=-atan(w*length(vel.xz)/9.81)+.051*sin(.823*t);
    b.xy=rotatePlane(b.xy,roll);
    n.xy=rotatePlane(n.xy,roll);
    float3 forward=normalize(vel);
    float3 lateral=normalize(float3(forward.z,0,-forward.x));
    float3 vertical=cross(forward,lateral);
    p=pivot+offset+lateral*b.x+vertical*b.y+forward*b.z;
    n=normalize(lateral*n.x+vertical*n.y+forward*n.z);
}
