#pragma once
// Original stereo soundscape combined with CC0 field recordings.
// No network, microphones, system mixer changes or music.
#include "core.hpp"
#include <windows.h>
#include <mmsystem.h>
#include <atomic>
#include <thread>
#include <mutex>
#include <fstream>
#include <filesystem>
namespace valley::sound {
constexpr int Rate=48000;
using PCM=int16_t;
struct Listener {
    V2 p{.14f,Start};
    float yaw=0,phase=0,motion=0;
    bool enabled=false;
    static Listener at(const Walker& w,bool active=true){
        return {w.p,w.yaw,w.foot,w.weight,active};
    }
};
struct GrainSource {
    u32 value;
    float get(){
        value^=value<<13;value^=value>>17;value^=value<<5;
        return (value>>8)*(1.f/8388608.f)-1;
    }
    float between(float low,float high){return mix(low,high,.5f+.5f*get());}
};
struct Pole {
    float last=0;
    float tick(float x,float a){return last+=(x-last)*a;}
};
// A damped resonator excited by surface noise.
struct Band {
    float a=0,b=0,gain=0,s1=0,s2=0;
    void set(float hz,float decay){
        float r=expf(-1.f/(Rate*decay)),omega=Tau*hz/Rate;
        a=2*r*cosf(omega);b=r*r;gain=2*sinf(omega)*sqrtf(max(0.f,1-r));
    }
    float tick(float x){
        float w=gain*x+a*s1-b*s2;s2=s1;s1=w;return w;
    }
};
struct Bed {
    GrainSource white{829177};
    Pole deep,low,air,dust,leaves,fluent,wash,grit,speck,pool,town,highway;
    float wind(float gust){
        float n=white.get();
        float w=low.tick(n,.0238f)-deep.tick(n,.0064f);
        float sus=air.tick(n,.0824f)-low.last;
        float hi=leaves.tick(n,.316f)-dust.tick(n,.088f);
        return (1.04f*w+.169f*sus+.030f*hi*gust)*(.68f+.32f*gust);
    }
    float river(float wave){
        float n=white.get();
        float r=fluent.tick(n,.087f)-pool.tick(n,.013f);
        float s=wash.tick(n,.32f)-fluent.last;
        float f=grit.tick(n,.63f)-wash.last;
        float foam=speck.tick(fabsf(white.get()),.018f);
        return ( .559f*r+.193f*s*wave+.082f*f*foam)*(.28f+.595f*wave);
    }
    float city(){
        float n=white.get();
        return highway.tick(n,.0155f)-town.tick(n,.0039f);
    }
};
// Three surface families. Heel, roll and tiny independent grains make each footfall.
struct Shoes {
    static constexpr int Length=Rate*39/100,Variations=8;
    std::array<vector<float>,3*Variations> samples;
    Shoes(){
        GrainSource g{957631};
        for(int material=0;material<3;++material)for(int k=0;k<Variations;k++){
            bool deck=material==1,stone=material==2;
            float tone=g.between(.882f,1.122f),heel=g.between(.046f,.079f);
            auto& a=samples[material*Variations+k];a.resize(Length);
            Band bass,dry,grain,hollow;Pole lp,high,rub,knock,spike,dc;
            bass.set((deck?105:stone?181:138)*tone,deck?.058f:stone?.031f:.022f);
            dry.set(g.between(237,355)*tone,deck?.026f:stone?.014f:.008f);
            grain.set(g.between(647,1087),.0049f);
            hollow.set(g.between(421,538),deck?.016f:.0031f);
            float impact=0,toe=0,rough=0,amplitude=0,peak=0,signal=0;
            int toeStart=int(heel*Rate);
            for(int i=0;i<Length;i++){
                float t=i/float(Rate);
                if(i==23)impact=1;
                if(i==toeStart)toe=g.between(.49f,.73f);
                if(g.get()>.983f)rough=g.between(.17f,1);
                impact*=deck?.9964f:.9972f;toe*=.99838f;rough*=.978f;
                float n=g.get(),push=(impact+toe)*sat(i*(stone?.0095f:.0054f));
                amplitude=mix(amplitude,push,.069f);
                float body=bass.tick(n*amplitude);
                float tap=dry.tick(n*amplitude),chips=grain.tick(n*amplitude);
                float thump=lp.tick(n,.049f)-high.tick(n,.011f);
                float scratch=rub.tick(n,.434f)-knock.tick(n,.118f);
                float soft=thump*(amplitude+toe*.21f)*1.65f;
                float step=soft+body*(stone?.282f:.326f)+tap*(deck?.191f:stone?.177f:.131f)+chips*(stone?.109f:.051f);
                if(deck)step+=hollow.tick(g.get()*amplitude)*.097f;
                float brush=expf(-sq((t-heel*.89f)/.057f))*(1-expf(-t*272));
                float sand=(scratch*.64f+(g.get()>.936f?spike.tick(g.get(),.77f)*.51f:0))*brush*(.229f+rough);
                step+=sand*(deck?.176f:stone?.191f:.38f);
                float contact=(g.get()*.357f+scratch*1.3f)*impact*expf(-t*28.f);
                step+=contact*(stone?.38f:deck?.207f:.26f);
                signal+=(step-signal)*(stone?.59f:.47f);
                float x=(signal-dc.tick(signal,.0044f))*smooth(.39f,.316f,t);
                a[i]=x;peak=max(peak,fabsf(x));
            }
            float gain=g.between(.108f,.149f)/max(peak,.0001f);
            for(float& x:a)x*=gain;
        }
    }
};
struct Foot {
    const vector<float>* audio=nullptr;
    int position=0;
    float gain=1,pan=0;
    float tick(){
        if(!audio)return 0;
        float a=(*audio)[position++]*gain;
        if(position==int(audio->size()))audio=nullptr;
        return a;
    }
};
// Single short calls with small timing and pitch fluctuations. A call may turn
// into a trill. The clock is independent of the display refresh rate.
struct Call {
    float delay=0,age=0,length=0,base=0,slope=0,curve=0,vibrato=0,volume=0,phase=0,where=0;
    int repeats=0;
    bool insect=false;
    GrainSource g{4949503};
    float tick(){
        if(delay>0){delay-=1.f/Rate;return 0;}
        if(age>=length){
            if(repeats==0){
                repeats=insect?int(g.between(5,11)):int(g.between(1,4));
                base=insect?g.between(4340,5220):g.between(1920,3540);
                slope=g.between(-.41f,.28f);
                where=g.between(-175,175);
                volume=insect?g.between(.0021f,.0051f):g.between(.0041f,.0123f);
            }
            age=0;length=insect?g.between(.019f,.037f):g.between(.074f,.212f);
            base*=g.between(.969f,1.041f);
            curve=g.between(.11f,.53f);
            vibrato=g.between(5.3f,13.64f);
        }
        float u=age/length;
        float env=smooth(0,.19f,u)*smooth(1,.53f,u);
        float freq=base*(insect?1-.083f*u+.009f*g.get():
            1+slope*u+curve*(u-u*u)+.027f*sinf(Tau*vibrato*age)+.007f*g.get());
        phase+=freq/Rate;phase-=floorf(phase);
        age+=1.f/Rate;
        if(age>=length){
            repeats--;
            delay=repeats?(insect?g.between(.018f,.055f):g.between(.037f,.198f)):
                (insect?g.between(.764f,3.68f):g.between(4.91f,11.34f));
        }
        return env*(.875f*sinf(Tau*phase)+.125f*sinf(Tau*2*phase))*volume;
    }
};
struct Rill {
    GrainSource g{25316991};
    Band spray;
    float wait=0,age=0,vol=0,pan=0;
    float tick(){
        if(wait<=0){
            wait=g.between(.063f,.39f);pan=g.get();
            spray.set(g.between(333,1753),g.between(.002f,.012f));
            age=0;vol=g.between(.003f,.019f);
        }
        wait-=1.f/Rate;age+=1.f/Rate;
        float x=age<.034f?vol*g.get()*smooth(0,.0037f,age)*smooth(.034f,.006f,age):0;
        return age<.091f?spray.tick(x):0;
    }
};
#include "fields.inl"
struct Mixer {
    Shoes shoes;
    Surrounding field;
    Foot footsteps[4];
    GrainSource g{9873633};
    Bed air[3];
    Call swift,cricket;
    Rill drops;
    Pole damp[2],level;
    int step=0,which=0,head=0;
    std::array<std::array<float,4096>,2> reflection{};
    float timer=0,riverPan=0,birdPan=0,insectPan=0;
    float gust=.65f,wave=.54f,wind=.06f,water=.072f,city=.083f,grove=1;
    long long cursor=0;
    Mixer(){
        field.load(shoes);
        swift.delay=2.87f;
        cricket.delay=1.15f;cricket.insect=true;cricket.g.value=71477923;
        air[0].white.value=137301;air[1].white.value=469963;
    }
    void footfall(int material,float amount){
        auto& f=footsteps[which++%4];
        int id=(step*5+step/8*3)%Shoes::Variations;
        f.audio=&shoes.samples[material*Shoes::Variations+id];
        f.position=0;
        f.gain=mix(.42f,.875f,amount);f.pan=step%2?.169f:-.169f;
    }
    void block(PCM* out,int count,const Listener& ear){
        float z=ear.p.y,h=footY(ear.p.x,z);
        float town=smooth(-146,-188,z);
        float up=smooth(8,Summit,h),close=smooth(21,1,std::abs(ear.p.x-2));
        float open=smooth(-52,-10,z);
        int material=z<Ramp?0:z<Mouth?1:2;
        int phase=int(ear.phase/Pi+.68f);
        if(phase!=step){
            step=phase;
            if(ear.motion>.016f&&ear.enabled)footfall(material,ear.motion);
        }
        // Update source direction and propagation at block rate, filter at sample rate.
        float toWater=cosf(ear.yaw*Rad)*(.07f+.66f*town);
        float toBird=sinf((swift.where-ear.yaw)*Rad)*.65f;
        float toTree=sinf((cricket.where-ear.yaw)*Rad)*.63f;
        float windGoal=.058f+.107f*up+.011f*ear.motion;
        float riverGoal=(.101f+.044f*close)*mix(1.f,.093f,up);
        float cityGoal=.083f*town*(1+.64f*smooth(17,1,fabsf(z+222)));
        float groveGoal=.09f+.91f*town+.26f*open;
        if(field.live){
            field.listen(ear,h,up,town,open,cursor);
            windGoal*=.477f;riverGoal*=.395f;cityGoal*=.975f;groveGoal*=.153f;
        }
        for(int i=0;i<count;i++,cursor++){
            if((cursor&63)==0){
                float t=float(cursor/64)*(64.f/Rate);
                gust=.59f+.311f*sinf(.628f*t+.55f)+.128f*sinf(t*1.491f)+.098f*cosf(2.701f*t);
                wave=.63f+.241f*sinf(t*2.37f+.77f*sinf(t*.92f))+.167f*sinf(t*4.31f+.84f)+.089f*sinf(t*6.77f);
            }
            wind=mix(wind,windGoal,.00028f);water=mix(water,riverGoal,.00034f);
            city=mix(city,cityGoal,.00026f);grove=mix(grove,groveGoal,.00018f);
            riverPan=mix(riverPan,toWater,.00087f);birdPan=mix(birdPan,toBird,.001f);insectPan=mix(insectPan,toTree,.001f);
            float common=air[2].wind(gust)*wind*.61f+air[2].city()*city;
            float lap=air[2].river(wave)*water*.47f;
            float droplets=drops.tick()*water*5.76f;
            float call=swift.tick()*(.94f-.2f*up),insect=cricket.tick()*grove;
            V2 outside;
            if(field.live){outside=field.render();droplets*=.126f;call*=.172f;}
            float footstepsLR[2]={};
            for(auto& f:footsteps)if(f.audio){
                float y=f.tick();
                footstepsLR[0]+=y*(1-f.pan);footstepsLR[1]+=y*(1+f.pan);
            }
            float volume=level.tick(ear.enabled?1.f:0,.0018f);
            for(int channel=0;channel<2;channel++){
                float side=channel?1.f:-1.f;
                float raw=common+air[channel].wind(gust)*wind*.796f;
                raw+=(air[channel].river(wave)*water*.838f+lap+droplets*(1+side*.34f*drops.pan))*(1+side*riverPan*.64f);
                raw+=channel?outside.y:outside.x;
                raw+=call*(1+side*birdPan)+insect*(1+side*insectPan);
                float directStep=footstepsLR[channel],echo=reflection[channel][(head-827-channel*132)&4095]*.124f
                        +reflection[1-channel][(head-1865+channel*338)&4095]*.086f
                        +reflection[1-channel][(head-3661+channel*92)&4095]*.039f;
                reflection[channel][head]=directStep+call+insect+droplets+echo;
                raw+=directStep+damp[channel].tick(echo,.23f)*(.57f+.39f*town);
                float sample=raw*1.47f*volume;
                sample=sample/(1+.58f*fabsf(sample));
                out[i*2+channel]=PCM(std::clamp(sample,-.995f,.995f)*32767);
            }
            head=(head+1)&4095;
        }
    }
};
// Keep device calls off the render thread. Queued buffers are private to this one
// waveOut handle. On machines with no audio endpoint the walk remains available.
struct Output {
    static constexpr int Block=640,Count=4;
    HWAVEOUT device=nullptr;
    HANDLE ready=nullptr;
    std::atomic<bool> ending{false};
    std::atomic<int> delivered{0};
    std::atomic<int> error{0};
    std::mutex lock;
    Listener ear{};
    std::thread worker;
    std::array<WAVEHDR,Count> hdr{};
    std::array<std::array<PCM,Block*2>,Count> data{};
    void set(Listener listener){std::scoped_lock guard(lock);ear=listener;}
    bool start(){
        ready=CreateEventW(nullptr,FALSE,FALSE,nullptr);
        if(!ready)return false;
        WAVEFORMATEX f{WAVE_FORMAT_PCM,2,Rate,Rate*4,4,16,0};
        auto status=waveOutOpen(&device,WAVE_MAPPER,&f,(DWORD_PTR)ready,0,CALLBACK_EVENT);
        if(status!=MMSYSERR_NOERROR){device=nullptr;error=int(status);return false;}
        for(int i=0;i<Count;i++){
            hdr[i].lpData=(char*)data[i].data();
            hdr[i].dwBufferLength=Block*4;
            status=waveOutPrepareHeader(device,&hdr[i],sizeof(WAVEHDR));
            if(status!=MMSYSERR_NOERROR){error=int(status);return false;}
        }
        try{
            worker=std::thread([this]{
                try{
                    Mixer m;
                    int cur=0;
                    while(!ending){
                        auto& b=hdr[cur];
                        if(b.dwFlags&WHDR_INQUEUE){WaitForSingleObject(ready,40);continue;}
                        Listener snapshot;
                        {std::scoped_lock guard(lock);snapshot=ear;}
                        m.block(data[cur].data(),Block,snapshot);
                        auto result=waveOutWrite(device,&b,sizeof(WAVEHDR));
                        if(result!=MMSYSERR_NOERROR){error=int(result);break;}
                        cur=(cur+1)%Count;delivered++;
                    }
                }catch(...){error=-1;}
            });
        }catch(...){error=-2;return false;}
        return true;
    }
    ~Output(){
        ending=true;
        if(ready)SetEvent(ready);
        if(worker.joinable())worker.join();
        if(device){
            waveOutReset(device);
            for(auto& b:hdr)if(b.dwFlags&WHDR_PREPARED)waveOutUnprepareHeader(device,&b,sizeof(b));
            waveOutClose(device);
        }
        if(ready)CloseHandle(ready);
    }
};
// A PCM archive of the same mixer, synchronized to the times of the rendered frames.
struct Archive {
    std::ofstream file;
    Mixer bed;
    uint64_t samples=0;
    uint32_t peak=0;
    double energy[2]={};
    void header(){
        uint32_t bytes=uint32_t(samples*4),a[]={0x46464952,bytes+36,0x45564157,0x20746d66,16,0x20001,Rate,Rate*4,0x100004,0x61746164,bytes};
        file.seekp(0);file.write((char*)a,sizeof(a));
    }
    explicit Archive(std::filesystem::path dest):file(dest,std::ios::binary){
        header();if(!file)throw std::runtime_error("Cannot open PCM file");
    }
    void until(double seconds,const Listener& l){
        uint64_t target=uint64_t(max(0.,seconds)*Rate+.5);
        while(samples<target){
            int n=int(min(uint64_t(1024),target-samples));
            PCM audio[2048];bed.block(audio,n,l);
            for(int i=0;i<n*2;i++){
                int a=audio[i];peak=max(peak,uint32_t(abs(a)));energy[i%2]+=double(a)*a;
            }
            file.write((char*)audio,n*4);samples+=n;
        }
        if(!file)throw std::runtime_error("PCM write failure");
    }
    void finish(){
        header();file.close();
        if(!file)throw std::runtime_error("PCM finalization failure");
    }
};
inline int test(std::filesystem::path dir){
    std::ofstream out(dir/L"soundcheck.txt");
    Archive wav(dir/L"soundcheck.wav");
    constexpr int count=40*60;
    Walker p;Collider c;
    Output silent;
    // Exact silence on the physical endpoint. Audition material is written only
    // to the project file. No user's audio or desktop is captured.
    bool live=silent.start();
    for(int j=0;j<count;j++){
        if(j==0){p.p={.14f,-244};p.yaw=0;}
        if(j==600){p.p={.14f,-121};p.yaw=0;}
        if(j==1200){p.p={.14f,-7};p.yaw=0;}
        if(j==1800){p.p={.14f,-222};p.yaw=0;}
        if(j==2190){p.p={.14f,-222};p.yaw=180;}
        int frame=j%600;
        V2 key=j<1800&&frame<297?V2{0,1}:V2{};
        p.update(c,1/60.f,key,0,0,false,false,false);
        wav.until((j+1)/60.,Listener::at(p,j<1980||j>=2130));
    }
    wav.finish();
    // More than a full turn including the +/-180 seam and all six loop
    // splices. A separate test recording, never routed to the physical device.
    Archive circle(dir/L"headturn.wav");
    Walker look;look.p={};
    for(int k=0;k<60*62;k++){
        look.yaw=std::remainder(.12f*k,360.f);
        circle.until((k+1)/60.,Listener::at(look));
    }
    circle.finish();
    out<<"Turning samples "<<circle.samples<<" peak "<<circle.peak<<'\n';
    if(live){
        auto until=std::chrono::steady_clock::now()+std::chrono::seconds(2);
        while(silent.delivered<16&&silent.error==0&&std::chrono::steady_clock::now()<until)
            std::this_thread::sleep_for(std::chrono::milliseconds(13));
    }
    out<<"Local field recordings "<<wav.bed.field.live<<" | six beds and 24 contacts"<<'\n';
    out<<"Mixer sample rate "<<Rate<<" | stereo PCM frames "<<wav.samples<<" | peak "<<wav.peak<<'\n';
    for(int i=0;i<2;i++)out<<"channel "<<i+1<<" RMS dBFS "<<10*log10(wav.energy[i]/wav.samples/(32768.*32768.))<<'\n';
    out<<"Device open "<<live<<", silent buffers submitted "<<int(silent.delivered)<<", error "<<int(silent.error)<<'\n';
    return circle.peak<300||circle.peak>32000||!wav.bed.field.live||wav.peak>32000||wav.peak<300||wav.samples!=40*Rate||!live||silent.delivered<=Output::Count||silent.error?1:0;
}
}
