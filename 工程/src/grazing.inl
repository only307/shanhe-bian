// Project selected nadir observations into five local pasture frames. The
// relative direction of the bounding box axes is a weak cue, not a bearing.
// An animal may turn to fit the slope or remain beside a close neighbour.
namespace grazing {
// Tethered horse, herder and collie above the path. Their feet and the
// four lower legs of each animal conform to the baked sloping surface.
inline void homebound(Mesh& m,const World& w,V f,V side){
    V man=w.on(f*164.71f+side*34.48f);
    V face=dir(-63),horseDir=dir(-44);
    V horse=w.on(man-horseDir*1.584f-face.right()*1.013f);
    V dog=w.on(man+face.right()*1.68f+face*.913f);
    auto set=[&](catalog::Model id,V p,V look,float h,V colour){
        auto start=m.verts.size();
        catalog::place(m,id,p,look,V{0,h,0},colour,1.19f);
        V d=catalog::items[id].dimensions*(.5f*h/catalog::items[id].dimensions.y);
        flock.push_back({p,look,d.x,d.z,h});
        for(size_t k=start;k<m.verts.size();k++){
            auto& v=m.verts[k];
            float height=(v.pos.y-p.y)/h;
            v.pos.y+=(w.height(v.pos)-p.y-.028f)*smooth(.43f,.07f,height);
        }
    };
    m.batch();
    size_t start=m.verts.size();
    set(catalog::Herdsman,man,face,1.92f,rgb(0xebe7da));
    size_t second=m.verts.size();
    set(catalog::Chestnut,horse,horseDir,2.362f,rgb(0xf4e6d5));
    size_t third=m.verts.size();
    set(catalog::Sheepdog,dog,dir(-99),.883f,rgb(0xeee8dc));
    V hand=man+face*.069f-face.right()*.314f+Y*.921f;
    V bridle=horse+horseDir*1.197f+horseDir.right()*.073f+Y*1.735f;
    auto anchor=[&](V nearPoint,size_t a,size_t b){
        V best=m.verts[a].pos;
        for(size_t i=a+1;i<b;i++){
            V candidate=m.verts[i].pos;
            if((candidate-nearPoint).len()<(best-nearPoint).len())best=candidate;
        }
        return best;
    };
    m.cable(anchor(hand,start,second),anchor(bridle,second,third),.311f,.0186f,cord,13,5);
    m.batch();
}
struct Observation {float u,v,tilt,spacing;};
struct Distribution {
    vector<Observation> groups[5];
    explicit Distribution(const std::filesystem::path& folder){
        std::ifstream file(folder/L"flock.src",std::ios::binary);
        for(auto& group:groups){
            u32 count=0;
            if(!file.read((char*)&count,4)||count<12||count>256)throw std::runtime_error("Flock annotations missing");
            group.resize(count);
            if(!file.read((char*)group.data(),count*sizeof(Observation)))throw std::runtime_error("Short flock record");
        }
    }
};
inline bool overlap(V p,V f,float sc,const Grazer& b){
    V q=p-b.p;q.y=0;
    if(q.dot(q)>36)return false;
    auto blocked=[&](V axis){
        float a=sc*(.278f*fabsf(f.right().dot(axis))+.795f*fabsf(f.dot(axis)));
        float z=b.radius*fabsf(b.f.right().dot(axis))+1.16f*b.depth*fabsf(b.f.dot(axis));
        return fabsf(axis.dot(q))<a+z+.216f;
    };
    return blocked(f)&&blocked(f.right())&&blocked(b.f)&&blocked(b.f.right());
}
inline bool fence(V p,V dir0,V side){
    float u=p.dot(side),d=p.dot(dir0);
    if(d>166&&d<246&&fabsf(u-66.52f-7.93f*sinf(.193f*(d-169)/2.96f))<1.63f)return true;
    if(d>218.8f&&d<310&&fabsf(u+87-4.13f*cosf(.239f*(d-221)/3.47f))<1.63f)return true;
    return false;
}
inline void set(Mesh& m,const World& w,const Distribution& sample,int group,
                V centre,V f,V side,int count,vector<V>& placed){
    Rng marks(10503+group*71),animal(80179+group*4521);
    // The labels have different footprints. Fit them to their own hillside.
    constexpr float degrees[5]={-38,49,-41,165,18};
    constexpr float radius[5]={25.9f,28.8f,28.1f,33.0f,28.8f};
    constexpr float heading[5]={-27,-62,14,-29,61};
    V length=f*cosf(Rad*degrees[group])+side*sinf(Rad*degrees[group]);
    V width=length.right();
    int landed=0;
    float far=0,mean=0;
    for(auto& mark:sample.groups[group]){
        float u=mark.u*radius[group],v=mark.v*radius[group];
        float band=.75f*sin(.281f*v+.154f*u)+.39f*noise(u,v);
        V offset=length*(u+band)+width*(v+1.042f*cosf(.281f*u)+.34f*noise(v,u));
        if(offset.len()>18.85f)offset=offset.unit()*18.85f;
        float sc=marks.r(1.072f,1.387f);
        if(mark.spacing<.956f&&marks.coin(.34f))sc=marks.r(.76f,.958f);
        // Local subgroups tend to face the same way. Animals browsing
        // at the periphery depart more from their neighbours' heading.
        float bearing=heading[group]+47*noise(u*.145f,v*.145f)+(mark.tilt-.733f)*62;
        bearing+=marks.r(-33,33)*mark.spacing+(marks.coin(.127f)?170:0);
        V heading0=dir(bearing);
        V desired=centre+offset;
        for(int j=0;j<897;j++){
            float shift=.277f*sqrtf(float(j));
            V p=w.on(desired+dir(137.5078f*j+u*31)*shift);
            if(p.y<1.24f||w.norm(p).y<.912f||fence(p,f,side)||(p-centre).top(0).len()>20.35f)continue;
            bool clash=false;
            for(auto& q:w.clearings)if(q.y<10&&sq(p.x-q.x)+sq(p.z-q.z)<sq(q.y+.733f)){clash=true;break;}
            if(!clash)for(auto& b:flock)if(overlap(p,heading0,sc,b)){clash=true;break;}
            if(clash)continue;
            grazer(m,animal,w,p,heading0,sc,false);
            placed.push_back(p);landed++;
            mean+=shift;far=max(far,shift);
            break;
        }
        if(landed==count)break;
    }
    printf("  Flock %d, fitted %d/%d, mean shift %.2f m, max %.2f m\n",group,landed,count,mean/max(1,landed),far);
    if(landed<count)throw std::runtime_error("No room for flock on the grazing bench");
}
}
