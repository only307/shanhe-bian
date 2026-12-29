    // Included in Renderer. Capture one reflection volume per signature
    // building, deliberately excluding that building itself. These are only
    // consulted by the material shaders, never by the background pass.
    double usageBefore=-1,usageAfter=-1,probeTime=0,probeMb=0;
    double videoUsage(){
        ComPtr<IDXGIDevice1> dx;ComPtr<IDXGIAdapter> adapter;ComPtr<IDXGIAdapter3> budget;
        if(FAILED(dev.As(&dx))||FAILED(dx->GetAdapter(&adapter))||FAILED(adapter.As(&budget)))return -1;
        DXGI_QUERY_VIDEO_MEMORY_INFO info{};
        if(FAILED(budget->QueryVideoMemoryInfo(0,DXGI_MEMORY_SEGMENT_GROUP_LOCAL,&info)))return -1;
        return info.CurrentUsage/1048576.;
    }
    void cityReflections(){
        constexpr int S=320,N=4;
        constexpr u32 leaders[]={PearlTower,ShanghaiTower,FinancialCentre,Jinmao};
        constexpr u32 blocks=PearlTower|ShanghaiTower|FinancialCentre|Jinmao|Downtown;
        Buffer rt,z;target(rt,S,S,hdr);target(z,S,S,hdr,true);
        D3D11_TEXTURE2D_DESC d={};
        d.Width=d.Height=S;d.ArraySize=6*N;d.SampleDesc.Count=1;d.Format=hdr;
        d.MiscFlags=D3D11_RESOURCE_MISC_GENERATE_MIPS|D3D11_RESOURCE_MISC_TEXTURECUBE;
        d.BindFlags=D3D11_BIND_SHADER_RESOURCE|D3D11_BIND_RENDER_TARGET;
        Tex maps;DX(dev->CreateTexture2D(&d,nullptr,&maps));maps->GetDesc(&d);
        for(int a=S;a>=1;a>>=1)probeMb+=a*a*4.*6*N/1048576.;
        D3D11_SHADER_RESOURCE_VIEW_DESC dv={};
        dv.Format=hdr;dv.ViewDimension=D3D11_SRV_DIMENSION_TEXTURECUBEARRAY;
        dv.TextureCubeArray.MipLevels=d.MipLevels;dv.TextureCubeArray.NumCubes=N;
        DX(dev->CreateShaderResourceView(maps.Get(),&dv,&cityLight));
        // Keep the reversed depth of every view for finite-distance glass
        // reflections. The original fixed projection is retained as a bound.
        D3D11_TEXTURE2D_DESC dz=d;
        dz.MipLevels=1;dz.Format=DXGI_FORMAT_R32_TYPELESS;
        dz.BindFlags=D3D11_BIND_SHADER_RESOURCE;dz.MiscFlags=D3D11_RESOURCE_MISC_TEXTURECUBE;
        Tex distances;DX(dev->CreateTexture2D(&dz,nullptr,&distances));
        dv.Format=DXGI_FORMAT_R32_FLOAT;dv.TextureCubeArray.MipLevels=1;
        DX(dev->CreateShaderResourceView(distances.Get(),&dv,&cityDepth));
        probeMb+=S*S*4.*6*N/1048576.;
        for(int i=0;i<N;i++){
            auto it=std::find_if(batches.begin(),batches.end(),[&](const Batch& b){return (b.flags&leaders[i])!=0;});
            if(it==batches.end())throw std::runtime_error("Rebuild the skyline mesh and illumination");
            V center=it->center.up(-it->half.y*.237f);
            for(int k=0;k<6;k++){
                Camera c{center,k==0?90.f:k==1?-90.f:k==5?180.f:0.f,k==2?90.f:k==3?-90.f:0.f,90};
                camera(c,0,false,false);f.right.w=1;f.up.w=1;f.mode.x=2;f.sun.w=76;
                f.pixel={1.f/S,1.f/S,S,S};upload();
                bind(&rt,&z,reversed.Get());ctx->ClearDepthStencilView(z.dsv.Get(),D3D11_CLEAR_DEPTH,0,0);
                rect(sky);collect(c,false,false);
                list.erase(std::remove_if(list.begin(),list.end(),[&](Draw item){
                    auto& b=batches[item.i];
                    return (b.flags&leaders[i])||!(b.flags&(blocks|Terrain))||item.key>sq(2780.f);
                }),list.end());
                renderList(mirror);
                ctx->OMSetRenderTargets(0,nullptr,nullptr);
                ctx->CopySubresourceRegion(maps.Get(),(i*6+k)*d.MipLevels,0,0,0,rt.tex.Get(),0,nullptr);
                ctx->CopySubresourceRegion(distances.Get(),i*6+k,0,0,0,z.tex.Get(),0,nullptr);
            }
        }
        ctx->GenerateMips(cityLight.Get());ctx->PSSetShaderResources(35,1,cityLight.GetAddressOf());
        ctx->PSSetShaderResources(50,1,cityDepth.GetAddressOf());
    }
