// Local image based lighting for the parked cars. The origin of a probe is
// fixed on the street while the sample ray starts at the visible panel.
TextureCubeArray<float> StreetDepth:register(t48);

float parkedCenter(uint id){
    return id==0?-245.78:id==1?-231.741:id==2?-216.487:id==3?-201.536:-188.028;
}
float3 coachDirection(float3 p,float3 ray,uint id){
    float3 q=p-float3(-7.25,5.67,parkedCenter(id));
    // Intersect the street-facing wall, the road and the far side as a
    // first estimate. Use inverse distances to accommodate rays to infinity.
    float road=max(0,-ray.y)/max(.08,p.y-4.236);
    float wall=max(0,-ray.x)/(p.x+11.645);
    float opposite=max(0,ray.x)/(11.6-p.x);
    float invT=max(road,max(wall,opposite));
    float3 dir=normalize(ray+q*invT);
    [unroll] for(int k=0;k<2;k++){
        // The cubemap contains Z along the face axis, not radial range.
        float depth=StreetDepth.SampleLevel(Edge,float4(dir,id),0);
        float invRange=depth*peak3(abs(dir))/NEAR;
        float inv=invRange*saturate(dot(ray,dir))/max(.243,1-dot(q,dir)*invRange);
        float3 corrected=normalize(ray+q*min(4,inv));
        dir=normalize(lerp(dir,corrected,k==0?.716:.53));
    }
    return dir;
}
float3 coachNormal(float3 n,float3 dx,float3 dy,float2 tx,float2 ty,float2 delta){
    float signUv=sign(tx.x*ty.y-ty.x*tx.y);
    float3 t=(dx*ty.y-dy*tx.y)*signUv;
    float3 b=(dy*tx.x-dx*ty.x)*signUv;
    t-=n*dot(t,n);b-=n*dot(b,n);
    t*=rsqrt(max(1e-19,dot(t,t)));
    b*=rsqrt(max(1e-19,dot(b,b)));
    float3 tilt=t*delta.x+b*delta.y;
    return normalize(n+tilt*.93);
}
void coachFinish(uint id,uint raw,uint m,float3 p,float3 n,float3 view,float3 tint,float2 uv,
                 float3 dx,float3 dy,float2 tx,float2 ty,float ao,float shade,inout float3 diffuse,inout float3 spec){
    bool glass=m==14,body=m==18,alloy=m==13;
    bool gt=id==1||id==4;
    float rough=body?.222:glass?.12:alloy?.244:.33;
    float metal=body?.24:glass?.35:alloy?.45:.32;
    float cavity=1;
    float3 surface=n;
    bool packedVan=raw==120||raw==121||raw==124||raw==125||raw==152;
    [branch] if(packedVan||raw==150){
        uint row=raw==150?3:raw==152?2:raw&1;
        float4 channels=CoachTex.SampleGrad(Edge,float3(uv,4+row),tx*.74,ty*.74);
        float4 cavities=CoachTex.SampleGrad(Edge,float3(uv,8),tx*.74,ty*.74);
        cavity=lerp(.33,1,cavities[row]);
        rough=clamp(channels.b,.099,.948);
        metal=channels.a;
        float2 delta=(channels.rg-.501961)*2;
        surface=coachNormal(n,dx,dy,tx,ty,delta);
    }
    float nv=saturate(abs(dot(surface,view)));
    float grazing=1-nv;
    float edge=sq(sq(grazing))*grazing;
    float3 ray=reflect(view,surface);
    float3 dir=coachDirection(p,ray,id);
    float3 sharp=Environment.SampleLevel(Edge,float4(dir,id),.792).rgb;
    float3 base=Environment.SampleLevel(Edge,float4(dir,id),.71+6.85*rough).rgb;
    float3 occlusion=cavity*(.49+.51*ao);
    float3 colour=tint*tint;
    float coat=gt?.48:.324;
    float roughnessCoat=gt?.135:.181;
    float surfaceF=.04+.96*edge;
    if(glass){
        float3 reflected=lerp(sharp,base,.18);
        spec=min(5,reflected)*(.134+.733*edge)*float3(.726,.875,1.019)*occlusion;
        diffuse*=.312;
    }else{
        // glTF metallic-roughness base and dielectric clear lacquer. The
        // reflected radiance of the top layer reduces that of the lower one.
        float3 f0=lerp(.047,colour,metal);
        float3 schlick=f0+(1-f0)*edge;
        float3 lobe=schlick*base*(1-.516*rough*rough);
        float layer=(body||raw==151)?coat*surfaceF:0;
        float polished=saturate(1-roughnessCoat*roughnessCoat*7);
        float3 over=lerp(base,sharp,polished);
        float3 sheen=lerp(lobe,over,layer);
        float3 sunGlint=float3(.686,.444,.21)*pow(saturate(dot(ray,Sun.xyz)),741)*shade;
        spec=occlusion*(sheen*(body?1.86:1.13)+sunGlint*layer*3.97)+spec*.182;
        diffuse*=cavity*(1-.581*metal)*(1-layer)*(body?.876:1);
    }
}

// A thin glazing sheet has a reflected component and chromatic transmission.
// Keep the lamp cover distinct from the darkened glass in the sliding doors.
struct PaneLayer{
    float4 surface:SV_Target0;
    float4 filterRGB:SV_Target1;
};
PaneLayer pane(Pix i,bool inside){
    float3 p=i.p;
    float3 v=normalize(p-Eye.xyz);
    float3 n=normalize(i.n.xyz);
    float ndot=dot(n,v);
    clip(inside?ndot:-ndot);
    float edge=1-saturate(abs(ndot));
    float f=sq(sq(edge))*edge;
    float a=i.uv.x;
    float3 dye=i.col.rgb;
    bool clearLens=a<.18;
    bool colourLens=a>.52&&a<.81;
    bool privacy=a>.81;
    float3 tint=lerp(float3(.597,.711,.738),float3(.164,.201,.234),privacy);
    if(clearLens)tint=float3(.959,.973,.985);
    if(colourLens)tint=lerp(.035,.89,dye*dye);
    float fresnel=(clearLens||colourLens?.068:.096)+.79*f;
    float3 reflected=.0018*dye;
    if(!inside){
        uint id=p.z< -231?0:p.z< -209?2:3;
        float3 ray=reflect(v,n);
        float3 dir=coachDirection(p,ray,id);
        float3 bounce=Environment.SampleLevel(Edge,float4(dir,id),.77).rgb;
        reflected+=min(5,bounce)*fresnel*float3(.817,.939,1.027);
    }
    PaneLayer result;
    result.surface=float4(reflected,1);
    result.filterRGB=float4(tint*(1-fresnel),1);
    return result;
}
PaneLayer glassInnerPS(Pix i){return pane(i,true);}
PaneLayer glassOuterPS(Pix i){return pane(i,false);}
