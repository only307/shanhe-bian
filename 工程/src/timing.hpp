#pragma once
// Optional, opt-in pass timing for developer builds. Queries are read after
// the entire sample, never while the previous frame is still being drawn.
struct Timing {
    enum Tick { Start, Pavement, River, Objects, Masks, Crowns, Solids, Water, Glows, Volume, Hdr, Finish, Temporal, Output, Count };
    static constexpr const char* names[Count]={"start","street","lake","prepass","masks","objects","crownsSky","water","glows","mist","bloom","grade","taa","detail"};
    using Q=ComPtr<ID3D11Query>;
    struct Sample {Q query;size_t draws=0,triangles=0;UINT64 tick=0;};
    ID3D11DeviceContext* context=nullptr;
    Q span;
    vector<std::array<Sample,Count>> data;
    int frame=0;
    void create(ID3D11Device* device,ID3D11DeviceContext* ctx,int n){
        context=ctx;
        D3D11_QUERY_DESC interval={D3D11_QUERY_TIMESTAMP_DISJOINT,0},stamp={D3D11_QUERY_TIMESTAMP,0};
        DX(device->CreateQuery(&interval,&span));
        data.resize(n);
        for(auto& row:data)for(auto& sample:row)DX(device->CreateQuery(&stamp,&sample.query));
    }
    void start(){
        frame=0;context->Begin(span.Get());
    }
    void mark(Tick tag,size_t calls,size_t triangles){
        auto& t=data[frame][tag];
        t.draws=calls;t.triangles=triangles;
        context->End(t.query.Get());
        if(tag==Output)++frame;
    }
    void stop(){context->End(span.Get());}
    static void header(std::ostream& csv){
        csv<<"view,frame,total";
        for(int k=1;k<Count;k++)csv<<','<<names[k]<<','<<names[k]<<"Draws,"<<names[k]<<"Triangles";
        csv<<"\n";
    }
    template<class T> void read(Q& q,T& result){
        for(int j=0;j<500;++j){
            HRESULT code=context->GetData(q.Get(),&result,sizeof(T),0);
            if(code==S_OK)return;
            DX(code);Sleep(1);
        }
        throw std::runtime_error("Timestamp query did not finish");
    }
    bool report(std::ostream& csv,std::string view){
        D3D11_QUERY_DATA_TIMESTAMP_DISJOINT interval={};
        read(span,interval);
        if(interval.Disjoint||interval.Frequency==0)return false;
        double scale=1000./double(interval.Frequency);
        for(int i=0;i<frame;i++){
            auto& row=data[i];
            for(auto& item:row)read(item.query,item.tick);
            csv<<view<<','<<i<<','<<(row[Output].tick-row[Start].tick)*scale;
            for(int j=1;j<Count;j++){
                csv<<','<<(row[j].tick-row[j-1].tick)*scale<<','<<(row[j].draws-row[j-1].draws)<<','<<(row[j].triangles-row[j-1].triangles);
            }
            csv<<'\n';
        }
        csv.flush();
        return true;
    }
};
