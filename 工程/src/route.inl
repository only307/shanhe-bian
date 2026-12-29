// Included by game.cpp inside valley. A QA route drives Walker in real time.
// Normal play never uses this file's camera directions, key states or timing.
struct Route {
    struct Step {
        const char* name;
        float yaw,pitch,duration;
        V2 direction{};
        float destination=0;
        bool run=false,stroll=false,sweep=false,magnify=false;
    };
    vector<Step> path;
    size_t index=0;
    float age=0,fromYaw=0,fromPitch=2.35f,fromPosition=Start;
    double motionStopped=-1;
    bool starting=true,success=false;
    int passed=0;
    float largestError=0;
    const char* label()const{return path[min(index,path.size()-1)].name;}
    const char* phase="street";
    void pan(float yaw,float pitch,float seconds,bool sweep=false,bool zoom=false){
        path.push_back({phase,yaw,pitch,seconds,{},0,false,false,sweep,zoom});
    }
    void wait(float seconds){auto last=path.back();pan(last.yaw,last.pitch,seconds,false,last.magnify);}
    void line(V2 direction,float target,float pitch,bool run=false,bool slow=false){
        path.push_back({phase,path.empty()?0:path.back().yaw,pitch,0,direction,target,run,slow});
    }
    void north(float z,float pitch,bool run=false,bool slow=false){line({0,1},z,pitch,run,slow);}
    void south(float z,float pitch,bool run=false){line({0,-1},-z,pitch,run);}
    void sideways(float x,float pitch){line({x>1?1.f:-1.f,0},x>1?x:-x,pitch);}
    void regular(){
        pan(0,2.35f,1.44f);
        north(-231.54f,3.31f);
        pan(-57.6f,5.86f,2.98f);wait(1.48f);
        pan(0,1.72f,2.98f);
        north(-218.32f,1.94f);
        pan(65,1.5f,3.03f);wait(2.73f);
        pan(0,4.75f,3.13f);
        north(-192.3f,6.81f,true);
        north(-170.22f,11.87f);
        phase="rise";
        north(-104.52f,15.14f,true);
        north(-95.19f,9.08f);
        phase="lookback";
        sideways(4.774f,2.12f);
        pan(162.6f,-12.39f,7.23f,true);wait(1.58f);
        pan(181.8f,-13.93f,1.99f);wait(.58f);
        pan(181.8f,-13.93f,.68f,false,true);wait(3.16f);
        pan(181.8f,-13.93f,.77f);
        pan(0,6.74f,7.81f,true);
        sideways(0,10.33f);
        phase="upper";
        north(-21.73f,14.8f,true);
        north(-7.62f,5.12f);
        phase="arrival";
        north(0,.36f,false,true);wait(2.78f);
        phase="centre360";
        pan(360,.36f,55.6f,true);
        phase="to_rim";
        wait(1.1f);
        north(Collider::circle-.103f,-2.78f,false,true);wait(1.86f);
        phase="rim360";
        pan(0,-2.78f,41.5f,true);
        phase="leaving";
        wait(1.22f);
        south(0,-1.26f);
        pan(180,-9.1f,7.26f,true);wait(1.57f);
        phase="descent";
        south(-15.55f,-20.71f);
        south(-82.1f,-19.45f,true);
        south(-99.16f,-13.5f,true);
        south(-163.13f,-16.33f,true);
        phase="return";
        south(-181.93f,-.85f);
        south(-219.13f,.85f,true);
        pan(68,.972f,5.72f,true);wait(3.1f);
    }
    void joints(){
        // This supplemental test has an independent starting position at the centre.
        // At each transition: settle, look left/right twice, move across, return.
        static const char* names[]={"city_canals","canals_li","li_pillars","pillars_snow",
            "snow_fields","fields_dunes","dunes_wall","wall_city"};
        float bearings[]={-134.5f,-89.5f,-44.5f,0,44.5f,89,132.5f,178.5f};
        for(int i=0;i<8;i++){
            phase=names[i];
            float yaw=bearings[i];
            pan(yaw,-3.75f,i?1.21f:2.36f,true);wait(.64f);
            pan(yaw-13,-3.75f,.74f);pan(yaw+13,-3.75f,1.04f);
            pan(yaw-11,-3.75f,.87f);pan(yaw+10,-3.75f,.92f);pan(yaw,-3.75f,.51f);
            V2 across=dir(yaw).right().xz();
            line(across,1.65f,-5.f);wait(.31f);
            line(-across,1.65f,-5.f);wait(.31f);
            line(across,0,-3.75f);wait(.42f);
        }
    }
    double stamp=-1;
    float sweepProgress(float t,float length){
        // Short sinusoid-like easements at both ends, constant speed through the turn.
        float pad=min(1.67f,length*.236f);
        return rise(0,length,t,pad);
    }
    void update(Walker& w,const Collider& collider,float dt,double time){
        if(success)return;
        Step s=path[index];
        bool walk=s.duration==0;
        if(starting){
            starting=false;
            stamp=time;age=0;motionStopped=-1;
            fromPitch=w.pitch;fromPosition=w.p.dot(s.direction);
            if(index>0)fromYaw=path[index-1].yaw;else fromYaw=w.yaw;
        }else age=float(time-stamp);
        V2 keys{};
        float u=0;
        if(walk){
            float span=s.destination-fromPosition;
            if(span<-.081f)throw std::runtime_error("Inconsistent route waypoint");
            float projected=w.p.dot(s.direction);
            u=cubic(sat((projected-fromPosition)/max(.001f,span)));
            if(motionStopped<0){
                float remain=s.destination-projected;
                float coast=max(0.f,w.velocity.dot(s.direction))*(dt/(expf(22*dt)-1));
                if(remain<=coast+.0055f)motionStopped=time;
                else{
                    V look=dir(s.yaw);
                    float x=look.right().xz().dot(s.direction),z=look.xz().dot(s.direction);
                    keys={roundf(x),roundf(z)};
                }
                if(age>span*2.1f+4.9f)throw std::runtime_error("Actual movement blocked on route");
            }else u=1;
        }else u=s.sweep?sweepProgress(age,s.duration):cubic(sat(age/s.duration));
        float yaw=mix(fromYaw,s.yaw,u),pitch=mix(fromPitch,s.pitch,u);
        w.update(collider,dt,keys,remainderf(yaw-w.yaw,360.f),pitch-w.pitch,s.run,s.stroll,s.magnify);
        bool done=walk?(motionStopped>=0&&time-motionStopped>.36):age>=s.duration;
        if(done){
            if(walk){
                float error=fabsf(w.p.dot(s.direction)-s.destination);
                largestError=max(largestError,error);
                passed++;
                if(error>.422f)throw std::runtime_error("Route position error");
            }
            if(index+1>=path.size())success=true;
            else{index++;starting=true;}
        }
    }
};
struct RecordFrame {
    int part;
    double time,total,render,present,read;
    V eye;
    float yaw,pitch,fov,weight;
    int calls,tri,video;
};
inline void summarize(const vector<RecordFrame>& frames,const Route& route,std::ofstream& info,const fs::path& file){
    std::ofstream out(file);
    out<<"segment,waypoint,seconds,ms,render_ms,present_ms,tap_ms,eye_x,eye_y,eye_z,yaw,pitch,fov,motion,draws,triangles,video_frame\n"
       <<std::fixed<<std::setprecision(6);
    for(auto& p:frames)out<<route.path[p.part].name<<','<<p.part<<','<<p.time<<','<<p.total<<','<<p.render<<','<<p.present<<','<<p.read
        <<','<<p.eye.x<<','<<p.eye.y<<','<<p.eye.z<<','<<p.yaw<<','<<p.pitch<<','<<p.fov<<','<<p.weight<<','<<p.calls<<','<<p.tri<<','<<p.video<<'\n';
    if(!out||frames.empty())throw std::runtime_error("Frame report failure");
    auto stats=[&](const char* name,size_t a,size_t b){
        vector<double> ms;ms.reserve(b-a);double sum=0,maxT=0,peak=0;int bad=0;
        for(size_t i=a;i<b;i++){
            auto f=frames[i];ms.push_back(f.total);sum+=f.total;
            if(peak<f.total){peak=f.total;maxT=f.time;}
            if(f.total>1000./30)bad++;
        }
        std::sort(ms.begin(),ms.end());
        info<<std::fixed<<std::setprecision(3)<<name<<" at "<<frames[a].time<<" duration "<<sum*.001<<" count "<<ms.size()
            <<" fps "<<ms.size()*1000./sum<<" P50 "<<ms[ms.size()/2]<<" P95 "<<ms[size_t((ms.size()-1)*.95)]
            <<" P99 "<<ms[size_t((ms.size()-1)*.99)]<<" max "<<peak<<" at "<<maxT<<" over33.33 "<<bad<<'\n';
    };
    stats("ALL",0,frames.size());
    for(size_t a=0,b=0;a<frames.size();a=b){
        b=a+1;auto name=route.path[frames[a].part].name;
        while(b<frames.size()&&!strcmp(route.path[frames[b].part].name,name))++b;
        stats(name,a,b);
    }
    info<<"Reached "<<route.passed<<" positional waypoints. Largest position error "<<route.largestError<<" m.\n"<<std::flush;
}
// Optional capture-only pacing. Sleep to the next scheduled tick with a private
// waitable timer. Timestamps, motion and animation always use actual QPC readings.
// There is no global time-period change and no post factum frame generation.
struct RecordCadence{
    HANDLE timer=nullptr;
    const double hz;
    explicit RecordCadence(bool enabled,int rate):hz(double(rate)){
        if(!enabled)return;
        timer=CreateWaitableTimerExW(nullptr,nullptr,CREATE_WAITABLE_TIMER_HIGH_RESOLUTION,TIMER_MODIFY_STATE|SYNCHRONIZE);
        if(!timer)timer=CreateWaitableTimerW(nullptr,FALSE,nullptr);
        if(!timer)throw std::runtime_error("Recording timer unavailable");
    }
    ~RecordCadence(){if(timer)CloseHandle(timer);}
    void wait(double start,double previous){
        if(!timer)return;
        double target=start+(floor((previous-start)*hz+.000001)+1.)/hz;
        double left=target-now();
        if(left<=0)return;
        if(left>.000560){
            LARGE_INTEGER delay{};
            delay.QuadPart=-LONGLONG((left-.00048)*10000000);
            if(!SetWaitableTimer(timer,&delay,0,nullptr,nullptr,FALSE)||WaitForSingleObject(timer,250)!=WAIT_OBJECT_0)
                throw std::runtime_error("Recording timer unavailable during take");
        }
        while(now()<target)YieldProcessor();
    }
};
inline int tour(Opt opt,int w,int h){
    bool capture=opt.find(L"-record")!=0,joints=opt.find(L"-seams")!=0;
    bool practice=opt.find(L"-rehearse")!=0,shortTest=opt.find(L"-sample")!=0;
    auto dir=records()/L"build";
    std::wstring prefix=practice?L"practice":shortTest?L"sample":joints?(capture?L"seamfilm":L"seams"):(capture?L"movie":L"tour");
    std::ofstream info(dir/(prefix+L".txt"));
    const bool background=opt.find(L"-background")!=0;
    bool paced=capture&&background&&opt.find(L"-pace")!=0;
    int interval=(paced||opt.find(L"-immediate"))?0:std::clamp(opt.num(L"-interval",1),1,4);
    int rate=opt.num(L"-pacerate",60)==30?30:60;
    RecordCadence cadence(paced,rate);
    const bool surface=paced&&opt.find(L"-surface")!=0;
    double start=now();App app;
    if(!practice)app.open(w,h,true);
    // Only the private capture can omit the redundant desktop swap: the game
    // world, time step and TAA target are identical to the displayed path.
    Renderer g;g.init(surface?nullptr:app.window,w,h);
    g.reuseMirror=!opt.find(L"-fullwater");
    Walker player;
    Route route;
    if(joints){route.joints();player.p={};}
    else route.regular();
    std::unique_ptr<Capture> video;
    std::unique_ptr<sound::Archive> audio;
    sound::Output quiet;
    info<<utf8(g.desc.Description)<<" / "<<w<<" x "<<h<<" / QPC frame timing / interval "<<interval<<"\n";
    if(practice){
        for(double step:{.005,1./120,1./60,1./30,1./20}){
            auto script=route;auto test=player;
            for(int k=0;k*step<420&&!script.success;k++){
                size_t n=script.index;
                script.update(test,g.collider,float(step),step*k);
                if(step==1./120&&(script.index!=n||script.success))
                    info<<std::fixed<<std::setprecision(3)<<step*k<<' '<<script.path[n].name<<" ("<<test.p.x<<", "<<test.p.y<<") "<<test.yaw<<" / "<<test.pitch<<'\n';
            }
            info<<"Rate "<<1./step<<" completed "<<script.success<<" worst positional error "<<script.largestError<<'\n'<<std::flush;
            if(!script.success)return 3;
        }
        return 0;
    }
    if(capture){
        if(paced)info<<"Private "<<rate<<" Hz capture pacing, actual QPC dt, "<<(surface?"D3D11 game surface with Flush":"Present(0)")<<", 30 Hz recording\n";
        video=std::make_unique<Capture>(g);
        // At 30 Hz the timer already starts each sample at the beginning of its
        // 1/30 s slot. Preserve a late sample as long as it is within that slot.
        if(interval==2||paced)video->offset=paced&&rate==30?.000001:.25;
        audio=std::make_unique<sound::Archive>(dir/(prefix+L".wav"));
    }
    // Keep the same audio callback workload as interactive playback. Submit
    // silence in unattended tests and write the actual mixer to a private file.
    if(!opt.find(L"-nospeaker"))quiet.start();
    // Let texture uploads and the first complete frame finish before timing.
    // Startup resource creation and display warm-up precede the first timed frame.
    g.render(player.camera(),0);g.present(0);g.sync();
    // A recording can use a private window so the desktop stays available.
    // The optional surface path omits only the hidden swap. Both use actual QPC time.
    if(!background){app.show();ShowWindow(app.window,SW_SHOWNOACTIVATE);}
    RECT client{};GetClientRect(app.window,&client);
    info<<"Ready in "<<now()-start<<" s. Visible "<<int(IsWindowVisible(app.window))
        <<". Client "<<client.right<<" x "<<client.bottom<<". Capture "<<capture<<".\n"<<std::flush;
    for(int k=0;k<9;k++){g.render(player.camera(),0);g.present(interval);}
    // Drain the nine warm-up draws before the first asynchronous readback.
    if(capture)g.sync();
    vector<RecordFrame> frames;frames.reserve(72000);
    uint32_t prevPoint=~0u;
    double elapsed=0,nextLog=0;
    start=now();double last=start;
    while(!route.success&&(!shortTest||elapsed<11.7)){
        if(paced&&!frames.empty())cadence.wait(start,last);
        double before=now();elapsed=before-start;
        if(!app.messages())return 6;
        if(elapsed>425)throw std::runtime_error("Real-time route timed out");
        if(!background&&IsIconic(app.window))throw std::runtime_error("Visible test was minimized");
        int part=int(route.index);
        if(prevPoint!=u32(part)||elapsed>=nextLog){
            info<<std::fixed<<std::setprecision(3)<<"@ "<<elapsed<<' '<<route.label()<<' '<<part<<" pos "<<player.p.x<<' '<<player.p.y<<" yaw "<<player.yaw<<'\n'<<std::flush;
            nextLog=elapsed+10;prevPoint=part;
        }
        if(!frames.empty())frames.back().total=1000*(before-last);
        float dt=std::clamp(float(before-last),.0001f,.080f);
        last=before;
        route.update(player,g.collider,dt,elapsed);
        Camera c=player.camera();
        quiet.set(sound::Listener::at(player,false));
        auto& rendered=g.render(c,float(elapsed));
        double ready=now();
        if(capture){
            if(!opt.find(L"-skipvideo"))video->tap(elapsed,rendered);
            audio->until(elapsed,sound::Listener::at(player));
        }
        double submitted=now();g.present(interval);double end=now();
        frames.push_back({part,elapsed,1000*(end-before),1000*(ready-before),1000*(end-submitted),1000*(submitted-ready),
            c.eye,c.yaw,c.pitch,c.fov,player.weight,(int)g.drawcalls,(int)g.triangles,video?video->last:-1});
    }
    ShowWindow(app.window,SW_HIDE);
    if(capture){
        video->finish();
        audio->until(double(video->written)/Capture::Rate,sound::Listener::at(player));
        audio->finish();
        info<<"Video frames "<<video->written<<" repeated "<<video->reused<<" queue peak "<<video->peak<<" stalls "<<video->blocks
            <<"; PCM frames "<<audio->samples<<" peak "<<audio->peak<<'\n';
    }
    summarize(frames,route,info,dir/(prefix+L".csv"));
    info<<"Success "<<int(route.success||shortTest)<<" x "<<player.p.x<<" z "<<player.p.y<<"\n";
    return 0;
}
