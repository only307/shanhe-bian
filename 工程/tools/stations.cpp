// Standalone GPU/CPU diagnostic. The shipping EXE and its data are not modified.
// Each trace oscillates through an observed frame-time outlier. Camera poses are
// independent of player input. This is a timing test, not the acceptance video.
#include "../src/game.cpp"
namespace valley {
struct SampleZone {
    const char* label;float x,z,yaw,pitch,zRange,yawRange,seconds;
    Camera view(float t)const {
        float a=6.283185307f*t/seconds;
        float k=sinf(a),pz=z+k*zRange,angle=yaw+k*yawRange;
        return Camera{{x,footY(x,pz)+1.625f,pz},angle,pitch,62};
    }
};
int localTiming(){
    const SampleZone zones[]={
        {"crest",.00675f,-8.856f,0,5.336f,4.7f,0,6.7f},
        {"rim-west",-.00656f,2.38488f,-49.625f,-2.78f,0,12.f,6.6f},
        {"rim-east",-.00286f,2.38855f,38.26f,-2.78f,0,12.f,6.6f},
        {"look-down",-.00286f,.00125f,178.87f,-9.05f,0,12.f,6.4f},
        {"descent",-.001f,-44.43f,180,-20.16f,13.8f,0,8.f}};
    App app;app.open(1920,1080,true);
    Renderer g;g.init(app.window,1920,1080);
    sound::Output quiet;quiet.start();
    std::ofstream log("stations.txt"),csv("stations.csv");
    if(!log||!csv)throw std::runtime_error("Output unavailable");
    log<<utf8(g.desc.Description)<<" / 1920 x 1080 / hidden window, Present(1) / actual QPC intervals, asynchronous D3D11 GPU queries.\n"
       <<"Motion = sinusoid around recorded spots, 4 complete cycles each. GPU -1 means unavailable. Time restarts for each zone.\n";
    csv<<"zone,seconds,ms,cpu_submit_ms,present_ms,gpu_ms,x,y,z,yaw,pitch,calls,triangles\n"
       <<std::fixed<<std::setprecision(6);
    struct Sample {double t,total,submission,swap,gpu;Camera cam;size_t draws,tri;};
    Stamp clock[48];for(auto& s:clock)s.init(g);
    constexpr int cycles=4;
    for(auto& z:zones){
        g.reset=true;g.render(z.view(0),0);g.present(0);g.sync();
        for(int k=0;k<12;k++){g.render(z.view(0),0);g.present(1);}
        vector<Sample> frames;frames.reserve(30000);
        auto collect=[&](Stamp& stamp){
            if(stamp.target>=0){frames[stamp.target].gpu=stamp.delta(g);stamp.target=-1;}
        };
        double first=now(),prev=first,end=first;
        while(end-first<cycles*z.seconds){
            double b=now(),t=b-first;
            if(!frames.empty())frames.back().total=(b-prev)*1000;
            prev=b;
            if(!app.messages())return 3;
            auto& stamp=clock[frames.size()%48];collect(stamp);
            auto c=z.view((float)t);
            stamp.before(g);g.render(c,(float)t);stamp.after(g,(int)frames.size());
            double submitted=now();g.present(1);end=now();
            frames.push_back({t,(end-b)*1000,(submitted-b)*1000,(end-submitted)*1000,-1,c,g.drawcalls,g.triangles});
        }
        g.sync();for(auto& s:clock)collect(s);
        vector<double> dt,gpu;int over=0;
        size_t a=0,b=0,minimum=frames.size();
        for(const auto& f:frames){
            csv<<z.label<<','<<f.t<<','<<f.total<<','<<f.submission<<','<<f.swap<<','<<f.gpu<<','
               <<f.cam.eye.x<<','<<f.cam.eye.y<<','<<f.cam.eye.z<<','<<f.cam.yaw<<','<<f.cam.pitch<<','<<f.draws<<','<<f.tri<<'\n';
            dt.push_back(f.total);if(f.total>1000./30.)over++;
            if(f.gpu>=0)gpu.push_back(f.gpu);
            if(f.t+1<=end-first){
                while(b<frames.size()&&frames[b].t<f.t+1)b++;
                minimum=min(minimum,b-a);
            }
            ++a;
        }
        std::sort(dt.begin(),dt.end());std::sort(gpu.begin(),gpu.end());
        log<<std::fixed<<std::setprecision(3)<<z.label<<" at z "<<z.z<<" +/-"<<z.zRange<<" m, yaw "<<z.yaw
            <<" +/-"<<z.yawRange<<" deg, pitch "<<z.pitch<<" / "<<frames.size()<<" frames, "<<frames.size()/(end-first)
            <<" fps, min1s "<<minimum<<", p99 "<<dt[dt.size()*99/100]<<" ms, max "<<dt.back()<<" ms, over 33.33 "<<over
            <<" / GPU valid "<<gpu.size();
        if(!gpu.empty())log<<", median "<<gpu[gpu.size()/2]<<" ms, p99 "<<gpu[gpu.size()*99/100]<<" ms, max "<<gpu.back()<<" ms";
        log<<'\n'<<std::flush;csv.flush();
    }
    log<<"Complete\n";return 0;
}
}
int wmain() {
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    CoInitializeEx(nullptr,COINIT_MULTITHREADED);
    int result=1;
    try{result=valley::localTiming();}catch(const std::exception& e){fprintf(stderr,"%s\n",e.what());}
    CoUninitialize();return result;
}
