// Two high-resolution receivers for the six actual overhead fixtures.
// RGB holds radiance-weighted visibility by strip pair. A encodes diffuse
// accessibility for soft bounce. Only static geometry is in this BVH.
void shopTransfer(BVH8_CPU& scene,const std::filesystem::path& file,int tasks){
    constexpr int width=512,height=896,desk=704;
    vector<u32> map(width*height);
    std::atomic<int> row=0;
    vector<std::thread> team;
    for(int worker=0;worker<tasks;worker++)team.emplace_back([&](){
        V hemi[36];
        for(int i=0;i<36;i++){
            float phi=2.39996323f*i+.913f,k=(i+.5f)/36;
            hemi[i]={cosf(phi)*sqrtf(k),sqrtf(1-k),sinf(phi)*sqrtf(k)};
        }
        for(;;){
            int j=row++;
            if(j>=height)break;
            bool counter=j>=desk;
            for(int i=0;i<width;i++){
                V p=counter?V{-13.59f+(j-desk+.5f)*.96f/(height-desk),5.379f,-225.424f+(i+.5f)*2.906f/width}
                           :V{-22.12f+(i+.5f)*11.f/width,4.354f,-228.06f+(j+.5f)*14.7f/desk};
                float dark=0;
                float reach=counter?.476f:1.643f;
                for(auto v:hemi){
                    Ray r(vec(p),vec(v),reach);
                    scene.Intersect(r);
                    if(r.hit.t<reach)dark+=sq(1-r.hit.t/reach);
                }
                // Integrate both linear lights across the room. An unoccluded
                // sample contributes the two cosine terms and inverse square falloff.
                float light[3]={};int b=0;
                for(float dz:{-2.f,-4.8f,-8.1f}){
                    float through=0,all=0;
                    for(int k=0;k<28;k++){
                        float across=(k%14+.5f)/14.f-.5f;
                        V d=V{-11.873f+dz,7.542f,-220.71f+(k<14?-3.58f:3.58f)+6.71f*across}-p;
                        float d2=d.dot(d);
                        Ray r(vec(p),vec(d.unit()),sqrtf(d2));
                        float weight=sq(d.y/d2);
                        all+=weight;
                        if(!scene.IsOccluded(r))through+=weight;
                    }
                    light[b++]=through/max(.0001f,all);
                }
                map[j*width+i]=pack({light[0],light[1],light[2]},byte(1-dark/36));
            }
        }
    });
    for(auto& t:team)t.join();
    std::ofstream f(file,std::ios::binary);
    f.write((const char*)map.data(),map.size()*4);
    if(!f)throw std::runtime_error("Could not write shop light field");
}
