// Narrow, repeated angular sweeps around two expensive views. This development
// diagnostic has no clock queries or impact in normal play or the tour benchmark.
struct Stamp {
    ComPtr<ID3D11Query> clock,a,b;
    int target=-1;
    void init(Renderer& g){
        D3D11_QUERY_DESC d{D3D11_QUERY_TIMESTAMP_DISJOINT,0};
        DX(g.dev->CreateQuery(&d,&clock));d.Query=D3D11_QUERY_TIMESTAMP;
        DX(g.dev->CreateQuery(&d,&a));DX(g.dev->CreateQuery(&d,&b));
    }
    void before(Renderer& g){g.ctx->Begin(clock.Get());g.ctx->End(a.Get());}
    void after(Renderer& g,int index){g.ctx->End(b.Get());g.ctx->End(clock.Get());target=index;}
    double delta(Renderer& g){
        D3D11_QUERY_DATA_TIMESTAMP_DISJOINT freq{};
        uint64_t t0=0,t1=0;
        auto read=[&](ID3D11Query *p,void* data,UINT size){
            HRESULT r=g.ctx->GetData(p,data,size,D3D11_ASYNC_GETDATA_DONOTFLUSH);
            DX(r);return r==S_OK;
        };
        if(!read(clock.Get(),&freq,sizeof(freq))||freq.Disjoint||!freq.Frequency||
           !read(a.Get(),&t0,sizeof(t0))||!read(b.Get(),&t1,sizeof(t1))||t1<t0)return -1;
        return 1000.*(t1-t0)/freq.Frequency;
    }
};
int sweepTest(Opt opt,int w,int h){
    App app;app.open(w,h,true);
    Renderer g;g.init(app.window,w,h);
    auto dir=records()/L"build";
    std::ofstream output(dir/L"sweep.csv");
    std::ofstream log(dir/L"sweep.txt");
    output<<"station,seconds,ms,render_ms,present_ms,gpu_ms,yaw,calls,triangles\n"<<std::fixed<<std::setprecision(6);
    log<<utf8(g.desc.Description)<<" / "<<w<<" x "<<h<<" / QPC before render to Present / GPU queries (negative = unavailable)\n";
    int cycles=std::clamp(opt.num(L"-cycles",4),1,20);
    constexpr int size=32;
    Stamp clock[size];for(auto& c:clock)c.init(g);
    sound::Output quiet;quiet.start();
    struct Point{double t,dt,render,present,gpu;float yaw;size_t calls,tri;};
    for(int i=0;i<2;i++){
        float center=i?158.f:48.f;
        float period=i?6.2f:8.25f;
        auto make=[&](float t){
            float z=i?2.385f:-.0034f;
            float yaw=center+9*sinf(6.28318531f*t/period)*(i?-1:1);
            return Camera{{-.0063f,footY(-.0063f,z)+1.625f,z},yaw,i?-2.78f:.36f,62};
        };
        g.reset=true;
        g.render(make(0),0);g.present(0);g.sync();
        if(!i)ShowWindow(app.window,SW_SHOWNOACTIVATE);
        for(int k=0;k<12;k++){g.render(make(0),0);g.present();}
        vector<Point> frames;frames.reserve(96000);
        auto retrieve=[&](Stamp& c){
            if(c.target!=-1){frames[c.target].gpu=c.delta(g);c.target=-1;}
        };
        double start=now(),end=start;
        while(end-start<period*cycles){
            if(!app.messages()||IsIconic(app.window))return 6;
            double before=now(),t=before-start;
            auto& s=clock[frames.size()%size];retrieve(s);
            auto view=make((float)t);
            s.before(g);g.render(view,float(t));s.after(g,(int)frames.size());
            double ready=now();g.present();end=now();
            frames.push_back({t,1000*(end-before),1000*(ready-before),1000*(end-ready),-1,view.yaw,g.drawcalls,g.triangles});
        }
        g.sync();
        for(auto& c:clock)retrieve(c);
        vector<double> gpu,cpu;
        int over=0;
        for(auto& f:frames){
            output<<i<<','<<f.t<<','<<f.dt<<','<<f.render<<','<<f.present<<','<<f.gpu<<','<<f.yaw<<','<<f.calls<<','<<f.tri<<'\n';
            cpu.push_back(f.dt);
            over+=f.dt>1000./30;
            if(f.gpu>=0)gpu.push_back(f.gpu);
        }
        std::sort(cpu.begin(),cpu.end());std::sort(gpu.begin(),gpu.end());
        log<<std::fixed<<std::setprecision(3)<<(i?"rim":"centre")<<" at "<<center<<" +/-9 deg / "<<cycles<<" cycles / fps "<<frames.size()/(end-start)
           <<" / frames "<<frames.size()<<" p99 "<<cpu[cpu.size()*99/100]<<"ms max "<<cpu.back()<<"ms over 33.33 "<<over<<" / GPU valid "<<gpu.size();
        if(!gpu.empty())log<<" median "<<gpu[gpu.size()/2]<<"ms p99 "<<gpu[gpu.size()*99/100]<<"ms max "<<gpu.back()<<"ms";
        log<<'\n'<<std::flush;
    }
    log<<"Complete\n";return 0;
}
