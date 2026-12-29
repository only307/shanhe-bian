// The time-frozen pass isolates subpixel shimmer (including sampling jitter).
// The second pass advances in-game time at the same coordinates. This is a
// render-only test, independent from the normal win32 Present timing benchmark.
int checkStill(int w,int h){
    Renderer g;g.init(nullptr,w,h);
    auto dir=records()/L"build";
    std::ofstream rows(dir/L"still.csv");
    std::ofstream results(dir/L"still.txt");
    rows<<"view,step,avg_luma,mean_luma_change,change_gt20_pct,change_gt64_pct,edge_pct,offset_seconds\n";
    results<<utf8(g.desc.Description)<<" / "<<w<<" x "<<h<<" / D3D11 fixed camera in-game output surface\n";
    results<<"16 consecutive changes at the same scene time, followed by settled renders one and four seconds later.\n";
    results<<"Each view: avg. absolute luma change (0-255) / worst frame percent >20 / worst percent >64 / edge percent >24 / percent changed >20 after 4s\n";
    struct Case{const char* name;float x,z,yaw,pitch,fov=62;};
    vector<Case> places={{"spawn",.14f,Start,0,2.35f},{"lamps",0,-241,180,-1},{"shop",.14f,-231.5f,-58,6},
        {"sunset",.14f,-218.31f,65,1.5f},{"wires",-.4f,-231,-34,17,31},{"deck",0,-112,0,7},
        {"stop",4.77f,-95.2f,181.8f,-13.93f,31},{"crest",0,-8,0,0},
        {"skyline",0,0,-157,-1},{"mist",0,0,0,0},{"spires",0,0,-38,1},{"desert",0,0,112,-5},
        {"fields",0,0,67,-5},{"canal",0,0,-113,-6},{"wall",0,0,152,-6},{"south",0,2.38f,179,-3}};
    auto tex=g.staging();
    vector<uint8_t> pixels,prev(w*h,0),next(w*h,0),ref(w*h,0);
    double norm=1./(w*h);
    int faults=0;
    for(auto& v:places){
        g.reset=true;
        Camera c{{v.x,footY(v.x,v.z)+1.625f,v.z},v.yaw,v.pitch,v.fov};
        double seed=29;
        double mean=0,worst20=0,worst64=0,edges=0,natural=0;
        for(int j=-23;j<=18;j++){
            int delta=j<17?0:(j==17?1:4);
            if(j>=17)for(int k=0;k<15;k++)g.render(c,float(seed+delta));
            auto& pic=g.render(c,float(seed+delta));
            if(j<0)continue;
            g.ctx->CopyResource(tex.Get(),pic.tex.Get());g.copyFrame(tex,pixels);
            int lum=0,change=0,significant=0,strong=0,edge=0;
            auto& target=delta?ref:prev;
            for(int i=0;i<w*h;i++){
                auto p=&pixels[4*i];
                int value=(64*p[0]+166*p[1]+26*p[2]+128)>>8;
                lum+=value;
                next[i]=(uint8_t)value;
                if(i>=w&&abs(value-int(next[i-w]))>24)edge++;
                int error=abs(value-int(target[i]));
                change+=error;
                significant+=error>20;
                strong+=error>64;
            }
            if(j==0)ref=next;
            else{
                rows<<std::fixed<<std::setprecision(6)<<v.name<<','<<j<<','<<norm*lum<<','<<norm*change<<','<<100*norm*significant<<','<<100*norm*strong
                    <<','<<100*norm*edge<<','<<delta<<'\n';
                if(norm*lum<15||norm*lum>245||edge<1000)faults++;
                if(!delta){
                    mean+=change*norm/16;
                    worst20=max(worst20,significant*100.*norm);worst64=max(worst64,strong*100.*norm);
                    edges+=100*norm*edge/16;
                }else natural=100*norm*significant;
            }
            prev.swap(next);
        }
        results<<std::fixed<<std::setprecision(5)<<v.name<<" "<<mean<<" "<<worst20<<" "<<worst64<<" "<<edges<<" "<<natural<<'\n'<<std::flush;
    }
    results<<"Out-of-range full-frame brightness or very low edge count: "<<faults<<'\n';
    return faults?4:0;
}
