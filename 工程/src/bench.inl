// Included by game.cpp inside namespace valley. Quick three-view throughput diagnostic.
// These independent camera sweeps are never used by the uncut acceptance run.
int probe(Opt opt,int w,int h){
    App app;
    bool display=!opt.find(L"-offscreen");
    double s=now();
    if(display)app.open(w,h,true);
    Renderer g;g.init(app.window,w,h);
    g.reuseMirror=!opt.find(L"-fullwater");
    g.render(Walker().camera(),0);g.present(0);g.sync();
    if(display){app.show();ShowWindow(app.window,SW_SHOWNOACTIVATE);}
    auto dir=records()/L"build";
    std::ofstream summary(dir/L"probe.txt");
    summary<<utf8(g.desc.Description)<<" | "<<w<<"x"<<h<<" | display "<<int(IsWindowVisible(app.window))<<" startup "<<now()-s<<"s\n";
    struct Point {double t,dt,cpu,present;float yaw;int calls,tri;};
    int seconds=std::clamp(opt.num(L"-seconds",8),1,120);
    std::ofstream output(dir/L"probe.csv");
    output<<"scene,time,ms,render,present,yaw,calls,triangles\n";
    for(int j=0;j<3;j++){
        g.reset=true;
        vector<Point> frames;
        frames.reserve(48000);
        auto sweep=[&](float t){
            V2 p=j==0?V2{.14f,-231.63f}:j==1?V2{4.8f,-89.f}:V2{};
            float yaw=j==0?(-1+78*sinf(t*.872f)):j==1?(188+82*sinf(.963f*t)):(360*t/seconds);
            return Camera{{p.x,footY(p.x,p.y)+1.625f,p.y},yaw,j==0?2.f:-6.3f,62};
        };
        for(int k=0;k<4;k++){g.render(sweep(-.05f+.0125f*k),0);g.present();}
        double start=now(),last=start;
        while(app.messages()&&last-start<seconds){
            double t=last-start;
            Camera c=sweep((float)t);
            g.render(c,(float)t);
            double b=now();g.present(opt.find(L"-uncapped")?0:1);
            if(!display&&(frames.size()&3)==3)g.sync();
            double end=now();
            frames.push_back({t,1000*(end-last),1000*(b-last),1000*(end-b),c.yaw,(int)g.drawcalls,(int)g.triangles});
            last=end;
        }
        if(frames.empty())return 3;
        vector<double> elapsed;int over=0;
        output<<std::fixed<<std::setprecision(5);
        for(auto r:frames){
            output<<j<<','<<r.t<<','<<r.dt<<','<<r.cpu<<','<<r.present<<','<<r.yaw<<','<<r.calls<<','<<r.tri<<'\n';
            elapsed.push_back(r.dt);over+=r.dt>1000./30.;
        }
        std::sort(elapsed.begin(),elapsed.end());
        summary<<std::fixed<<std::setprecision(3)<<j<<": fps "<<frames.size()/(last-start)<<" | ms p50 "<<elapsed[elapsed.size()/2]<<" p95 "<<elapsed[(elapsed.size()-1)*95/100]<<" p99 "<<elapsed[(elapsed.size()-1)*99/100]<<" max "<<elapsed.back()<<" | >33.3ms "<<over<<"/"<<frames.size()<<"\n"<<std::flush;
    }
    return 0;
}
