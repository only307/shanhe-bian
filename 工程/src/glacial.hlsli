// Short optical paths around the snow line. The crest is a sample of the
// actual terrain mesh in local metres. The cloud moves with the upper wind.
// Eye-space bounds only reduce work, they never determine where the cloud is.
float3 capSpace(float3 xyz,float2 along){
    return float3(dot(xyz.xz,along),xyz.y,dot(xyz.xz,float2(-along.y,along.x)));
}
float4 spindrift(float3 ray,float dist,float2 pixel){
    float reveal=smoothstep(56,74.8,Sun.w);
    float4 outCloud=0;
    [branch] if(reveal>.001&&ray.z>.61&&ray.y>.192&&ray.y<.456&&ray.x>.088&&ray.x<.533&&dist>1413){
        const float3 peak=float3(503.68,659.05,1558.44);
        const float2 side=float2(.951534,-.307544);
        float3 eye=capSpace(Eye.xyz-peak,side);
        float3 v=capSpace(ray,side);
        float low=max(1,(-97-eye.z)/v.z);
        float high=min(dist,(104-eye.z)/v.z);
        float dt=max(0,high-low)/24;
        float3 mid=eye+v*(.5*(low+high));
        [branch] if(dt>.01&&mid.x>-62&&mid.x<341&&abs(mid.y)<148){
            const float3 sunLocal=capSpace(Sun.xyz,side);
            float time=Eye.w;
            float a=frac(rand(pixel+5.4)+.61803399*Mode.z);
            float fun=sin(time*.119);
            float3 drift=float3(-1.86,.012,.17)*time;
            float fwd=pow(saturate(dot(ray,Sun.xyz)),9);
            [loop] for(int j=0;j<24;j++){
                float3 p=eye+v*(low+dt*(j+a));
                float s=saturate((p.x+6)*.0041);
                float wake=smoothstep(-23,12,p.x)*smoothstep(288,111,p.x);
                float3 w=p+drift;
                w.x-=s*19.1;
                float4 body=Vapor.SampleLevel(Tile,w*float3(.00341,.0093,.00358),0);
                float4 frost=Vapor.SampleLevel(Tile,(w+.035*drift)*float3(.0134,.0317,.0145),0);
                float rise=-9.51+(-38.17+11.4*fun)*s+45*s*s;
                rise+=(body.w-.5)*57+(frost.x-.44)*15.7+6*sin(.038*w.x+.094*p.z);
                float r=length(float2((p.y-rise)/(10.7+15*s),(p.z-11-12*frost.y)/(14+25*s)));
                float shape=.68*body.x+.98*body.y+.46*frost.x+.34*frost.z;
                float density=wake*smoothstep(.971,1.361,shape-.247*r-.281*s+.098)*smoothstep(1.97,.66,r);
                [branch] if(density>.0002){
                    float4 porous=Vapor.SampleLevel(Tile,(w+sunLocal*11.1)*float3(.00341,.0093,.00358),0);
                    float base=saturate(.56+(p.y-rise)*.0313+.31*(body.z-.47));
                    float tSun=exp2(-1.22*density-.681*porous.x)*(1+.344*base);
                    float powder=1-exp2(-4.32*density);
                    float3 scatter=lerp(float3(.302,.193,.324),float3(.592,.343,.278),base);
                    scatter+=float3(1.34,.541,.232)*tSun*(.684+.35*powder+.6*fwd);
                    float layer=1-exp2(-.0276*dt*density);
                    outCloud+=float4(scatter,1)*(1-outCloud.a)*layer;
                }
            }
        }
    }
    return outCloud*reveal;
}
// A second, deeper band trapped between the foothills and the glaciated wall.
// Work only over the ray segment inside the slab. Sampled depths hide the
// cloud behind the front ridge at ~940 m while retaining it in the saddles.
float4 cirqueCloud(float3 ray,float dist,float2 pixel){
    float reveal=smoothstep(54,73,Sun.w);
    float4 sum=0;
    [branch] if(dist>881&&ray.y>.067&&ray.y<.342&&ray.x>-.333&&ray.x<.941&&ray.z>.32&&reveal>0){
        const float2 across=float2(.909961,-.414694);
        float3 start=capSpace(Eye.xyz,across),v=capSpace(ray,across);
        float a=max((887-start.z)/v.z,(174-start.y)/v.y);
        float b=min(dist,min((1481-start.z)/v.z,(407-start.y)/v.y));
        [branch] if(b>a){
            const int n=31;
            float step=(b-a)/n;
            float first=a+frac(rand(pixel.yx-59)+Mode.z*.61803399)*step;
            float3 lighting=capSpace(Sun.xyz,across);
            float toward=pow(saturate(dot(ray,Sun.xyz)),7);
            float3 flow=float3(-1.436,.006,.11)*Eye.w;
            float3 scale=float3(.00126,.00376,.00191);
            [loop] for(int i=0;i<n;i++){
                float3 p=start+v*(first+i*step);
                float3 q=p+flow;
                float4 body=Vapor.SampleLevel(Tile,q*scale,0);
                float4 billow=Vapor.SampleLevel(Tile,(q+.238*flow)*float3(.0045,.0096,.00673),0);
                float region=smoothstep(-710,-492,p.x)*smoothstep(719,332,p.x);
                float shelf=291-.00021*sq(p.x+157)+31.9*sin(.00939*p.x+.21)+.061*(p.z-1148);
                float level=shelf+(body.w-.5)*128+(billow.x-.5)*36;
                float t=(p.y-level)/(11.3+21.67*body.z);
                float broad=exp2(-1.72*sq(t))*exp2(-sq((p.z-1190)/158));
                float high=exp2(-3.41*sq(t-1.51))*exp2(-sq((p.z-1283)/134));
                float erosion=.68*body.x+.587*body.y+.37*billow.x+.347*billow.z;
                erosion+=.077*sin(.03321*p.x+.114*flow.x*.234+.012*p.z)+.05*cos(.0173*p.z-.0197*p.x);
                float amount=region*(smoothstep(.789,1.218,erosion)*broad+.52*high*smoothstep(.916,1.289,erosion));
                [branch] if(amount>.001){
                    float4 edge=Vapor.SampleLevel(Tile,(q+lighting*39.6)*scale,0);
                    float top=smoothstep(-1.1,1.33,t);
                    float cover=saturate(.832*amount+.831*edge.x+.25*edge.y-.128*top);
                    float optical=exp2(-cover*1.94);
                    float daylight=.32+.68*smoothstep(180,341,p.y+.11*p.x);
                    float3 lit=lerp(float3(.079,.132,.211),float3(.351,.243,.283),top);
                    float3 scatter=lit+float3(2.03,.986,.449)*optical*daylight*(.84+.89*toward);
                    float alpha=1-exp2(-step*amount*.00906);
                    sum+=float4(scatter,1)*(1-sum.a)*alpha;
                }
            }
            sum*=smoothstep(.067,.132,ray.y)*smoothstep(.342,.302,ray.y);
        }
    }
    return sum*reveal;
}
float4 upperAir(float3 v,float lengthRay,float2 uv){
    float4 upper=spindrift(v,lengthRay,uv);
    float4 middle=cirqueCloud(v,lengthRay,uv);
    return middle+(1-middle.a)*upper;
}
