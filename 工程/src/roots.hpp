#pragma once
#include "land.hpp"
namespace valley::roots {
// A crown is not necessarily centred over its trunk. Measure the root in
// the cooked profiles, then resolve its actual position after all offsets,
// lean and anisotropic scaling. The three depth slices move as a group.
inline vector<V2> read(const std::filesystem::path& file,int count,int side,bool layered){
    vector<V2> uv(count);
    std::ifstream f(file,std::ios::binary);
    vector<u32> data(side*side);
    for(int k=0;k<count;k++){
        if(!f.read((char*)data.data(),data.size()*4))throw std::runtime_error("Missing root atlas");
        if(layered&&k%3!=1)continue;
        float u=0;
        int total=0,bottom=-1;
        for(int y=side-1;y>=0;y--){
            if(bottom>=0&&y<bottom-2)break;
            for(int x=0;x<side;x++){
                if((data[y*side+x]>>24)<(layered?48u:74u))continue;
                bottom=max(bottom,y);
                u+=x+.5f;total++;
            }
        }
        if(!total)throw std::runtime_error("Empty trunk layer");
        uv[k]={u/(total*side),(bottom+.5f)/side};
    }
    return uv;
}
inline void settle(Mesh& m,const World& w,size_t start,
        const std::filesystem::path& directory,const std::filesystem::path& log){
    const auto trees=read(directory/L"forest.bin",32,384,false);
    const auto stems=read(directory/L"woodland.bin",63,320,true);
    auto& v=m.verts;
    std::array<int,2> count{},fixed{};
    float highest=-1.e6f,maxChange=0,sideShift=0;
    for(size_t j=start;j+3<v.size();j++){
        const auto& a=v[j];
        if(a.tex.x!=0||a.tex.y!=0)continue;
        u32 id=a.normKind>>24;
        bool layered=id==176;
        u32 i=layered?a.albedo>>24:id-60;
        if(layered?(i>=63||i%3!=1):(i>=32))continue;
        size_t first=j-(layered?4:0),end=j+(layered?8:4);
        if(first<start||end>v.size()||v[j+3].tex.y!=1)throw std::runtime_error("Trunk layout changed");
        if(layered&&((v[first].albedo>>24)+1!=i||(v[j+4].albedo>>24)!=i+1))throw std::runtime_error("Profile layers not together");
        V2 uv=layered?stems[i]:trees[i];
        V r=v[j+1].pos-a.pos,d=v[j+3].pos-a.pos;
        V root=a.pos+r*uv.x+d*uv.y;
        float offset=root.y-w.height(root);
        // The trunk remains covered through fractional mip sampling.
        float tolerance=.009f*d.len()+.018f;
        if(offset>-tolerance||offset<-.19f*d.len()){
            V shift{};
            if(layered){
                // Preserve the height above the original planting site even
                // when the last half metre sideways crosses a steep ledge.
                const auto& shape=wood::profiles[i/3];
                V base=a.pos+r*.5f+d*(shape.top/(shape.top-shape.bottom));
                shift=(base-root).top(0);
            }
            float down=max(.0f,root.y-w.height(root+shift)+tolerance);
            shift.y=-down;
            if(shift.len()>.00001f){
                fixed[layered]++;
                for(size_t u=first;u<end;u++)v[u].pos+=shift;
                maxChange=max(maxChange,down);
                sideShift=max(sideShift,shift.xz().len());
            }
        }
        count[layered]++;
        V actual=a.pos+r*uv.x+d*uv.y;
        highest=max(highest,actual.y-w.height(actual));
        j=end-1;
    }
    if(highest>-.009f)throw std::runtime_error("Unseated silhouette stem");
    std::ofstream result(log);
    result<<"first,stop,profiles,depthTrees,profilesChanged,depthTreesChanged,maxLowering,maxHorizontal,highestRoot\n"
          <<start<<','<<v.size()<<','<<count[0]<<','<<count[1]<<','<<fixed[0]<<','<<fixed[1]<<','<<maxChange<<','<<sideShift<<','<<highest<<'\n';
    if(!result)throw std::runtime_error("Root survey output failed");
    printf("Grounded %d / %d tree stems, highest %.4f\n",fixed[0]+fixed[1],count[0]+count[1],highest);
}
}
