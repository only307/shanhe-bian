#pragma once
#include "mesh.hpp"
#include <filesystem>
#include <fstream>
#include <thread>
#include <atomic>
namespace valley {
// Integrate the visible sky over a cosine-weighted hemisphere on the paved strip.
// Every sample is a parallel projection of the actual street triangles.
inline void ambientContact(const Mesh& m,const std::filesystem::path& file){
    constexpr int W=512,H=2432,Views=46;
    constexpr float left=-16,back=-264,scale=24;
    struct T{V p,q,r;float value;};
    vector<T> tris;
    for(auto b:m.batches){
        if((b.flags&(NoCast|Terrain))||b.center.z-b.half.z> -158||b.center.z+b.half.z< -280)continue;
        for(u32 k=b.start;k<b.start+b.count;k+=3){
            auto a=m.verts[m.indices[k]].pos,c=m.verts[m.indices[k+1]].pos,d=m.verts[m.indices[k+2]].pos;
            V p=(a+c+d)/3;
            if(p.x< -38||p.x>15||p.z< -278||p.z> -138||p.y<Harbour+.045f)continue;
            float dist=max(.025f,p.y-Harbour);
            float coverage=(b.flags&Leaves)?.26f:1.f;
            tris.push_back({a,c,d,(1/(1+.508f*dist))*coverage});
        }
    }
    std::atomic<int> i{0};
    vector<std::thread> jobs;
    vector<vector<float>> results(6,vector<float>(W*H));
    for(int task=0;task<6;task++)jobs.emplace_back([&,task](){
        auto& total=results[task];vector<float> temp(W*H,0);
        // Evenly spaced azimuths, stratified altitude. Interleave for reproducible sums.
        for(int k=task;k<Views;k+=6){
            std::fill(temp.begin(),temp.end(),0.f);
            float u=(k+.5f)/Views,r=sqrtf(u/(1-u));
            V v=dir(137.508f*k)*r;
            auto proj=[&](V p){return V2{(p.x-left-v.x*(p.y-Harbour))*scale,(p.z-back-v.z*(p.y-Harbour))*scale};};
            for(const auto& t:tris){
                V2 a=proj(t.p),b=proj(t.q),c=proj(t.r);
                int y0=max(0,int(ceilf(min(a.y,min(b.y,c.y))))),y1=min(H-1,int(max(a.y,max(b.y,c.y))));
                if(y1<y0||min(a.x,min(b.x,c.x))>W||max(a.x,max(b.x,c.x))<0)continue;
                if(a.y>b.y)std::swap(a,b);
                if(a.y>c.y)std::swap(a,c);
                if(b.y>c.y)std::swap(b,c);
                float ac=(c.x-a.x)/max(c.y-a.y,1e-5f),ab=(b.x-a.x)/max(b.y-a.y,1e-5f),bc=(c.x-b.x)/max(c.y-b.y,1e-5f);
                for(int y=y0;y<=y1;y++){
                    float l=a.x+ac*(y-a.y);
                    float h=y<b.y?a.x+ab*(y-a.y):b.x+bc*(y-b.y);
                    int s=max(0,(int)ceilf(min(l,h))),e=min(W-1,int(floorf(max(l,h))));
                    float* dst=temp.data()+y*W;
                    for(int x=s;x<=e;x++)dst[x]=max(dst[x],t.value);
                }
            }
            for(int j=0;j<W*H;j++)total[j]+=temp[j];
        }
    });
    for(auto& t:jobs)t.join();
    vector<u8> bytes(W*H);
    for(int k=0;k<W*H;k++){
        float a=0;for(auto& t:results)a+=t[k];bytes[k]=u8(byte(max(.08f,1-a*(1.29f/Views))));
    }
    std::ofstream out(file,std::ios::binary);
    if(!out.write((const char*)bytes.data(),bytes.size()))throw std::runtime_error("ground lightmap write failed");
}
}

namespace valley {
// Orthographic visibility under low geometry. Kept separate from the close-up
// pavement bake so herds, boats and foundations can be grounded at 1:3 samples/m.
inline void contactField(const Mesh& m,const World& w,const std::filesystem::path& file){
    constexpr int n=3072;
    vector<float> light(n*n,0),tmp(n*n,0);
    for(const auto& b:m.batches){
        if((b.flags&(NoCast|Terrain|Leaves))||fabsf(b.center.x)>510+b.half.x||fabsf(b.center.z)>510+b.half.z)continue;
        for(u32 k=b.start;k<b.start+b.count;k+=3){
            V p=m.verts[m.indices[k]].pos,q=m.verts[m.indices[k+1]].pos,r=m.verts[m.indices[k+2]].pos;
            V c=(p+q+r)/3.f;
            if(fabsf(c.x)>510||fabsf(c.z)>510)continue;
            float ground=max(0.f,w.height(c));
            if(c.y<ground-.64f||c.y>ground+11)continue;
            float amount=.858f*std::clamp(1.03f-.074f*(c.y-ground),.18f,1.f);
            auto project=[](V p){return V2{p.x*3+1535.5f,p.z*3+1535.5f};};
            V2 a=project(p),s=project(q),t=project(r);
            if(a.y>s.y)std::swap(a,s);
            if(a.y>t.y)std::swap(a,t);
            if(s.y>t.y)std::swap(s,t);
            int y0=max(0,int(ceilf(a.y))),y1=min(n-1,int(floorf(t.y)));
            if(y1<y0)continue;
            float l0=(t.x-a.x)/max(.0001f,t.y-a.y),l1=(s.x-a.x)/max(.0001f,s.y-a.y),l2=(t.x-s.x)/max(.0001f,t.y-s.y);
            for(int j=y0;j<=y1;j++){
                float x0=a.x+l0*(j-a.y),x1=j<s.y?a.x+l1*(j-a.y):s.x+l2*(j-s.y);
                int left=max(0,int(ceilf(min(x0,x1)))),right=min(n-1,int(floorf(max(x0,x1))));
                auto row=light.data()+j*n;
                for(int i=left;i<=right;i++)row[i]=max(row[i],amount);
            }
        }
    }
    auto blur=[&](int r){
        float inv=1.f/(2*r+1);
        for(int j=0;j<n;j++){
            float a=0;
            for(int i=0;i<r*2;i++)a+=light[j*n+i];
            for(int i=r;i<n-r;i++){
                a+=light[j*n+i+r];
                tmp[j*n+i]=a*inv;
                a-=light[j*n+i-r];
            }
        }
        vector<float> sums(n);
        for(int j=0;j<r*2;j++)for(int i=0;i<n;i++)sums[i]+=tmp[j*n+i];
        for(int j=r;j<n-r;j++){
            for(int i=0;i<n;i++){
                sums[i]+=tmp[(j+r)*n+i];
                light[j*n+i]=sums[i]*inv;
                sums[i]-=tmp[(j-r)*n+i];
            }
        }
    };
    blur(1);
    vector<float> sharp=light;
    blur(3);blur(4);
    vector<u8> bytes(n*n);
    for(int j=0;j<n;j++)for(int i=0;i<n;i++){
        int k=j*n+i;
        float edge=smooth(0,38,(float)min(min(i,n-i-1),min(j,n-j-1)));
        bytes[k]=u8(byte(1-(sharp[k]*.82f+light[k]*.45f)*edge));
    }
    std::ofstream out(file,std::ios::binary);
    if(!out.write((const char*)bytes.data(),bytes.size()))throw std::runtime_error("landscape AO write failed");
}
}
