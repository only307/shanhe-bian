#pragma once
#include "draw.hpp"
#include <thread>
#include <mutex>
#include <condition_variable>
#include <memory>
namespace valley {
// Real-time tap of this application's TAA output, before Present. Nothing is read
// from the desktop, other windows, input devices or any system audio endpoint.
// The parent encoder receives RGBA frames through the inherited anonymous pipe.
class Capture {
    static constexpr int Lag=4,Slots=64;
    struct Pending { Tex copy;int index=-1; };
    struct Job { vector<u8> rgba;int index=0; };
    std::array<Pending,Lag> reads;
    std::array<Job,Slots> jobs;
    Renderer& r;
    HANDLE pipe=nullptr;
    std::mutex mutex;
    std::condition_variable wake;
    std::thread writer;
    size_t put=0,take=0;
    int issued=0,retired=0;
    bool stop=false,failed=false;
    bool send(const vector<u8>& data){
        for(size_t n=0;n<data.size();){
            DWORD size=0;
            if(!WriteFile(pipe,data.data()+n,DWORD(data.size()-n),&size,nullptr)||!size)return false;
            n+=size;
        }
        return true;
    }
    void run(){
        for(;;){
            std::unique_lock guard(mutex);
            wake.wait(guard,[&]{return stop||take<put;});
            if(take>=put)break;
            Job& item=jobs[take%Slots];
            guard.unlock();
            // If wall time crossed two slots, use a hold to preserve elapsed time.
            // Missing images are never regenerated or interpolated.
            while(written<=item.index){
                if(!send(item.rgba)){
                    guard.lock();failed=true;guard.unlock();wake.notify_all();return;
                }
                if(written<item.index)reused++;
                written++;
            }
            guard.lock();take++;guard.unlock();wake.notify_all();
        }
    }
    void retire(){
        Pending& p=reads[retired%Lag];
        std::unique_lock guard(mutex);
        if(put-take>=Slots)blocks++;
        if(!wake.wait_for(guard,std::chrono::seconds(6),[&]{return failed||put-take<Slots;})||failed)
            throw std::runtime_error("Encoder did not accept the image stream");
        Job& item=jobs[put%Slots];guard.unlock();
        r.copyFrame(p.copy,item.rgba);item.index=p.index;
        guard.lock();put++;peak=max(peak,int(put-take));guard.unlock();wake.notify_all();
        retired++;
    }
    void join(){
        {std::scoped_lock guard(mutex);stop=true;}
        wake.notify_all();
        if(writer.joinable())writer.join();
    }
public:
    static constexpr int Rate=30;
    double offset=0;
    int written=0,blocks=0,peak=0,reused=0,last=-1;
    explicit Capture(Renderer& renderer):r(renderer){
        pipe=GetStdHandle(STD_OUTPUT_HANDLE);
        if(!pipe||pipe==INVALID_HANDLE_VALUE||GetFileType(pipe)!=FILE_TYPE_PIPE)
            throw std::runtime_error("Capture needs the pipe opened by tools/record.py");
        for(auto& p:reads)p.copy=r.staging();
        for(auto& j:jobs)j.rgba.resize(size_t(r.width)*r.height*4);
        writer=std::thread([this]{run();});
    }
    void tap(double seconds,Buffer& frame){
        int target=int(seconds*Rate+offset);
        if(target<=last)return;
        if(issued-retired>=Lag)retire();
        Pending& p=reads[issued%Lag];p.index=last=target;
        r.ctx->CopyResource(p.copy.Get(),frame.tex.Get());issued++;
    }
    void finish(){
        while(retired<issued)retire();
        join();
        if(failed||last+1!=written)throw std::runtime_error("Incomplete capture");
    }
    ~Capture(){join();}
};
}
