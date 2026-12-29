// The narrow frieze outside the nameplates is a survey of the finished world.
// Recompute on every build: a moved tower or mountain also moves on the dial.
inline void horizonDial(Mesh& m){
    constexpr int bins=2880;
    constexpr int sub=3, width=bins*sub;
    float shape[bins]{};
    vector<float> horizon(width);
    vector<V2> elevation(m.verts.size());
    float eye=footY(0,0)+1.625f;
    m.batch();
    // End points are continuous around north. Edges between them occlude the
    // sky too, even on a wide quad whose four corners land several degrees apart.
    for(size_t i=0;i<m.verts.size();i++){
        V p=m.verts[i].pos;
        if(p.y<eye-21)continue;
        float r=p.xz().len();
        if(r<41)continue;
        float az=atan2f(p.x,p.z)*(width/Tau)+width;
        float h=(p.y-eye)/r;
        elevation[i]={az,h};
        int j=int(az+.5f)%width;
        horizon[j]=max(horizon[j],h);
    }
    auto edge=[&](V2 a,V2 b){
        if((a.y<=0&&b.y<=0)||a.x<1||b.x<1)return;
        if(a.x>b.x)std::swap(a,b);
        if(b.x-a.x>.5f*width){a.x+=width;std::swap(a,b);}
        if(b.x-a.x<.01f||b.x-a.x>.044f*width)return;
        float slope=(b.y-a.y)/(b.x-a.x);
        for(int q=int(a.x)+1;q<b.x;q++){
            int j=q%width;
            horizon[j]=max(horizon[j],a.y+slope*(q-a.x));
        }
    };
    for(auto& b:m.batches){
        if(b.flags&(Glow|Flying|Falling))continue;
        for(u32 k=b.start;k<b.start+b.count;k+=3){
            V2 p=elevation[m.indices[k]],q=elevation[m.indices[k+1]],r=elevation[m.indices[k+2]];
            if(p.y<=0&&q.y<=0&&r.y<=0)continue;
            edge(p,q);edge(q,r);edge(r,p);
        }
    }
    for(int i=0;i<bins;i++){
        int j=i*sub;
        shape[i]=atanf(.35f*horizon[(j+width-1)%width]+.3f*horizon[j]+.35f*horizon[j+1])/Rad;
    }
    auto ramp=[&](int k){
        int i=k%bins;
        float s=.78f*shape[i]+.11f*(shape[(i+1)%bins]+shape[(i+bins-1)%bins]);
        return 8.62f+.66f*sat((s-3.25f)/22.45f);
    };
    auto on=[](float bearing,float r,float dy){
        return dir(bearing)*(r*Scale)+Y*(Summit+lift(r*Scale)+dy);
    };
    Mat enamel(0x303e45,WeatheredBronze,.39f);
    Mat ridge(0x986c42,Filigree,.39f);
    Mat crest(0xd2ac76,Filigree,.27f);
    for(int i=0;i<bins;i++){
        float a=i*(360.f/bins),b=(i+1)*(360.f/bins);
        float x=ramp(i),y=ramp(i+1);
        for(int layer=0;layer<3;layer++){
            float low=layer==0?8.532f:layer==1?8.572f:0;
            float high=layer==0?9.35f:0;
            float z=.0038f+layer*.0011f;
            Mat mat=layer==0?enamel:layer==1?ridge*mix(.73f,1.036f,sat(.5f+(x-y)*3.15f)):crest;
            V p=on(a,layer==2?x-.007f:low,z),q=on(b,layer==2?y-.007f:low,z);
            V s=on(a,layer==0?high:x+(layer==2?.015f:0.f),z);
            V t=on(b,layer==0?high:y+(layer==2?.015f:0.f),z);
            m.quad(p,q,t,s,mat,Y);
        }
        if(i%8==0){
            int bearing=i/8;
            float len=bearing%45==0?.229f:bearing%15==0?.165f:bearing%5==0?.099f:.045f;
            float w=bearing%5==0?.073f:.034f;
            m.quad(on(a-w,9.417f,.009f),on(a+w,9.417f,.009f),on(a+w,9.417f-len,.009f),on(a-w,9.417f-len,.009f),len>.092f?gold:bronze,Y);
        }
    }
    m.batch();
    printf("Summit frieze: %d bearings",bins);
    for(float angle:Bearings)printf(" %.1f",shape[int(8*angle+bins)%bins]);
    printf(" degrees\n");
}
