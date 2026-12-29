// Directional wood grain. The deck and the handrail have different finishes.
cbuffer BridgeLights:register(b1){float4 Fixtures[384];};
void walkwaySurface(uint m,float3 p,float4 col,float2 uv,float3 dx,float3 dy,float2 tx,float2 ty,
                    inout float3 albedo,inout float3 n,inout float rough,inout float shine,out float3 emit){
    emit=0;
    [branch] if(m==214){
        float row=floor(col.a*37.99);
        float2 a=float2((fmod(row,14)+.5)/14+.004+(uv.y-.5)*.058,uv.x*1.185);
        float2 b=float2(uv.x*.832+col.a,(fmod(row,13)+1)/13+(uv.y-.5)*.065);
        float4 red=Surface.SampleGrad(Wrap,float3(a,21),tx.yx*float2(.058,1.185),ty.yx*float2(.058,1.185));
        float4 old=Surface.SampleGrad(Wrap,float3(b,33),tx*float2(.832,.065),ty*float2(.832,.065));
        float wash=Noise.SampleLevel(Tile,p.xz*.139,1).b;
        float damp=Noise.SampleLevel(Tile,p.xz*float2(.29,.67),1).b;
        float oil=smoothstep(.393,.638,wash*.73+damp*.27);
        float weather=.373+.33*(1-oil);
        float4 grain=lerp(red.rbga,old,weather);
        float edge=1-smoothstep(.002,.084,min(uv.y,1-uv.y));
        albedo*=clamp(1+(grain.r-.5)*1.89,.50,1.50)*(1-oil*.062-edge*.093);
        albedo+=(grain.a-.5)*float3(.119,-.017,-.118);
        rough=.481-.217*oil+.165*(grain.r-.51);shine=.071+.085*oil;
        n=emboss(n,dx,dy,tx*float2(1,.089),ty*float2(1,.089),(grain.gb*2-1)*.643);
        return;
    }
    [branch] if(m==213||m==215){
        float2 a=m==213?float2(p.y,(p.x+p.z)*.713):float2(p.z+.357*p.y,(p.x+p.y)*.59);
        float2 u=m==213?float2(dx.y,(dx.x+dx.z)*.713):float2(dx.z+.357*dx.y,(dx.x+dx.y)*.59);
        float2 w=m==213?float2(dy.y,(dy.x+dy.z)*.713):float2(dy.z+.357*dy.y,(dy.x+dy.y)*.59);
        float4 coat=Surface.SampleGrad(Wrap,float3(a*.922,32),u*.922,w*.922);
        float4 grain=Surface.SampleGrad(Wrap,float3(a.yx*.431,21),u.yx*.431,w.yx*.431);
        albedo*=clamp(.468+.623*coat.r+.482*grain.r,.54,1.42);
        n=emboss(n,dx,dy,u,w,(coat.gb*2-1)*.548+(grain.bg*2-1)*.175);
        rough=.377+.21*(coat.r-.5);shine=.124;
        return;
    }
    if(m==216){
        float2 u=uv;
        float4 stone=Surface.SampleGrad(Wrap,float3(u,34),tx,ty);
        float4 stain=Surface.SampleGrad(Wrap,float3(p.xz*.557,19),dx.xz*.557,dy.xz*.557);
        float grain=clamp(.75*stone.r+.25*stain.r,.29,.72);
        float wet=Noise.SampleLevel(Tile,p.xz*.439,1).b;
        n=emboss(n,dx,dy,tx,ty,(stone.gb*2-1)*.38+(stain.gb*2-1)*.127);
        albedo*=.14+1.68*grain;
        rough=.277+.187*wet+.187*(grain-.5);shine=.135;
        return;
    }
    if(m==217||m==218||m==221){
        float4 finish=Surface.SampleGrad(Wrap,float3(uv,35),tx,ty);
        float2 q=float2(p.x*.807+p.z*.667,p.y*.833+p.z*.443-p.x*.329);
        float4 trim=Surface.SampleGrad(Wrap,float3(q*2.9,36),dx.xz*2.9,dy.xz*2.9);
        float mixMetal=m==217?.331:.833;
        float wear=lerp(finish.r,trim.r,mixMetal);
        float f=lerp(finish.a,trim.b,mixMetal);
        albedo*=clamp(1+(wear-.5)*(m==217?1.86:1.26),.44,1.33);
        n=emboss(n,dx,dy,tx,ty,(finish.gb*2-1)*(m==217?.373:.103));
        shine=m==217?.41:.548;rough=.17+.369*f;
        if(m!=217)emit+=.156*albedo*albedo*float3(1,.876,.616);
        return;
    }
    if(m==220){
        float seam=sin((uv.x*8+uv.y*17)*6.2831853);
        albedo*=.937+.096*seam;
        rough=.57-.064*seam;
        shine=.109;
        return;
    }
    if(m==219){
        float2 c=abs(uv-.5);
        float tall=1-saturate(3.37*sq(c.y)+1.25*sq(c.x));
        float variation=1+.018*sin(Eye.w*1.51+p.z*.3+p.x*.53)+.009*sin(Eye.w*3.17+p.y);
        float4 paper=Surface.SampleGrad(Wrap,float3(uv*.32,28),tx*.32,ty*.32);
        emit=albedo*albedo*(1.737+1.868*tall)*variation*(.869+.238*paper.r);
        emit*=float3(1,.879+.083*tall,.716+.217*tall)*(.973+.027*cos(uv.y*188.5));
        albedo*=.24;
    }
}

// Limited-radius warm spill plus a broad glint on damp boards.
// The second lantern of each pair is evaluated separately so the highlight
// shifts as one walks across the bridge.
void spillOnBridge(float3 p,float3 n,float3 v,float occ,float rough,float shine,
                   out float3 light,out float3 glint){
    light=0;glint=0;
    int base=(int)clamp(floor(p.z+176),0,191)*2;
    [unroll]for(int j=0;j<2;j++){
        float4 fix=Fixtures[base+j];
        float variation=1+.023*sin(Eye.w*1.51+fix.z*.3);
        [unroll]for(int k=0;k<2;k++){
            float3 offset=float3(k==0?fix.x:-fix.x,fix.yz)-p;
            float ds=dot(offset,offset);
            float3 l=offset*rsqrt(ds+.002);
            float mask=sq(saturate(1-ds*.039));
            float src=variation*fix.w*fix.w*mask/(.245+ds);
            float nl=saturate(dot(l,n)*.91+.09);
            float3 energy=float3(21.7,9.14,2.85)*src;
            float soften=1-smoothstep(0,.41,ds);
            light+=energy*(.104+.858*nl)*(.49+.51*occ)*(1-.55*soften);
            float a=saturate(dot(n,normalize(l-v)));
            float expo=lerp(79,14,saturate(rough*1.44));
            float direct=pow(a,expo);
            glint+=energy*nl*direct*(.773+expo*.117)*shine*min(occ+.18,1);
        }
    }
}
