// Deterministic comparison of the actual D3D11 depth buffer and display
// output. Complement to the topological tests on alternate terrain meshes.
int testLookout(int w,int h,bool path=false){
    Renderer g;g.init(nullptr,w,h);g.reuseMirror=false;
    auto dir=records()/L"build";
    std::ofstream table(dir/(path?L"route-test.csv":L"lookout-test.csv")),
                  log(dir/(path?L"route-test.txt":L"lookout-test.txt"));
    table<<"case,x,y,z,yaw,pitch,fov,time,triangles_before,triangles_after,depth_max_metres,depth_changes,display_max_channel,display_changes,display_gt10,lake_depth_changes,lake_colour_changes,inside_lake,road_changes,glass_changes\n";
    auto rgba=g.staging();
    Tex depth;
    D3D11_TEXTURE2D_DESC d={};g.depth.tex->GetDesc(&d);
    d.BindFlags=0;d.MiscFlags=0;d.Usage=D3D11_USAGE_STAGING;d.CPUAccessFlags=D3D11_CPU_ACCESS_READ;
    DX(g.dev->CreateTexture2D(&d,nullptr,&depth));
    auto stage=[&](Buffer& buffer){
        Tex result;D3D11_TEXTURE2D_DESC desc{};
        buffer.tex->GetDesc(&desc);
        desc.BindFlags=desc.MiscFlags=0;
        desc.Usage=D3D11_USAGE_STAGING;
        desc.CPUAccessFlags=D3D11_CPU_ACCESS_READ;
        DX(g.dev->CreateTexture2D(&desc,nullptr,&result));
        return result;
    };
    auto lakeZ=stage(g.mirrorZ),lake=stage(g.mirrorRT);
    using Pixels=vector<u32>;
    Pixels zLake[2],hdrLake[2],road[2],shop[2];
    auto roadRaw=stage(g.roadRT),glassRaw=stage(g.shopRT);
    int worstRoad=0,worstShop=0;
    auto readLake=[&](Tex& tex,Pixels& p){
        D3D11_TEXTURE2D_DESC desc{};
        tex->GetDesc(&desc);
        p.resize(desc.Width*desc.Height);
        D3D11_MAPPED_SUBRESOURCE m{};
        DX(g.ctx->Map(tex.Get(),0,D3D11_MAP_READ,0,&m));
        for(u32 y=0;y<desc.Height;y++)
            memcpy(p.data()+y*desc.Width,(u8*)m.pData+y*m.RowPitch,desc.Width*4);
        g.ctx->Unmap(tex.Get(),0);
    };
    auto compare=[](const Pixels& a,const Pixels& b){
        int n=0;
        if(a.size()!=b.size())return -1;
        for(size_t i=0;i<a.size();i++)if(a[i]!=b[i])++n;
        return n;
    };
    int lakes=0,worstMirrorZ=0,worstMirrorColour=0;
    vector<V> cases={{0,59.125f,0}};
    for(int k=0;k<12;k++){
        V p=valley::dir(30.f*k)*2.459f;
        cases.push_back(p.top(footY(p.x,p.z)+1.625f+(k%2?-.016f:.016f)));
    }
    for(float z:{-10.98f,-8.03f,-4.19f})for(float x:{-1.78f,1.78f})
        cases.push_back(V{x,footY(x,z)+1.635f,z});
    if(path){
        cases.clear();
        for(float z:{-256.75f,-251.736f,-245.88f,-241.3f,-239.13f,-237.42f,-234.74f,-231.52f,
                     -223.64f,-221.2f,-219.2f,-210.8f,-198.4f,-184.6f,-168.9f}){
            float x=.14f;
            cases.push_back({x,footY(x,z)+1.625f,z});
        }
        for(float z:{-238.7f,-228.5f,-223.64f,-217.8f,-204.8f}){
            float x=z<-224?-4.98f:-9.44f;
            cases.push_back({x,footY(x,z)+1.623f,z});
        }
        for(float z:{-166.4f,-159.26f,-149.6f,-131.8f,-118.2f,-102.49f,-90.0f,-88.71f,-73.8f,
                     -51.7f,-36.27f,-18.93f,-11.1f,-2.14f}){
            float x=z==-90.0f?4.83f:-.713f;
            cases.push_back({x,footY(x,z)+1.637f,z});
        }
    }
    vector<u8> pix[2],dep[2];
    int n=0,mismatch=0,valid=0,worst=0,worstDepth=0;
    for(size_t site=0;site<cases.size();site++)for(int j=0;j<(path?8:24);j++){
        bool close=j>=12;
        float a=30*(j%12)+float(site)*14.17f+5.327f*int(close);
        const float angles[]={-29.3f,-8.72f,7.11f,18.62f,-49.21f,-15.2f};
        float pitch=angles[(site+j*5+(close?3:0))%6];
        Camera c{cases[site],a,pitch,close?31.f:55.2f};
        if(path){
            constexpr float yaw[]={0,-7,-43,-93,72,147,180,26};
            constexpr float tilt[]={2.35f,4.33f,6.7f,-8.14f,-12.6f,-28.41f,1.37f,-37.16f};
            a=c.yaw=yaw[j]+(j==1||j>=4?(int(site)%5-2)*1.34f:0);
            pitch=c.pitch=tilt[j]+(c.eye.z>-165&&j<2?10.73f:0);
            c.fov=(j==3||j==5)?31.f:c.eye.z>-74?55.2f:62.f;
        }
        int tri[2];
        float t=121.f+1.1987f*n;
        for(int pass=0;pass<2;pass++){
            // Fully clear the normally unobserved area beyond the scissor,
            // so both passes can compare every byte of the half-resolution view.
            constexpr float black[4]={};
            g.ctx->ClearDepthStencilView(g.mirrorZ.dsv.Get(),D3D11_CLEAR_DEPTH,0,0);
            g.ctx->ClearRenderTargetView(g.mirrorRT.rtv.Get(),black);
            if(path){
                g.ctx->ClearRenderTargetView(g.roadRT.rtv.Get(),black);
                g.ctx->ClearRenderTargetView(g.shopRT.rtv.Get(),black);
            }
            g.refineRanges=pass!=0;
            g.lakeCull=pass!=0;
            g.peakEnabled=pass!=0;g.reset=true;g.frame=3+u32(n%8);
            auto& pic=g.render(c,t);
            tri[pass]=(int)g.triangles;
            g.ctx->CopyResource(rgba.Get(),pic.tex.Get());
            g.ctx->CopyResource(depth.Get(),g.depth.tex.Get());
            g.ctx->CopyResource(lakeZ.Get(),g.mirrorZ.tex.Get());
            g.ctx->CopyResource(lake.Get(),g.mirrorRT.tex.Get());
            if(path){
                g.ctx->CopyResource(roadRaw.Get(),g.roadRT.tex.Get());
                g.ctx->CopyResource(glassRaw.Get(),g.shopRT.tex.Get());
                readLake(roadRaw,road[pass]);readLake(glassRaw,shop[pass]);
            }
            readLake(lakeZ,zLake[pass]);readLake(lake,hdrLake[pass]);
            g.copyFrame(rgba,pix[pass]);g.copyFrame(depth,dep[pass]);
        }
        if(g.viewRange.selected&&(path||detail::Lookout::inside(c.eye)))++valid;
        bool inLake=g.viewRange.selected&&detail::LakeSeat::inside(c.eye);
        lakes+=inLake;
        int lz=compare(zLake[0],zLake[1]),lh=compare(hdrLake[0],hdrLake[1]);
        worstMirrorZ=max(worstMirrorZ,lz);worstMirrorColour=max(worstMirrorColour,lh);
        int dd=0,dp=0,maxp=0,big=0;
        float maxz=0;
        if(memcmp(dep[0].data(),dep[1].data(),dep[0].size())){
            auto x=(const float*)dep[0].data(),y=(const float*)dep[1].data();
            for(int i=0;i<w*h;i++)if(x[i]!=y[i]){
                ++dd;
                float u=.055f/max(x[i],.0000001f),v=.055f/max(y[i],.0000001f);
                maxz=max(maxz,fabsf(u-v));
            }
        }
        if(memcmp(pix[0].data(),pix[1].data(),pix[0].size())){
            for(int i=0;i<w*h;++i){
                int e=0;
                for(int k=0;k<3;k++)e=max(e,abs(int(pix[1][i*4+k])-int(pix[0][i*4+k])));
                if(e>0)++dp;
                if(e>10)++big;
                maxp=max(maxp,e);
            }
        }
        worst=max(worst,maxp);worstDepth=max(worstDepth,dd);
        int dr=compare(road[0],road[1]),ds=compare(shop[0],shop[1]);
        worstRoad=max(worstRoad,dr);worstShop=max(worstShop,ds);
        if(dd||dp||lz||lh||dr||ds)++mismatch;
        table<<n<<','<<c.eye.x<<','<<c.eye.y<<','<<c.eye.z<<','<<a<<','<<pitch<<','<<c.fov<<','<<t
             <<','<<tri[0]<<','<<tri[1]<<','<<maxz<<','<<dd<<','<<maxp<<','<<dp<<','<<big<<','<<lz<<','<<lh<<','<<inLake<<','<<dr<<','<<ds<<'\n';
        if(++n%12==0)table.flush();
    }
    log<<utf8(g.desc.Description)<<" / "<<w<<" x "<<h<<" / D3D11 identical camera poses, sample sequence and animation times.\n"
       <<n<<" pose pairs, "<<valid<<" inside envelope, "<<mismatch<<" with any mismatch.\n"
       <<"Worst depth pixel count "<<worstDepth<<". Worst display delta "<<worst<<" / 255.\n";
    log<<"Lake volume: "<<lakes<<" poses, worst raw depth mismatch "<<worstMirrorZ
        <<", raw colour mismatch "<<worstMirrorColour<<".\n";
    if(path)log<<"Road and window colour mismatch "<<worstRoad<<" and "<<worstShop<<".\n";
    return valid!=n||mismatch||(!path&&!lakes)?4:0;
}
