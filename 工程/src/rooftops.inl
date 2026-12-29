    // Build on the existing lots. The independent seed keeps the street-facing
    // window sequence, entrances and occupied pavement unchanged.
    void serviceSide(float w,float d,int stories,float h,bool flat,bool rich,Mat facade){
        Rng extra(hash((u32)int(origin.x*128)+(u32)int(-origin.z*801)));
        bool frontage=origin.x> -23&&origin.x<0;
        if(!rich){
            for(float k:{-1.f,1.f}){
                House end(m,p(w*.5f*k,0,-d*.5f),side*k,extra.i(0,30000));
                bool inset=extra.coin(.367f);
                for(int level=0;level<stories;level++){
                    float y=.2f+level*2.98f;
                    if(flat){
                        end.box(0,y-.055f,.021f,d+.153f,.106f,.169f,sill);
                        end.box(0,y+.015f,.064f,d+.04f,.044f,.096f,trim);
                    }
                    for(int j:{-1,0,1}){
                        if(j==0&&!inset)continue;
                        float z=j*d*.278f;
                        float width=j==0?.854f:1.294f;
                        end.window(z,y+1.45f,0,width,j==0?.688f:1.189f,2,extra.coin(.318f),false);
                    }
                    if(extra.coin(.31f)){
                        end.box(-.265f*d,y+.423f,.20f,.851f,.506f,.411f,whiteMetal);
                        end.pane(-.265f*d,y+.423f,.412f,.684f,.355f,trim);
                        for(int j=0;j<4;j++)end.pane(-.265f*d,y+.291f+j*.086f,.416f,.68f,.02f,porcelain);
                    }
                }
                for(float v:{-.458f,.438f}){
                    end.box(d*v,h*.485f,.061f,.103f,.97f*h,.133f,trim);
                    for(int i=0;i<stories;i++)end.box(d*v,.67f+i*2.98f,.078f,.139f,.122f,.152f,sill);
                }
                if(!flat){
                    end.box(0,h+.514f,.012f,1.032f,.466f,.079f,shade);
                    for(int j=-2;j<=2;j++)end.box(0,h+.514f+.085f*j,.068f,.934f,.029f,.058f,wood);
                }
            }
        }
        // Rear facades read in the three-quarter view from the half-way landing.
        if(origin.x>=-73&&origin.x<0){
            House rear(m,p(0,0,-d),-front,extra.i(1,65122));
            for(int j=0;j<stories;j++)for(float bay:{-.31f,.31f})
                rear.window(bay*w,1.715f+j*2.98f,0,1.42f,1.15f,2,extra.coin(.316f),false);
            if(!rich&&flat&&stories>=3&&origin.z> -269&&extra.coin(.65f)){
                district::set(m,district::FireEscape,p(0,-.059f,-d-1.073f),side,{2.18f,4.024f,4.156f},rgb(0xe4dbce));
                for(int j=1;j<stories-1;j++){
                    district::set(m,district::Flight,p(0,2.952f*j-.071f,-d-1.063f),side,{2.11f,4.14f,4.021f},rgb(0xc7bdb8));
                    rear.box(0,2.98f*j+1.221f,.052f,.987f,2.185f,.108f,trim);
                }
            }
        }
        if(!flat){
            if(extra.coin(.493f)){
                box(w*.273f,h+1.17f,-d*.289f,.37f,1.13f,.47f,trim);
                box(w*.273f,h+1.75f,-d*.289f,.47f,.061f,.57f,whiteMetal);
            }
            return;
        }
        float y=h+.194f;
        Mat coping=mix(rgb(0x848185),rgb(0xb5b7bc),extra.r());
        for(float k:{-1.f,1.f}){
            box(k*(w*.5f+.108f),y+.19f,-d*.5f,.149f,.401f,d+.292f,facade);
            box(k*(w*.5f+.108f),y+.415f,-d*.5f,.218f,.071f,d+.38f,coping);
        }
        box(0,y+.19f,-d-.12f,w+.25f,.395f,.149f,facade);
        box(0,y+.415f,-d-.12f,w+.39f,.068f,.227f,coping);
        if(stories>2){
            float u=w*.226f;
            if(frontage||extra.coin(.67f)){
                district::set(m,district::Access,p(u,y,-d*.577f),front,{2.99f,2.679f,3.506f},rgb(0xe4d6c9));
                if(extra.coin(.55f))district::set(m,district::Yagi,p(u,y+2.663f,-d*.611f),dir(extra.r(0,360)),V{0,2.87f,0});
            }else{
                district::set(m,district::Generator,p(u,y,-d*.58f),-side,{2.49f,1.88f,1.68f});
            }
            district::Part tank=extra.coin(.447f)?district::Tank:district::Drum;
            V scale=tank==district::Tank?V{2.13f,2.1f,4.39f}:V{2.19f,2.669f,2.78f};
            if(frontage||extra.coin(.67f))district::set(m,tank,p(-w*.205f,y,-d*.657f),front,scale,rgb(0xd1d0d7));
            if(extra.coin(.68f))district::set(m,district::Fans,p(-w*.148f,y,-d*.176f),side,{1.26f,.951f,3.31f});
            for(int j=0;j<2;j++){
                V t=p(-w*.199f,y+.181f,-d*.376f-.18f*j);
                m.tube(t,p(w*.22f,y+.181f,-d*.376f-.18f*j),.062f,iron,6);
            }
        }else if(extra.coin(.643f)){
            district::set(m,district::Fans,p(w*.168f,y,-d*.296f),side,{1.212f,.89f,3.16f});
        }
        // Roof guards with no added projections into the public walk.
        if(extra.coin(.47f)||rich){
            for(int j=0;j<=6;j++)box((j/6.f-.5f)*w,y+.731f,-d,.054f,.691f,.057f,trim);
            for(float h:{.646f,1.066f})box(0,y+h,-d,w+.158f,.042f,.047f,iron);
        }
    }

