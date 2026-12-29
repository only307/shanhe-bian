// Optional hardware occlusion audit. Re-submit named batches against the
// exact depth, camera, jitter, time and index ranges from a completed scene.
// This runs only for -shots -sightcheck. Counts precede all air and lens effects.
struct DepthAudit {
    struct Group { std::string name; u32 begin=0,end=0; ComPtr<ID3D11Query> request; };
    vector<Group> groups;
    std::ofstream results;
    void open(Renderer& g,const fs::path& root){
        std::ifstream file(root/L"audit.txt");
        results.open(root/L"audit.csv");
        if(!file||!results)throw std::runtime_error("Provide build/audit.txt");
        Group group;
        D3D11_QUERY_DESC q{D3D11_QUERY_OCCLUSION,0};
        results<<"view";
        while(file>>group.name>>group.begin>>group.end){
            if(group.begin>group.end||group.end>=g.batches.size())throw std::runtime_error("Query batch outside scene");
            DX(g.dev->CreateQuery(&q,group.request.ReleaseAndGetAddressOf()));
            results<<','<<group.name;
            groups.push_back(group);
        }
        if(groups.empty())throw std::runtime_error("No batches to audit");
        results<<'\n';
    }
    void subtract(Renderer& g,const fs::path& root){
        // The normal shadow maps and building probes have already been built.
        // Only change subsequent rasterization for the diagnostic comparison.
        std::ifstream file(root/L"audit.txt");
        std::string name;
        u32 lo,hi;
        if(!file)throw std::runtime_error("Missing batch list for comparison");
        while(file>>name>>lo>>hi){
            if(lo>hi||hi>=g.batches.size())throw std::runtime_error("Invalid subtraction range");
            for(u32 k=lo;k<=hi;++k){
                g.batches[k].count=0;
                for(auto& range:g.levels[k])range.count=0;
                for(auto& range:g.lookout[k])range.count=0;
            }
        }
    }
    void test(Renderer& g,const Camera& c,const std::string& name){
        bool join=g.coalesce;
        g.coalesce=false;
        g.collect(c,false,false);
        g.coalesce=join;
        g.bind(nullptr,&g.depth,g.matching.Get());
        g.ctx->PSSetShader(nullptr,nullptr,0);
        for(auto& group:groups){
            g.ctx->Begin(group.request.Get());
            for(const auto& item:g.list)if(item.i>=group.begin&&item.i<=group.end){
                auto flags=g.batches[item.i].flags;
                if(flags&(Flying|Falling|Leaves|Glow))continue;
                g.ctx->VSSetShader((flags&FixedMesh)?g.vsFixed.Get():g.vs.Get(),nullptr,0);
                g.ctx->DrawIndexed(item.count,item.start,0);
            }
            g.ctx->End(group.request.Get());
        }
        g.ctx->OMSetRenderTargets(0,nullptr,nullptr);
        g.sync();
        results<<name;
        for(auto& group:groups){
            UINT64 pixels=0;
            HRESULT hr;
            while((hr=g.ctx->GetData(group.request.Get(),&pixels,sizeof(pixels),0))==S_FALSE)SwitchToThread();
            DX(hr); results<<','<<pixels;
        }
        results<<'\n'<<std::flush;
    }
};
