#include "land.hpp"
#include "nursery.hpp"
#include "models.hpp"
#include "fieldwork.hpp"
#include "district.hpp"
#include "relief.hpp"
#include "shallows.hpp"
#include "bridge.hpp"
#include "street.hpp"
#include "heritage.hpp"
#include "city.hpp"
#include "wall.hpp"
#include "groves.hpp"
#include "littoral.hpp"
#include "tideline.hpp"
#include "life.hpp"
#include "highlands.hpp"
#include "needles.hpp"
#include "fishery.hpp"
#include "gorge.hpp"
#include "plains.hpp"
#include "rapids.hpp"
#include "shepherd.hpp"
#include "gobi.hpp"
#include "dunhuang.hpp"
#include "shore.hpp"
#include "street_light.hpp"
#include "lamplight.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>
#include "sight_bake.hpp"
#include "drift.hpp"
#include "foothill.hpp"
namespace valley {
void localLights(Mesh& m,const std::filesystem::path &path){
    vector<V> bake(LX*LY*LZ);
    V grid{LX/lightSize.x,LY/lightSize.y,LZ/lightSize.z};
    for(auto l:m.lights){
        V c=(l.p-lightMin)*grid-white*.5f,ext=grid*l.radius;
        for(int k=max(0,int(c.z-ext.z));k<=min(LZ-1,int(c.z+ext.z)+1);k++)
        for(int j=max(0,int(c.y-ext.y));j<=min(LY-1,int(c.y+ext.y)+1);j++)
        for(int i=max(0,int(c.x-ext.x));i<=min(LX-1,int(c.x+ext.x)+1);i++){
            float d2=sq((i-c.x)/grid.x)+sq((j-c.y)/grid.y)+sq((k-c.z)/grid.z);
            float k2=d2/sq(l.radius);
            if(k2<1)bake[k*LX*LY+j*LX+i]+=l.color*(sq(1-k2)/(1+11*k2));
        }
    }
    vector<u32> tex;
    for(V c:bake)tex.push_back(pack({sqrtf(c.x/4),sqrtf(c.y/4),sqrtf(c.z/4)}));
    std::ofstream stream(path,std::ios::binary);
    if(!stream.write((char*)tex.data(),tex.size()*4)) throw std::runtime_error("street lighting write failed");
}
bool validate(const Mesh& m){
    for(auto& v:m.verts)
        if(!std::isfinite(v.pos.x+v.pos.y+v.pos.z+v.tex.x+v.tex.y)||v.pos.len()>30000)return false;
    for(u32 i:m.indices)if(i>=m.verts.size())return false;
    u32 total=0;
    for(auto b:m.batches){if(b.start!=total||b.count%3)return false;total+=b.count;}
    if(total!=m.indices.size())return false;
    return true;
}
void save(Mesh& m,const World& w,std::filesystem::path dir){
    m.refit();m.report("complete");
    if(!validate(m))throw std::runtime_error("geometry validation failed");
    std::ofstream out(dir/L"valley.bin",std::ios::binary);
    Header h{fileVersion,(u32)m.verts.size(),(u32)m.indices.size(),(u32)m.batches.size(),(u32)m.collider.blocks.size()};
    out.write((char*)&h,sizeof(h));
    auto raw=[&](auto &v){out.write((char*)v.data(),v.size()*sizeof(v[0]));};
    raw(m.verts);raw(m.indices);raw(m.batches);raw(m.collider.blocks);
    if(!out)throw std::runtime_error("world write error");
    sight::bake(w,m,dir/L"sight.bin");
    localLights(m,dir/L"lights.bin");
    lanternLight(m,dir/L"lanterns.bin");
    shallows(w,dir/L"shallows.bin");
    moorings(m,dir/L"moorings.bin");
    sandfield(w,dir/L"sandfield.bin");
    desertLight(w,dir/L"ergLight.bin");
    silk::caravan::tracks(dir/L"spoor.bin");
    silk::foothill(m,dir/L"foothill.bin");
    ambientContact(m,dir/L"contact.bin");
    contactField(m,w,dir/L"ground.bin");
    printf("Street lamps: %zu | Colliders: %zu | Geometry: %.2f MiB\n",m.lights.size(),m.collider.blocks.size(),double(out.tellp())/1048576.);
}
}
#include "roots.hpp"
int wmain(int argc,wchar_t** argv){
    using namespace valley;
    if(argc<3)return 1;
    try{
        auto t=std::chrono::steady_clock::now();
        nursery::load(argv[1]);
        catalog::load(argv[1]);
        field::load(argv[1]);district::load(argv[1]);pantry::load(argv[1]);
        heritage::salix::load(argv[1]);
        wood::load(argv[1]);waitan::load(argv[1]);
        wuling::loadProfiles(argv[1]);
        city::streets::load(argv[1]);
        World w;
        {
            std::ifstream erg(std::filesystem::path(argv[1])/L"erg.bin",std::ios::binary);
            w.erg.resize(World::Field*World::Field);
            if(!erg.read((char*)w.erg.data(),w.erg.size()*sizeof(float)))
                throw std::runtime_error("Dune relief missing or incomplete");
        }
        {
            std::ifstream dem(std::filesystem::path(argv[1])/L"longjing.bin",std::ios::binary);
            w.longjing.resize(World::Field*World::Field);
            if(!dem.read((char*)w.longjing.data(),w.longjing.size()*sizeof(float)))
                throw std::runtime_error("Tea country relief missing or incomplete");
        }
        {
            std::ifstream dem(std::filesystem::path(argv[1])/L"ranwu.bin",std::ios::binary);
            w.ranwu.resize(World::Field*World::Field);
            if(!dem.read((char*)w.ranwu.data(),w.ranwu.size()*sizeof(float)))
                throw std::runtime_error("Lake contour missing or incomplete");
        }
        {
            std::ifstream dem(std::filesystem::path(argv[1])/L"ranwu-hills.bin",std::ios::binary);
            w.benches.resize(World::Field*World::Field);
            if(!dem.read((char*)w.benches.data(),w.benches.size()*sizeof(float)))
                throw std::runtime_error("Lake hills incomplete");
        }
        {
            std::ifstream dem(std::filesystem::path(argv[1])/L"planting.bin",std::ios::binary);
            w.timber.resize(World::Field*World::Field);
            if(!dem.read((char*)w.timber.data(),w.timber.size()*sizeof(float)))
                throw std::runtime_error("Lake forest data incomplete");
        }
        {
            std::ifstream oct(std::filesystem::path(argv[1])/L"october.src",std::ios::binary);
            w.october.resize(321*1025);
            if(!oct.read((char*)w.october.data(),w.october.size()*sizeof(V)))
                throw std::runtime_error("Autumn survey incomplete");
        }
        gobi::Wash alluvial(argv[1]);
        w.generate(alluvial);alluvial.route(w);
        Mesh m;
        m.verts.reserve(4200000);m.indices.reserve(12000000);
        w.emit(m);m.report("land");
        bridge(m);m.report("bridge");
        town::create(m,w);
        heritage::canalVillage(m,w);
        city::create(m,w);
        pass::wall(m,w);
        high::monastery(m,w);
        wuling::create(m,w);
        li::create(m,w);
        li::RockSlice(argv[1]).place(m,w);
        steppe::create(m,w,argv[1]);
        melt::create(m,w);
        silk::yuequan::load(argv[1]);
        silk::create(m,w);
        silk::DuneCaps(w).emit(m,w);
        shore::create(m,w);
        m.verifyMoorings(w);
        tideline::banks(m,w);
        littoral::create(m,w);
        steppe::meadow(m,w,std::filesystem::path(argv[1])/L"forage.bin");
        alluvial.populate(m,w);alluvial.save(argv[1]);
        size_t groundTrees=m.verts.size();
        groves::create(m,w);
        roots::settle(m,w,groundTrees,argv[2],std::filesystem::path(argv[1])/L"roots.csv");
        life::create(m);
        farRanges(m,w,std::filesystem::path(argv[1])/L"relief.bin");
        horizonDial(m);
        save(m,w,argv[1]);
        printf("Baked in %.3f seconds\n",std::chrono::duration<double>(std::chrono::steady_clock::now()-t).count());
        return 0;
    }catch(std::exception& e){fprintf(stderr,"Bake failed: %s\n",e.what());return 2;}
}
