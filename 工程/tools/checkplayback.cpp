// Local Windows platform decoder check for Rivers Beyond. No playback device,
// registry writes, URL, remote stream, desktop, microphone or system input.
#include <windows.h>
#include <mfapi.h>
#include <mfidl.h>
#include <mfreadwrite.h>
#include <wrl/client.h>
#include <propvarutil.h>
#include <cstdio>
#include <cmath>
#include <exception>
#include <stdexcept>
using Microsoft::WRL::ComPtr;
static void check(HRESULT rc,int line) {
    if(FAILED(rc)){std::printf("HRESULT %08lX at line %d\n",(unsigned long)rc,line);throw std::runtime_error("Decoder call failed");}
}
#define OK(expr) check((expr),__LINE__)
static void require(bool ok,const char* msg) {if(!ok)throw std::runtime_error(msg);}
static ComPtr<IMFMediaType> typeOf(IMFSourceReader* r,DWORD stream,GUID major,GUID sub) {
    ComPtr<IMFMediaType> choice,current;
    OK(MFCreateMediaType(&choice));
    OK(choice->SetGUID(MF_MT_MAJOR_TYPE,major));OK(choice->SetGUID(MF_MT_SUBTYPE,sub));
    OK(r->SetCurrentMediaType(stream,nullptr,choice.Get()));
    OK(r->GetCurrentMediaType(stream,&current));return current;
}
static void inspect(int argc,wchar_t** argv) {
    constexpr DWORD vid=MF_SOURCE_READER_FIRST_VIDEO_STREAM;
    constexpr DWORD sound=MF_SOURCE_READER_FIRST_AUDIO_STREAM;
    ComPtr<IMFByteStream> file;
    OK(MFCreateFile(MF_ACCESSMODE_READ,MF_OPENMODE_FAIL_IF_NOT_EXIST,MF_FILEFLAGS_NONE,argv[1],&file));
    ComPtr<IMFAttributes> attr;OK(MFCreateAttributes(&attr,2));
    OK(attr->SetUINT32(MF_READWRITE_ENABLE_HARDWARE_TRANSFORMS,FALSE));
    ComPtr<IMFSourceReader> src;
    OK(MFCreateSourceReaderFromByteStream(file.Get(),attr.Get(),&src));
    OK(src->SetStreamSelection(MF_SOURCE_READER_ALL_STREAMS,FALSE));
    OK(src->SetStreamSelection(sound,TRUE));
    auto pcm=typeOf(src.Get(),sound,MFMediaType_Audio,MFAudioFormat_PCM);
    UINT32 channels=0,freq=0;OK(pcm->GetUINT32(MF_MT_AUDIO_NUM_CHANNELS,&channels));
    OK(pcm->GetUINT32(MF_MT_AUDIO_SAMPLES_PER_SECOND,&freq));
    require(channels==2&&freq==48000,"Unexpected PCM");
    DWORD pcmBytes=0;int blocks=0;
    for(int i=0;i<40&&blocks<12;i++){
        DWORD flags=0;LONGLONG stamp=0;ComPtr<IMFSample> sample;
        OK(src->ReadSample(sound,0,nullptr,&flags,&stamp,&sample));
        if(flags&MF_SOURCE_READERF_ENDOFSTREAM)break;
        if(sample){DWORD length=0;OK(sample->GetTotalLength(&length));pcmBytes+=length;blocks++;}
    }
    require(blocks==12&&pcmBytes>0,"Incomplete PCM");
    std::printf("Windows Media Foundation / AAC to PCM: %u Hz, %u channels, %d blocks, %lu decoded bytes\n",freq,channels,blocks,pcmBytes);
    OK(src->SetStreamSelection(sound,FALSE));OK(src->SetStreamSelection(vid,TRUE));
    auto raw=typeOf(src.Get(),vid,MFMediaType_Video,MFVideoFormat_NV12);
    UINT32 w=0,h=0;OK(MFGetAttributeSize(raw.Get(),MF_MT_FRAME_SIZE,&w,&h));
    require(w==1920&&h==1080,"Unexpected dimensions");
    std::printf("Windows Media Foundation / H.264 to NV12: %u x %u\n",w,h);
    int ok=0;
    for(int j=2;j<argc;j++){
        const double aim=std::wcstod(argv[j],nullptr);require(aim>=0&&aim<400,"Invalid target");
        PROPVARIANT v{};v.vt=VT_I8;v.hVal.QuadPart=llround(aim*10000000);
        OK(src->SetCurrentPosition(GUID_NULL,v));
        bool done=false;
        for(int i=0;i<420&&!done;i++){
            DWORD flags=0;LONGLONG stamp=0;ComPtr<IMFSample> sample;
            OK(src->ReadSample(vid,0,nullptr,&flags,&stamp,&sample));
            if(flags&MF_SOURCE_READERF_ENDOFSTREAM)break;
            if(!sample)continue;
            double t=stamp*1e-7;
            if(t<aim-.0167)continue;
            DWORD size=0;OK(sample->GetTotalLength(&size));
            std::printf("target %10.5f s | decoded %10.5f s | %lu bytes\n",aim,t,size);
            require(size>=w*h*3/2&&fabs(t-aim)<.0667,"Unexpected seek target");
            done=true;
        }
        require(done,"Decoded frame not found");++ok;
    }
    std::printf("PASS %d chapter / spot seeks. No sound played.\n",ok);
}
int wmain(int argc,wchar_t** argv){
    if(argc<3)return 2;
    if(FAILED(CoInitializeEx(nullptr,COINIT_MULTITHREADED)))return 3;
    if(FAILED(MFStartup(MF_VERSION))){CoUninitialize();return 4;}
    int rc=0;try{inspect(argc,argv);}catch(const std::exception& e){std::printf("ERROR %s\n",e.what());rc=1;}
    MFShutdown();CoUninitialize();return rc;
}
