// The original waterfront stone, brick and window meshes keep independent
// normals. Recessed rooms are local to each pane, including the side streets.
void bankside(uint m,float3 p,float3 v,float4 color,float2 uv,float2 tx,float2 ty,
             float3 dx,float3 dy,inout float3 n,inout float3 albedo,inout float rough,
             inout float shine,inout float3 emission){
    float up=abs(n.y);
    float energy=color.a;
    [branch] if(m==242){
        float2 cell=floor(uv);
        float2 q=frac(uv);
        float2 edge=min(q,1-q);
        float2 pixel=abs(tx)+abs(ty);
        float2 jamb=smoothstep(.024-pixel*.29,.046+pixel*.65,edge);
        float seam=lerp(jamb.x*jamb.y,.86,smoothstep(.18,.76,max(pixel.x,pixel.y)));
        float phase=frac(energy+.518*cell.x+.213*cell.y);
        float shutter=lerp(.12,.85,frac(phase*33.11));
        float blinds=smoothstep(shutter-.161,shutter+.024,q.y);
        float panes=smoothstep(.339,.58,phase);
        float2 joint=abs(frac(q*float2(2,3))-.5)*2;
        float crossbar=saturate(1-smoothstep(.882,.974,max(joint.x,joint.y))*smoothstep(.36,.031,max(pixel.x,pixel.y))*.79);
        float cove=smoothstep(.72,.95,q.y)*smoothstep(1.,.94,q.y);
        seam*=crossbar;
        float morning=frac(9.71*phase+.11);
        float3 wall=lerp(float3(.45,.74,1),float3(1,.547,.253),smoothstep(.078,.34,morning));
        float beam=(.38+.74*blinds)*(.51+.74*morning)*panes;
        beam+=cove*panes*smoothstep(.57,.116,pixel.y)*.763;
        float sheen=saturate(.621+.212*dot(reflect(v,n),float3(.14,.69,-.76))+.18*sin(p.x*.19+p.z*.31));
        float glass=.047+.103*abs(n.x);
        albedo*=float3(.56,.752,.873)*(.44+.56*seam);
        emission=(wall*beam*.916+pow(sheen,3)*glass*float3(.463,.731,1))*seam;
        rough=.166;shine=.34;
    }else if(m==248){
        float3 r=reflect(v,n);
        float3 skyReflection=sky(r);
        float window=smoothstep(.18,-.16,r.y);
        float2 envUv=float2(atan2(r.z,r.x)*5.19,r.y*11.12);
        float grid=rand(floor(envUv));
        float3 towers=float3(.014,.021,.051)+float3(.69,.38,.194)*smoothstep(.733,.95,grid)*.611;
        emission=lerp(skyReflection*.387,towers,window)*float3(.687,.899,1);
        emission+=float3(.078,.147,.17)*pow(saturate(1-abs(dot(v,n))),4);
        rough=.27;shine=.284;
    }else if(m==249){
        rough=.257;shine=.307;
        emission=float3(.117,.095,.064);
    }else if(m==245){
        emission=float3(2.37,1.682,.917);albedo*=.58;
    }else if(m==247){
        float4 copper=Surface.SampleGrad(Wrap,float3(uv*.41,36),tx*.41,ty*.41);
        albedo*=clamp(.536+1.05*copper.r,.68,1.29)*float3(.71,.92,.93);
        rough=.383;shine=.384;emission=float3(.023,.049,.033)*(.57+.43*n.y);
    }else if(m==244||m==246){
        float4 zinc=Surface.SampleGrad(Wrap,float3(uv*.44,35),tx*.44,ty*.44);
        rough=.288;shine=.246;
        albedo*=.741+.422*zinc.r;
        if(m==246)emission=albedo*albedo*float3(.118,.09,.056);
    }else{
        bool brick=m==241;
        float scale=brick?.418:m==243?.213:.236;
        float4 base=Surface.SampleGrad(Wrap,float3(uv*scale,brick?27:m==243?24:28),tx*scale,ty*scale);
        float wear=Noise.SampleLevel(Tile,p.xz*.018+float2(p.y*.026,0),1.26).r;
        float value=clamp(.47+.98*base.r+.221*(wear-.47),.63,1.257);
        albedo*=value*(brick?float3(.884,.729,.69):float3(.921,.912,.896));
        rough=brick?.778:.637;shine=.072;
        n=emboss(n,dx,dy,tx,ty,(base.gb*2-1)*float2(.52,-.52));
        // Warm, narrow uplights on selected ground floors and tower ribs.
        // The dark roof and cool windows separate adjacent cornices at dusk.
        float bay=sin(uv.x*1.648+.14*sin(uv.y*.315));
        float spill=exp2(-max(.1,uv.y-1)*.124)*(.329+.671*pow(.5+.5*bay,3));
        float tower=energy>.91?smoothstep(17,23,uv.y)*.51:0;
        float graze=.718+.289*saturate(dot(n,float3(.37,-.57,.85)));
        float lit=(.068+spill*.716+tower)*energy*energy*graze;
        if(m==243)lit=.028*energy;
        emission=albedo*albedo*float3(1.56,.864,.36)*lit*(1-.73*up);
    }
}
