// Integrate extinction through two banks of fog attached to the river basin
// and a layer of sunlit haze. The end of each ray is the depth-tested scene.
float3 lowCloud(float3 rel,float dist,float2 pixel){
    float reveal=smoothstep(38,73,Sun.w);
    float3 v=rel/max(.01,dist);
    float3 total=0;
    [branch] if(reveal>.001&&dist>63&&abs(v.y)<.63){
        float weight=smoothstep(.59,.29,abs(v.y));
        float jitter=frac(rand(pixel)+.61803399*Mode.z);
        float lengthRay=min(1460,dist-61);
        float time=Eye.w;
        float3 wind=float3(.43,.031,-.171)*time;
        float sun=pow(saturate(dot(Sun.xyz,v)),4);
        float extinction=1;
        float haze=0,illum=0;
        const int SAMPLES=36;
        [loop] for(int k=0;k<SAMPLES;k++){
            float q=(k+jitter)/SAMPLES;
            float d=61+lengthRay*q*(.57+.43*q);
            float ds=(lengthRay/SAMPLES)*(.57+.86*q);
            float3 p=Eye.xyz+v*d;
            float2 xz=p.xz;
            float west=smoothstep(133,294,-p.x)*smoothstep(-158,-18,p.z);
            float north=smoothstep(154,375,p.z)*smoothstep(718,213,p.x);
            float meadow=smoothstep(95,312,p.x)*smoothstep(-127,108,p.z);
            float wall=smoothstep(-118,-447,p.z)*smoothstep(-51,161,p.x)*smoothstep(507,224,p.x);
            float humid=max(max(west,north),max(meadow*.43,wall*.39));
            float range=smoothstep(122,331,d)*smoothstep(1520,967,d);
            float3 loc=p-wind;
            loc.xz=float2(.87*loc.x-.49*loc.z,.49*loc.x+.87*loc.z);
            float4 macro=Vapor.SampleLevel(Tile,loc*float3(.00108,.00291,.00191),0);
            float4 detail=Vapor.SampleLevel(Tile,(loc-.227*wind)*float3(.00457,.0091,.00632),0);
            float mountain=smoothstep(88,481,p.x)*smoothstep(131,503,p.z);
            float h=12+.032*d+44*(macro.w-.43)+10*(detail.x-.49)+mountain*(26+.071*d)+.11*p.z*west;
            // In the karst basin mist follows the bends. Keep a band of clear
            // air between the low river wisps and the cloud behind the crests.
            float karst=west*smoothstep(47,239,p.z+257)*smoothstep(971,448,p.z);
            h+=karst*((.146*d+12)*(macro.z-.52)-.012*d);
            float thickness=(6+.0151*d)*(1-.232*karst);
            float bank=exp2(-1.33*sq((p.y-h)/thickness));
            float ridge=exp2(-1.23*sq((p.y-(h+32+.069*d+49*(macro.x-.45)))/(thickness*1.45)));
            float body=macro.x*.79+detail.x*.39+.13*detail.z;
            float density=smoothstep(.412,.87,body)*bank;
            density+=ridge*smoothstep(.568,.87,.69*macro.y+.47*detail.x+.12*detail.y)*.68;
            float mist=range*humid*density*lerp(.74,1.28,macro.z)*(1-karst*.21);
            // A lower shelf along the Li River catches the warm sky even on
            // the shadowed side of a ridge. It moves with the prevailing wind.
            float sheet=exp2(-sq((p.y-8-13*macro.x-.019*d)/(4+.0079*d)));
            mist+=west*range*sheet*.46*smoothstep(.30,.67,detail.y*.48+macro.x*.69);
            // Moist air crossing the shadowed steps of Wulingyuan.
            // An uneven rim of vapour catches the grazing sun below the arch.
            float riverGorge=smoothstep(137,359,p.z)*smoothstep(933,652,p.z)
                             *smoothstep(96,-11,p.x)*smoothstep(-451,-259,p.x);
            float rise=40+.0526*d+63*(macro.z-.523)+19*(detail.g-.42);
            float wisp=exp2(-sq((p.y-rise)/(7.677+.0124*d)));
            mist+=riverGorge*wisp*smoothstep(.35,.732,macro.w*.41+detail.y*.713)*.874;
            float dust=0;
            [branch] if(xz.x>102&&xz.x<950&&xz.y<102&&xz.y> -537&&p.y>11&&p.y<236){
                float2 direction=float2(.446,.895);
                float4 bed=windborne(xz+direction*6.78);
                float up=p.y-261*bed.x;
                float advect=sin(p.z*.033+time*.27)*2.64;
                float4 fines=Vapor.SampleLevel(Tile,(p+float3(direction.x,.023,direction.y)*time*2.16)*float3(.0069,.0193,.00276),0);
                float envelope=exp2(-sq((up-6.02-advect)/(8.17+macro.x*5.32)));
                float grains=smoothstep(.43,.834,.806*fines.y+.241*fines.z+.311*detail.x);
                dust=bed.g*envelope*grains*smoothstep(102,214,p.x)*smoothstep(960,650,p.x);
                mist+=dust*.634;
            }
            float3 pos=shadowCoord(lightPos(p),Shadow2);
            float trans=Shade2.SampleCmpLevelZero(Comparison,pos.xy,pos.z-.000117);
            float exposed=saturate(.54+(p.y-h)/thickness*.22-.49*mist);
            float gap=cloudBreak(p);
            float albedo=(.49*trans+.25*exposed+.26*smoothstep(.31,.69,detail.z)+.434*dust);
            albedo*=.591+.837*gap;
            float beta=ds*.00503*mist;
            float absorb=1-exp2(-1.4427*beta);
            float contribution=extinction*absorb;
            illum+=contribution*albedo;
            // Suspended pollen is brightest within a few metres of the
            // sunny pastures. Its depth is evaluated over the *terrain*, so
            // the lateral shafts have a real volume when seen in profile.
            float vapor=range*(.81+.28*humid)*(.154+1.47*gap);
            [branch] if(sun>.154&&p.x>54&&p.x<509&&abs(p.z)<412&&p.y<205){
                float4 bankAt=Bank.SampleLevel(Edge,p.xz/1024+.5,2);
                float dh=p.y-255*bankAt.b;
                float cone=smoothstep(.154,.983,sun);
                float reach=smoothstep(54,155,p.x)*smoothstep(506,395,p.x)*smoothstep(401,250,abs(p.z));
                float localDepth=smoothstep(201,140,p.y)*exp2(-sq((dh-12-9*detail.x)/(6.7+24*macro.z)));
                float pollen=smoothstep(.382,.656,.68*macro.w+.306*detail.y);
                vapor+=cone*localDepth*reach*(.21+1.03*pollen)*gap*gap*12.2;
            }
            haze+=ds*.00019*extinction*trans*(.69+.35*macro.w)*vapor;
            extinction*=1-absorb;
        }
        total=float3((1-extinction)*.67,illum*.67,haze)*reveal*weight;
    }
    return total;
}
// Wind spills small, broken cloud banks up both open flanks of the climb.
// We do not clear, cover or tint the walking surface when passing them.
// Sample a shorter, denser interval than the diffuse, kilometre-long valley.
float3 updraft(float3 v,float dist,float2 pixel,float3 beyond){
    float along=smoothstep(13,32,Sun.w)*smoothstep(71.6,53,Sun.w);
    float3 fog=0;
    [branch] if(along>.001 && dist>13 && v.y<.42){
        float reach=min(dist-12,218);
        float t=Eye.w;
        float3 wind=float3(.637,-.013,-.334)*t;
        float flicker=frac(rand(pixel.yx+127)+.618034*Mode.z);
        float trans=1;
        float lit=0,beams=0;
        float warmth=pow(saturate(dot(v,Sun.xyz)),7);
        [loop] for(int k=0;k<28;k++){
            float u=(k+flicker)/28;
            float lengthRay=12+reach*u*(.574+.426*u);
            float3 p=Eye.xyz+v*lengthRay;
            float range=smoothstep(12.7,35.8,abs(p.x))*smoothstep(222,147,abs(p.x));
            range*=smoothstep(-175,-93,p.z)*smoothstep(122,35,p.z)*smoothstep(63,46,p.y)*smoothstep(2,9,p.y);
            [branch] if(range>.0006){
                float3 drift=p-wind;
                float4 broad=Vapor.SampleLevel(Tile,(drift+float3(167,.3,99))*float3(.00342,.00561,.00331),0);
                float3 curl=drift+12.42*(broad.xzy-.5)-.117*wind;
                float4 fine=Vapor.SampleLevel(Tile,curl*float3(.0117,.024,.0081),0);
                float base=2.6*sin(.073*p.x+.041*p.z-.076*t)+17.8+.091*(p.z+138)+14.56*(broad.w-.51)+4.15*(fine.x-.561);
                float h=(p.y-base)/(3.01+5.87*broad.x);
                float envelope=exp2(-1.33*h*h);
                float body=.538*broad.x+.249*broad.y+.356*fine.x+.145*fine.y;
                float density=envelope*smoothstep(.523,.823,body);
                float sheet=exp2(-1.49*sq((p.y-base-12.6-17*(broad.y-.5))/(3.16+2.14*fine.x)));
                density+=.718*sheet*smoothstep(.565,.835,broad.w*.68+fine.y*.59);
                float thickness=range*reach*(.574+.852*u)/28;
                float3 s=shadowCoord(lightPos(p),Shadow1);
                float exposed=Shade1.SampleCmpLevelZero(Comparison,s.xy,s.z-.000083);
                float a=1-exp2(-.0336*thickness*density);
                float pale=saturate(.61+.49*h-.45*density+.291*(fine.x-.45));
                float source=.199+.247*pale+.233*exposed+.792*warmth;
                lit+=a*trans*source;
                beams+=thickness*trans*exposed*.0024*(.16+.84*density);
                trans*=1-a;
            }
        }
        fog=float3(1-trans,lit,beams)*along*.743;
    }
    return fog+beyond*(1-fog.x);
}
float3 atmosphere(float3 c,float3 dir,float3 fog){
    float toward=saturate(dot(Sun.xyz,dir));
    float skyLight=pow(toward,2.42);
    float3 low=lerp(float3(.123,.18,.254),float3(.303,.211,.22),skyLight);
    float3 high=lerp(float3(.281,.341,.397),float3(1.21,.67,.294),skyLight);
    high+=float3(.22,.077,.023)*pow(toward,12);
    float3 saturated=lerp(float3(.092,.124,.178),float3(.32,.197,.139),skyLight);
    float arid=smoothstep(.732,.941,dot(dir.xz,float2(.93358,-.35837)));
    low=lerp(low,float3(.367,.205,.146),arid*.84);
    high=lerp(high,float3(1.364,.751,.339),arid*.86);
    float rise=1-smoothstep(47.5,71.86,Sun.w);
    low=lerp(low,float3(.241,.179,.271),rise*(.77-.34*skyLight));
    high=lerp(high,lerp(float3(.396,.296,.438),float3(1.41,.716,.34),skyLight),rise*.783);
    float3 shafts=saturated*(.55+.86*pow(toward,21))*fog.z;
    shafts*=lerp(float3(1,1,1),float3(1.46,1.21,.85),pow(toward,12));
    return c*(1-fog.x)+low*fog.x+high*fog.y+shafts;
}

