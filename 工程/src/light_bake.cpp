// Offline diffuse transfer. TinyBVH (MIT) is linked only into this build tool.
// The three free vertex bytes encode indirect warm/cool energy and the local
// sun visibility. Animation-bearing vertices retain the original bit fields.
#include "core.hpp"
#include <filesystem>
#include <fstream>
#include <thread>
#include <atomic>
#define NO_DOUBLE_PRECISION_SUPPORT
#define NO_VOXEL_SUPPORT
#define TINYBVH_IMPLEMENTATION
#include "../third_party/tinybvh/tiny_bvh.h"
namespace valley::daylight {
using tinybvh::Ray;
using tinybvh::bvhvec3;
using tinybvh::bvhvec4;
using tinybvh::BVH8_CPU;
inline bvhvec3 vec(V a){return bvhvec3(a.x,a.y,a.z);}
struct Receiver {V toward{};u32 power=0;};
struct Cast {V normal,radiance;};
#include "aisle_light.inl"
bool trace(const std::filesystem::path& source,const std::filesystem::path& dest,int quality){
    auto start=std::chrono::steady_clock::now();
    auto elapsed=[&](){return std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count();};
    std::ifstream input(source,std::ios::binary);
    Header info;
    auto read=[&](void* dst,size_t size){if(!input.read((char*)dst,size))throw std::runtime_error("Truncated world before diffuse bake");};
    read(&info,sizeof(info));
    if(info.version!=fileVersion||info.nv>16000000||info.ni>48000000||info.nb>50000||info.nboxes>100000)return false;
    vector<Vertex> vertices(info.nv);vector<u32> faces(info.ni);
    vector<Batch> batches(info.nb);vector<ActiveBox> obstacles(info.nboxes);
    read(vertices.data(),sizeof(Vertex)*info.nv);read(faces.data(),sizeof(u32)*info.ni);
    read(batches.data(),sizeof(Batch)*info.nb);read(obstacles.data(),sizeof(ActiveBox)*info.nboxes);
    vector<Receiver> samples(info.nv);
    vector<bvhvec4> geometry;vector<Cast> triangles;
    geometry.reserve(7000000);triangles.reserve(2400000);
    for(auto& batch:batches){
        if(batch.flags&(Glow|Flying|Falling|Survey|Leaves|Windscreen))continue;
        for(u32 k=batch.start;k<batch.start+batch.count;k+=3){
            auto a=faces[k],b=faces[k+1],c=faces[k+2];
            auto& v=vertices[a];
            u32 mat=v.normKind>>24;
            V p=v.pos,q=vertices[b].pos,r=vertices[c].pos;
            V center=(p+q+r)/3.f;
            float radius2=sq(center.x)+sq(center.z);
            if(radius2>sq(1470.f)||(mat==Ground&&radius2>sq(777.f))||mat==Flag||mat==Ripple||mat==Rapids||mat==Bird)continue;
            V normal=(q-p).cross(r-p);
            if(normal.dot(normal)<1.e-13f)continue;
            bool receive=mat!=Shine&&mat!=Paper&&mat!=LightSign&&mat!=Halo&&mat!=Sign&&mat!=Glazing&&mat!=Sail;
            if(mat==Ground)receive=radius2<sq(463.f)&&center.y<130;
            if(receive){
                for(int j=0;j<3;j++){
                    u32 idx=faces[k+j];
                    if(vertices[idx].irradiance&0x00ffffff)continue;
                    auto &point=samples[idx];
                    point.toward+=center-vertices[idx].pos;point.power++;
                }
            }
            if((v.irradiance&0x0000ffff)!=0||mat==Glass||mat==Glazing||mat==RippleLight)continue;
            V tint=unpack(v.albedo);
            V surface=tint*tint;
            float power=(mat==Shine||mat==Paper||mat==LightSign)?(.83f+1.32f*(v.albedo>>24)/255.f):0;
            normal=normal.unit();
            if(normal.dot(unpack(v.normKind)*2-white)<0)normal=-normal;
            V energy=surface*(V{.022f,.039f,.074f}+V{.15f,.057f,.015f}*max(0.f,normal.dot(sunDir()))+white*power);
            triangles.push_back({normal,energy});
            for(auto t:{p,q,r})geometry.emplace_back(t.x,t.y,t.z,0.f);
        }
    }
    if(geometry.empty())return false;
    BVH8_CPU scene;
    scene.Build(geometry.data(),(u32)triangles.size());
    printf("Lighting BVH: %zu triangles %.2f s\n",triangles.size(),elapsed());
    fflush(stdout);
    vector<u32> points;
    for(u32 j=0;j<info.nv;j++)if(samples[j].power)points.push_back(j);
    std::atomic<u32> chunk=0;
    vector<std::thread> team;
    V sun=sunDir(),right=sun.right().unit(),top=sun.cross(right).unit();
    int tasks=std::clamp(int(std::thread::hardware_concurrency())-2,2,14);
    for(int t=0;t<tasks;t++)team.emplace_back([&](){
        V hemisphere[80];
        for(int a=0;a<80;a++){
            float phase=a*2.39996323f+.7812f;
            hemisphere[a]={cosf(phase),sinf(phase),0};
        }
        for(;;){
            u32 from=chunk.fetch_add(256);
            if(from>=points.size())break;
            for(u32 i=from;i<min(from+256,(u32)points.size());i++){
                auto index=points[i];
                auto& v=vertices[index];V p=v.pos;
                V n=(unpack(v.normKind)*2-white).unit();
                if(n.dot(n)<.8f)continue;
                const u32 mat=v.normKind>>24;
                bool street=p.z<-135&&p.z>-303&&fabsf(p.x)<28&&p.y<42;
                bool bridge=p.z>=-171&&p.z<10&&fabsf(p.x)<10;
                float radius=street||bridge?4.5f:mat==Karst?37.f:14.f;
                if(mat==Ground)radius=11.f;
                float bias=street||bridge?.013f:mat==Ground?.178f:.061f;
                V toward=samples[index].toward/float(samples[index].power);
                V offset=toward*min(.169f,bias*3/max(.01f,toward.len()));
                V pos=p+offset+n*bias;
                V side=(fabsf(n.y)<.86f?n.cross(Y):n.cross(X)).unit();
                V axis=n.cross(side);
                float dark=0;V bounce;
                int count=std::clamp(quality*(street||bridge?3:mat==Ground?1:2),6,64);
                for(int a=0;a<count;a++){
                    V u=hemisphere[a];
                    float theta=(a+.35f)/count;
                    V d=n*sqrtf(1-theta)+(axis*u.x+side*u.y)*sqrtf(theta);
                    Ray ray(vec(pos),vec(d),radius);
                    scene.Intersect(ray);
                    if(ray.hit.t>=radius)continue;
                    float hit=ray.hit.t;
                    float weight=sq(1-hit/radius);
                    auto &surf=triangles[ray.hit.prim];
                    float facing=sat(.19f-.82f*d.dot(surf.normal));
                    bounce+=surf.radiance*(weight*facing);
                    dark+=weight;
                }
                float visibility=1;
                if(n.dot(sun)>-.28f&&mat!=Ground){
                    int sunRays=quality>=10?5:3;
                    for(int a=0;a<sunRays;a++){
                        float k=(street||bridge?.016f:.027f)*sqrtf((a+.1f)/sunRays);
                        V d=sun+(right*hemisphere[a].x+top*hemisphere[a].y)*k;
                        Ray ray(vec(pos+sun*bias),vec(d),radius*1.36f);
                        if(scene.IsOccluded(ray))visibility-=1.f/sunRays;
                    }
                }
                float shade=dark/count;
                float previous=float(v.irradiance>>24)/255.f;
                // The long pavement slabs already have an independent contact
                // field. Avoid extrapolating hard occlusion across their width.
                bool slab=(mat==Asphalt||mat==Paving||mat==Cement||mat==Grain||mat==Planks||mat==Plaster)&&n.y>.62f;
                float strength=mat==Ground?.49f:slab?.223f:.734f;
                float ao=previous*sqrtf(max(.21f,1-shade*strength));
                if(slab)visibility=mix(1.f,visibility,.21f);
                bounce=bounce*(1.f/count);
                float warm=sqrtf(sat(bounce.x*2.3f)),cool=sqrtf(sat(bounce.z*3.4f));
                v.irradiance=pack({warm,cool,(1+254*sat(visibility))/255.f},byte(ao));
            }
        }
    });
    for(auto &t:team)t.join();
    printf("Diffuse transfer: %zu samples on %d workers, %.2f s\n",points.size(),tasks,elapsed());
    shopTransfer(scene,dest.parent_path()/"storelight.bin",tasks);
    printf("Store floor and checkout: %.2f s\n",elapsed());
    std::ofstream output(dest,std::ios::binary);
    output.write((const char*)&info,sizeof(info));
    auto write=[&](auto& v){output.write((const char*)v.data(),sizeof(v[0])*v.size());};
    write(vertices);write(faces);write(batches);write(obstacles);
    return bool(output);
}
}
int wmain(int count,wchar_t** args){
    if(count<3)return 1;
    try{return valley::daylight::trace(args[1],args[2],count>=4?std::clamp(_wtoi(args[3]),3,20):12)?0:2;}
    catch(const std::exception& e){fprintf(stderr,"Lighting bake failed: %s\n",e.what());return 3;}
}

