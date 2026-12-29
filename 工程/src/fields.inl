// Local CC0 recordings. The altitude and position of the listener are
// continuous. Every channel has its own time base, including behind the eye.
struct Surrounding {
    struct Layer {
        vector<PCM> ring;
        int extent=0; // samples after interpolation from 24 to 48 kHz
        int head=0;
        float gain=0,pan=0,front=0;
        float volume=0,across=0,face=0;
        void orient(float angle,float level,float coverage){
            float angleRad=angle*Rad;
            across=sinf(angleRad)*coverage;
            face=cosf(angleRad);
            volume=level*(.879f+.121f*face);
        }
        float delayed(int channel,float offset){
            // Use a small local phase. Retain fractional delays even after
            // hours of playback, independent of the absolute mixer cursor.
            int k=(int)offset;
            float fraction=offset-k;
            int ix=head+k;
            if(ix>=extent)ix-=extent;
            fraction=(fraction+float(ix&1))*.5f;
            ix=(ix>>1)*2+channel;
            int j=ix+2; if(j>=extent)j-=extent;
            return mix(float(ring[ix]),float(ring[j]),fraction)*(1.f/32768);
        }
        void output(V2& pair){
            gain=mix(gain,volume,.000363f);
            pan=mix(pan,across,.000621f);
            front=mix(front,face,.00053f);
            // A head-width delay, channel balance and a slightly narrower
            // image at the rear. No discrete left/right channel swaps.
            float l=delayed(0,14-12.36f*pan),r=delayed(1,14+12.36f*pan);
            float mid=(l+r)*.5f;
            float side=(l-r)*(.368f+.071f*front);
            pair.x+=gain*(mid+side)*(1-.624f*pan);
            pair.y+=gain*(mid-side)*(1+.624f*pan);
            if(++head==extent)head=0;
        }
    };
    std::array<Layer,6> beds;
    bool live=false;
    void load(Shoes& kit){
        // The synthesized mixer also works if this optional bank is absent.
        std::ifstream input(exeDir()/L"data"/L"fieldnotes.bin",std::ios::binary);
        u32 header[4];
        if(!input.read((char*)header,sizeof(header))||header[0]!=0x53524442||header[1]!=1||
                header[2]!=Rate/2||header[3]!=beds.size())return;
        for(auto& bed:beds){
            u32 count=0;
            if(!input.read((char*)&count,4)||count<48000||count>2400000)return;
            bed.ring.resize(2*count);
            if(!input.read((char*)bed.ring.data(),count*4))return;
            bed.extent=int(count*2);
        }
        std::array<vector<PCM>,24> clips;
        for(auto& c:clips){
            u32 count=0;
            if(!input.read((char*)&count,4)||count<6100||count>Shoes::Length)return;
            c.resize(count);
            if(!input.read((char*)c.data(),count*2))return;
        }
        for(unsigned id=0;id<clips.size();id++){
            auto& step=kit.samples[id];
            const auto& shoe=clips[id];
            float old=id<8?.283f:id<16?.356f:.302f;
            float gain=id<8?.299f:id<16?.289f:.303f;
            for(size_t j=0;j<step.size();j++)
                step[j]=old*step[j]+(j<shoe.size()?gain*shoe[j]*(1.f/32768):0);
        }
        live=true;
    }
    void listen(const Listener& ear,float height,float up,float town,float open,long long cursor){
        float yaw=ear.yaw,z=ear.p.y,x=ear.p.x;
        float climbing=smooth(-155,-96,z);
        float high=smooth(11,49,height);
        float meadow=smooth(-73,-12,z);
        float t=float(cursor%(12000ll*Rate))/Rate;
        float close=smooth(22,0,abs(x-3));
        // Water reflects against the right bank on the promenade. On the
        // approach it recedes beneath the bridge, still audible from behind.
        float bend=.91f+.09f*sinf(.31f*t+1.1f);
        beds[0].orient(84-yaw+29*climbing,bend*(.031f+.033f*close)*mix(1.f,.087f,high)*mix(1.f,.623f,climbing),.912f);
        float calling=.72f+.235f*sinf(.247f*t)+.191f*sinf(.073f*t+1.f);
        beds[1].orient((116-51*smooth(-240,-180,z))-yaw,(.043f*town+.011f*up+.017f*open)*calling,.755f);
        float breeze=.856f+.163f*sinf(.196f*t+1.8f)+.069f*sinf(t*.889f-.33f);
        beds[2].orient(-27-yaw-37*sinf(t*.039f),(.033f+.059f*up)*breeze,.36f);
        float gull=.721f+.284f*sinf(t*.328f-.316f)+.21f*sinf(t*.161f+2.47f);
        beds[3].orient(-65-yaw,(.011f*town+.031f*meadow)*gull,.872f);
        float dusk=.813f+.127f*sinf(t*.19f)+.107f*sinf(t*.117f+1.34f);
        beds[4].orient(144-yaw,(.033f*up+.027f*town+.018f*open)*dusk,.621f);
        beds[5].orient(55-yaw,.031f*meadow+.019f*town+.018f*(1-high),.827f);
    }
    V2 render(){
        V2 result;
        for(auto& bed:beds)bed.output(result);
        return result;
    }
};
