Texture3D<float4> Hearth:register(t32);
float3 reflectedLanterns(float3 p,float3 n,float occ){
    // At the reflecting point sample just outside the receiving surface.
    float3 q=p+n*.387;
    float4 space[4]={
        float4(378,80,329,0),float4(236,77,227,1),float4(219,93,216,2),float4(1086,289,804,3)
    };
    float3 bases[4]={float3(-440,-3,-269),float3(123,-3,-223),float3(-85,-3,152),float3(-590,-4,-988)};
    // The tea houses and river harbour share the red component. Two
    // unlit texels separate the two volumes even under trilinear filtering.
    bool fishing=q.z>56.;
    if(fishing){
        space[0]=float4(346,23,211,0);
        bases[0]=float3(-430,-3,51);
    }
    float power=0;
    [unroll] for(int k=0;k<4;k++){
        float3 grid=(q-bases[k])/space[k].xyz;
        if(k==0){
            if(fishing)grid.y=grid.y>0?(grid.y*23.+53.)/76.:-1;
            else if(grid.y>51./76.)grid.y=2.;
        }
        [branch] if(min(min(grid.x,grid.y),grid.z)>0&&peak3(grid)<1){
            float light=Hearth.SampleLevel(Edge,grid,0)[k];
            power+=light*light*4.347826;
        }
    }
    float variation=1+.026*sin(Eye.w*2.34+p.x*.29+p.z*.15);
    return float3(1,.385,.104)*min(2.9,power)*variation*(.526+.474*occ);
}
// Worn plaster, blue brick, ceramic tiles, wooden screens and stone revetments.
// The grain follows each individual wall face, including the curved quays.
void craft(uint m,float3 p,float d,float2 uv,float2 tx,float2 ty,float4 color,inout float3 n,
    inout float3 albedo,inout float rough,inout float shine,inout float occ,inout float3 emission){
    float3 nn=n;
    float3 tangent=abs(n.y)<.961?normalize(float3(n.z,0,-n.x)):float3(1,0,0);
    float3 bitan=cross(nn,tangent);
    float2 walls=float2(dot(p,tangent),-p.y);
    float2 base=n.y>.76?p.xz:walls;
    float mip=clamp(log2(max(.25,d*Up.w*.263)),0,8.3);
    float4 erode=Surface.SampleLevel(Tile,float3(walls*float2(.059,.091),19),max(0,mip-1.92));

    if(m==33){
        // Roof tile ridges follow the actual eaves and catch a thread of sky.
        float2 tc=uv*float2(.64,.61);
        float4 tiles=Surface.SampleGrad(Wrap,float3(tc,24),tx*.414,ty*.413);
        float4 scaled=Surface.SampleGrad(Wrap,float3(uv*.27,25),tx*.24,ty*.24);
        float grit=lerp(tiles.r,scaled.r,.37);
        float2 rim=float2(tiles.g-.5,tiles.b-.5);
        float stripe=sin(tc.x*73.41)*smoothstep(.148,.032,max(abs(tx.x),abs(ty.x)));
        float patina=smoothstep(.501,.634,tiles.a)*smoothstep(.29,.65,erode.r);
        albedo*=clamp(.81+1.81*(grit-.437)+.067*stripe,.52,1.35);
        albedo*=float3(.881,.978,1.09);
        albedo=lerp(albedo,float3(.342,.338,.208),patina*.571);
        n=normalize(n+tangent*(rim.x*.57+stripe*.14)+bitan*rim.y*.36);
        rough=.475+(tiles.a-.5)*.27;shine=.081;
    }else if(m==177){
        float4 lime=Surface.SampleLevel(Tile,float3(walls/3.84,28),mip);
        float stain=saturate(.52+.87*(erode.r-.5)+1.58*(lime.r-.5));
        float moss=smoothstep(4.26,2.12,p.y+1.49*(erode.r-.5));
        albedo*=clamp(.831+.315*stain+.263*(erode.r-.5),.66,1.165);
        float streak=Surface.SampleLevel(Tile,float3(walls*float2(.287,.036),19),max(mip-1.46,0)).r;
        float damp=smoothstep(5.31,2.21,p.y+.87*erode.r+2.17*(streak-.593));
        albedo*=1-.34*damp*saturate(1.52-2*streak);
        albedo=lerp(albedo,float3(.336,.328,.249),moss*(.684-.291*stain));
        n=normalize(n+float3(lime.g-.5,0,lime.b-.5)*.28);
        shine=.022;rough=.95;
    }else if(m==178||m==179||m==182||m==183||m==187){
        bool wall=m==182||m==183;
        float size=wall?6.85:(m==179?4.377:3.978);
        float layer=m==182?27:m==183?30:m==179?29:m==187?20:26;
        float4 stone=Surface.SampleLevel(Tile,float3(base/size,layer),mip-(wall?.763:.34));
        float4 moss=Surface.SampleLevel(Tile,float3(base*.101,20),max(0,mip-1.42));
        float wet=smoothstep(1.11,.124,p.y+(moss.r-.5)*.65);
        float damp=smoothstep(2.46,.45,p.y+1.45*(moss.r-.5));
        float age=smoothstep(.57,.277,erode.r+.82*(stone.r-.5));
        float tint=smoothstep(.16,.69,age)*(.11+.58*damp);
        float chiselled=clamp(1+2.15*(stone.r-.5)+.55*(moss.r-.5)+.48*(erode.r-.5),.48,1.36);
        albedo=lerp(albedo,float3(.29,.344,.237),tint)*chiselled*(1-.31*wet);
        if(wall){
            float4 weather=Surface.SampleLevel(Tile,float3(base*.054,19),max(.1,mip-2.01));
            float2 masonry=float2(uv.x,uv.y);
            masonry.y=-p.y;
            float height=m==182?.371:.517;
            float2 course=masonry/float2(1.156,height);
            float2 footprint=clamp((abs(tx)+abs(ty))*float2(.9,1.86),.02,4);
            course.x+=frac(floor(course.y)*.5);
            float2 edge=min(frac(course),1-frac(course));
            float2 interior=saturate(.5+(edge-float2(.036,.063))/footprint);
            float visibility=1-smoothstep(.39,1.22,max(footprint.x,footprint.y));
            float joint=(1-interior.x*interior.y)*visibility;
            float deposit=smoothstep(.557,.389,weather.r+.265*(moss.r-.5));
            float streak=.33+.67*smoothstep(.63,.33,stone.r+.72*(erode.r-.5));
            float a=saturate(1.6*(stone.r-.5)+.74*(weather.r-.5)+.42);
            float3 face=lerp(float3(.257,.222,.198),float3(.781,.739,.624),a);
            albedo=lerp(albedo,face,m==182?.39:.223);
            albedo=lerp(albedo,float3(.28,.243,.17),streak*deposit*.357);
            albedo*=.961+.11*weather.r+.23*joint;
            occ*=1-.174*deposit-.09*joint;
        }
        if(m==179)albedo=lerp(albedo,albedo*float3(.87,.926,1.07),.53);
        n=normalize(n+tangent*(stone.g-.5)*.913+bitan*(stone.b-.5)*.871);
        rough=lerp(.804,.31,wet);shine=lerp(.033,.19,wet);
        occ*=1-.201*age;
    }else if(m==180||m==186){
        float2 q=m==186?uv:base*float2(.411,.193);
        float4 wood=Surface.SampleLevel(Tile,float3(q,21),mip);
        float4 old=Surface.SampleLevel(Tile,float3(base*.131,31),max(0,mip-1.37));
        albedo*=clamp(1+1.15*(wood.r-.5)+.63*(old.r-.5),.39,1.39);
        albedo*=.744+.248*smoothstep(-.02,1.42,p.y);
        n=normalize(n+tangent*(wood.g-.5)*.57+bitan*(wood.b-.5)*.49);
        shine=.049;rough=.54;
    }else if(m==181){
        float2 bars=uv*float2(5,4);
        float2 w=max(.001,(abs(tx)+abs(ty))*float2(5,4));
        float2 glass=saturate((min(frac(bars),1-frac(bars))-float2(.096,.089))/w+.5);
        float opening=lerp(glass.x*glass.y,.684,saturate(max(w.x,w.y)*.58));
        float shade=.68+.32*smoothstep(.083,.396,uv.y);
        float phase=dot(p.xz,float2(.822,.511))+color.a*12;
        float level=.872+.183*erode.r+.055*sin(phase)+.024*sin(Eye.w*.689+phase);
        level*=.861+.148*smoothstep(.17,.0,abs(uv.x-.5))+.125*sin(uv.x*3.142);
        emission=albedo*albedo*(color.a*3.73)*opening*shade*level;
        albedo*=.14+.25*opening;
        rough=.43;shine=.057;
    }else if(m==184){
        float thread=sin(uv.y*36.2);
        float inner=.71+.28*smoothstep(.91,.42,abs(n.y));
        float flutter=.98+.039*sin(.92*Eye.w+p.z*.42)+.018*sin(2.412*Eye.w);
        emission=albedo*albedo*((1.51+4.7*color.a)*inner*(1+.077*thread)*flutter);
        albedo*=.29;
    }else if(m==188){
        float4 cloth=Surface.SampleLevel(Tile,float3(uv,28),mip);
        albedo*=clamp(.822+.458*cloth.r,.76,1.115);rough=.788;shine=.027;
    }
}
