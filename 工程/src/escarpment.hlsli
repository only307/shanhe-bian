// Wall projections use world coordinates. Crossfade the two vertical faces,
// add an independent stratigraphic axis and use heights for the moss mask.
float4 faceLayers(float3 p,float3 dx,float3 dy,float across,float layer,float2 repeat){
    float4 a=Surface.SampleGrad(Wrap,float3(p.zy*repeat,layer),dx.zy*repeat,dy.zy*repeat);
    float4 b=Surface.SampleGrad(Wrap,float3(p.xy*repeat,layer),dx.xy*repeat,dy.xy*repeat);
    return lerp(a,b,across);
}
Texture2DArray<float4> Bedding:register(t41);
void escarpment(uint id,float3 pos,float3 dx,float3 dy,float d,float2 uv,float2 du,float2 dv,float layerId,float shoulder,inout float3 n,inout float3 albedo,inout float occ){
    bool needle=id==30;
    float3 mural=0,tilt=0;
    float amount=0;
    float cavity=1;
    [branch] if(needle&&layerId*255>2.51){
        // The Li valley is a humid limestone gorge. Map the bedding in
        // river-station coordinates, exactly registered to the mesh survey.
        uint layer=uint(round(layerId*255))-3;
        float4 play=Surface.SampleGrad(Wrap,float3(uv,54+layer),du,dv);
        float along=dot(pos.xz,float2(-.92050485,.39073113));
        float across=dot(pos.xz,float2(.39073113,.92050485));
        float2 bed=float2(along*.046+.0022*pos.y,-pos.y*.035+along*.0043);
        float2 sx=float2(dot(dx.xz,float2(-.92050485,.39073113)),dx.y);
        float2 sy=float2(dot(dy.xz,float2(-.92050485,.39073113)),dy.y);
        float2x2 map=float2x2(.046,.0043,.0022,-.035);
        float4 grit=Surface.SampleGrad(Wrap,float3(bed,55-layer),mul(sx,map),mul(sy,map));
        float3 rock=float3(along,pos.y,across);
        float3 flow=Vapor.SampleLevel(Tile,rock*float3(.0042,.0015,.0031),0).yzw;
        float3 small=Vapor.SampleLevel(Tile,rock*float3(.0183,.0159,.0147),0).yzw;
        float2 g=(play.gb-.5)*1.71+(grit.gb-.5)*.91;
        float3 side=float3(-.92050485,0,.39073113);
        side=normalize(side-n*dot(n,side));
        float3 up=normalize(cross(n,side))*(layer>0?-1:1);
        float3 face=normalize(n+g.x*side+g.y*up);
        float cleft=smoothstep(.479,.267,play.x+.32*(grit.r-.5));
        float wet=smoothstep(.27,.74,flow.x+.633*(small.y-.5)+cleft*.32);
        float stain=smoothstep(.338,.665,flow.z+.27*(small.z-.52)+1.19*(play.a-.5));
        float tint=saturate(.52+1.07*(play.r-.5)+.746*(grit.r-.5)+.51*(small.z-.5));
        float3 calcite=lerp(float3(.277,.338,.316),float3(.865,.859,.77),tint);
        calcite*=lerp(1.15,.643,wet)*lerp(1.04,.803,stain);
        float mineral=(.734+.57*play.r)*(.731+.593*grit.r)*(1-.38*cleft);
        float crown=saturate(.64*n.y+.36*face.y);
        float lichen=smoothstep(.366,.722,flow.y+.82*(small.x-.546)+.626*crown+.117*stain);
        float3 liverwort=lerp(float3(.107,.186,.156),float3(.39,.509,.262),saturate(tint+.26*crown));
        tilt=face;
        cavity=.918+.133*grit.r-.166*cleft;
        mural=saturate(lerp(calcite,liverwort,lichen*.958)*min(1.33,mineral));
        amount=smoothstep(.361,.914,shoulder+.242*(small.z-.497));
        [branch] if(amount>.996){n=tilt;occ*=cavity;albedo=mural;return;}
        albedo=float3(.418,.474,.365);
        needle=false;
    }

    float humidity=smoothstep(-147,21,pos.z)*smoothstep(315,156,pos.y);
    float wallside=smoothstep(68,110,pos.x)*smoothstep(-106,-226,pos.z)*smoothstep(477,367,pos.x);
    humidity=max(humidity,wallside);
    float wall=needle?1:smoothstep(.84,.41,n.y)*humidity;
    float3 p=pos;
    float distMip=clamp(log2(d*.0033),0,4);
    float4 warp=Vapor.SampleLevel(Tile,p*float3(.0033,.0023,.0036),0);
    float4 small=Vapor.SampleLevel(Tile,p*float3(.0163,.0093,.0141),0);
    p+=float3(1.53,2.77,1.16)*(warp.gba-.5);
    p.y+=p.z*.041+p.x*.031;
    float across=smoothstep(.26,.827,abs(n.z));
    float4 slabs=faceLayers(p,dx,dy,across,needle?14:13,float2(.027,-.019));
    float4 cracks=faceLayers(p*float3(1,1.2,1)+2.41,dx,dy,across,12,float2(.0123,-.0086));
    float2 flank=float2(.622*p.x+.781*p.z,-p.y-.197*p.z);
    float2 sx=float2(.622*dx.x+.781*dx.z,-dx.y-.197*dx.z);
    float2 sy=float2(.622*dy.x+.781*dy.z,-dy.y-.197*dy.z);
    float4 crag=Surface.SampleGrad(Wrap,float3(flank*.0381,15),sx*.0381,sy*.0381);
    float erosion=saturate((slabs.r-.5)*1.28+(cracks.r-.5)*1.14+(crag.r-.5)*.92+.51);
    float2 grad=(slabs.gb-.5)*1.12+(cracks.gb-.5)*.69+(crag.gb-.5)*.59;
    float3 dn=lerp(float3(0,grad.y,grad.x),float3(grad.x,grad.y,0),across);
    float surveyMoss=0;
    [branch] if(needle){
        // Slopes follow the very same grain as the coarse geometric joints.
        // The analytic tangent remains well-conditioned at grazing angles.
        float4 rock=Bedding.SampleGrad(Wrap,float3(uv,round(layerId*255)),du*.914,dv*.914);
        float3 e=float3(n.z,0,-n.x);
        float3 t=e*rsqrt(max(.008,dot(e,e)));
        float3 b=cross(n,t);
        float strength=lerp(.599,.385,smoothstep(354,1173,d));
        dn=lerp(dn,(rock.g-.5)*t+(rock.b-.5)*b,strength*.791);
        erosion=saturate(erosion*.882+.041+strength*1.41*(rock.r-.455));
        surveyMoss=rock.a-.5;
    }
    float3 carved=normalize(n+dn*(needle?1.794:1.47));
    float y=pos.y+pos.x*.073+.069*pos.z+(warp.g-.5)*2.36+(small.b-.5)*.58;
    float layer=abs(frac(y*.253)-.5);
    float bed=1-smoothstep(.008,.059+distMip*.013,layer);
    float grooves=smoothstep(.48,.17,cracks.r+.25*(small.g-.5));
    float gouge=exp2(-abs(.46-small.a+.09*(crag.r-.5))*16);
    float damp=warp.w*.47+warp.g*.51+.48*(small.b-.45);
    float watercourse=smoothstep(.39,.68,small.a+.28*(cracks.r-.41));
    float ledge=smoothstep(.35,.79,damp+.166*small.x+.32*n.y+.172*erosion+.32*carved.y-.17);
    float dark=1-.37*grooves-.24*gouge-.173*bed*watercourse;
    float3 chalk=lerp(float3(.389,.351,.325),float3(.808,.749,.637),saturate(erosion+.211*warp.y-.084));
    if(!needle)chalk=lerp(float3(.331,.372,.378),float3(.783,.812,.774),saturate(erosion+.29*warp.x-.072));
    chalk*=lerp(1.12,.74,watercourse)*(.70+.58*erosion)*dark;
    chalk=lerp(chalk,albedo*.91,.145);
    float3 moss=lerp(float3(.084,.166,.123),float3(.367,.481,.205),saturate(.38+crag.r-.5+small.b*.47+slabs.a*.24));
    moss*=.59+.68*erosion+.22*small.r;
    ledge=needle?saturate(ledge*.831+surveyMoss*.631+.019):ledge;
    float trailing=smoothstep(.51,.88,warp.z+.37*small.g+.3*(1-erosion));
    ledge=max(ledge,trailing*(needle?.33:.79));
    moss=lerp(moss,moss*float3(1.45,1,.797),wallside);
    chalk*=lerp(float3(1,1,1),float3(.984,.879,.783),wallside);
    float3 mineral=lerp(chalk,moss,ledge);
    occ*=lerp(1,.635+.409*erosion+.14*small.r-.17*grooves,wall);
    n=normalize(lerp(n,carved,wall));
    albedo=lerp(albedo,min(mineral,1),wall);
    [branch] if(amount>0){
        albedo=lerp(albedo,mural,amount);
        n=normalize(lerp(n,tilt,amount));
        occ*=lerp(1,cavity,amount);
    }
}

