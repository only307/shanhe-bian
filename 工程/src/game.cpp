#include "draw.hpp"
#include "sound.hpp"
#include "capture.hpp"
#include "picture.hpp"
#include <shellapi.h>
#include <imm.h>
#pragma comment(lib,"imm32.lib")
#include <iomanip>
namespace valley {
struct App {
    HWND window=nullptr;
    bool quit=false,active=false,grab=false,fullScreen=false,automated=false;
    bool held[256]={};
    int mx=0,my=0,absX=-1,absY=-1;
    bool takePhoto=false,fine=false;
    float heldSeconds=0;
    // Space is opt-in. Integrate a short ease at both ends; evaluate from
    // an absolute origin to return to the exact heading after a full turn.
    bool revolve=false;
    double span=0;
    float originYaw=0;
    float follow(const Walker& player,float dt,float scale){
        constexpr double seconds=50.0,ramp=1.36;
        if(span==0)originYaw=player.yaw;
        double t=span=min(seconds,span+double(dt)*scale);
        auto ease=[](double f){return f*f*f*(1-.5*f);};
        double distance=t<ramp?ramp*ease(t/ramp):
            (t>seconds-ramp?seconds-ramp-ramp*ease((seconds-t)/ramp):t-.5*ramp);
        if(t>=seconds){
            revolve=false;
            return std::remainder(originYaw-player.yaw,360.f);
        }
        return float(std::remainder(double(originYaw)-player.yaw+360.*distance/(seconds-ramp),360.));
    }
    bool muted=false,fitPending=false,resetMotion=false;
    int sensitivityStep=0;
    float degreesPerCount()const{return .045f*exp2f(float(sensitivityStep)*.5f);}
    RECT saved{};
    void capture(bool enable){
        if(!window)return;
        if(!enable||grab!=enable)memset(held,0,sizeof(held));
        if(!enable){resetMotion=true;fine=false;heldSeconds=0;revolve=false;span=0;}
        if(grab==enable)return;
        grab=enable;mx=my=0;absX=absY=-1;
        if(automated)return;
        if(enable){
            RECT rect;GetClientRect(window,&rect);
            MapWindowPoints(window,nullptr,(POINT*)&rect,2);
            ClipCursor(&rect);SetCursor(nullptr);
        }else{
            ClipCursor(nullptr);SetCursor(LoadCursor(nullptr,IDC_ARROW));memset(held,0,sizeof(held));
        }
    }
    void processMouse(const RAWMOUSE& r){
        if(!grab)return;
        if(r.usFlags&MOUSE_MOVE_ABSOLUTE){
            if(absX!=-1){
                mx+=MulDiv(r.lLastX-absX,GetSystemMetrics(SM_CXSCREEN),65535);
                my+=MulDiv(r.lLastY-absY,GetSystemMetrics(SM_CYSCREEN),65535);
            }
            absX=r.lLastX;absY=r.lLastY;
        }else{mx+=r.lLastX;my+=r.lLastY;}
    }
    void control(Walker& player,const Collider& collider,float dt){
        if(!active||!grab)return;
        if(resetMotion){player.velocity={};player.weight=0;resetMotion=false;}
        auto* k=held;
        // The ordinary field of view changes over the last stretch of bridge.
        // Preserve normal turn distance. Only deliberate magnification slows it.
        float sensitivity=degreesPerCount()*min(1.f,player.fov/player.field());
        // Latch fine control until the arrows have been released. A released
        // Ctrl key must never speed the camera up by surprise. Mouse input
        // remains one-to-one and releasing the arrows stops the camera now.
        int horizontal=k[VK_RIGHT]-k[VK_LEFT],vertical=k[VK_UP]-k[VK_DOWN];
        if(!(horizontal||vertical)){fine=false;heldSeconds=0;}
        else if(k[VK_CONTROL])fine=true;
        float gain=min(1.f,tanf(player.fov*.5f*Rad)/tanf(27.6f*Rad));
        if(fine){
            heldSeconds=min(.19f,heldSeconds+dt);
            gain*=.174f+.826f*smooth(0,.18f,heldSeconds);
        }
        bool takingControl=horizontal||vertical||mx||my||k['W']||k['S']||k['A']||k['D'];
        if(takingControl)revolve=false;
        float look=dt*(fine?5.33f*gain:64)*vertical-my*sensitivity;
        float turn=dt*(fine?7.2f*gain:84)*horizontal+mx*sensitivity;mx=my=0;
        if(revolve)turn=follow(player,dt,gain);
        player.update(collider,dt,{float(k['D']-k['A']),float(k['W']-k['S'])},turn,look,k[VK_SHIFT],k[VK_CONTROL],k[VK_RBUTTON]||k['Z']);
    }
    void fit(Renderer& r){
        if(!fitPending)return;
        RECT rect{};GetClientRect(window,&rect);
        if(fullScreen)r.fit(rect.right-rect.left,rect.bottom-rect.top);
        else r.fit(r.width,r.height);
        fitPending=false;
    }
    void fullscreen(){
        bool was=grab;capture(false);
        const DWORD flags=SWP_FRAMECHANGED|(automated?SWP_NOACTIVATE|SWP_NOZORDER:0);
        if(!fullScreen){
            GetWindowRect(window,&saved);
            MONITORINFO m={sizeof(MONITORINFO)};
            GetMonitorInfo(MonitorFromWindow(window,MONITOR_DEFAULTTONEAREST),&m);
            RECT r=m.rcMonitor;
            int w=r.right-r.left,h=r.bottom-r.top;
            // Borderless, no change of display mode. The presenter inserts black bars.
            SetWindowLongPtr(window,GWL_STYLE,WS_POPUP|(IsWindowVisible(window)?WS_VISIBLE:0));
            SetWindowPos(window,HWND_TOP,r.left,r.top,w,h,flags);
        }else{
            SetWindowLongPtr(window,GWL_STYLE,WS_OVERLAPPED|WS_SYSMENU|WS_CAPTION|WS_MINIMIZEBOX|(IsWindowVisible(window)?WS_VISIBLE:0));
            SetWindowPos(window,HWND_TOP,saved.left,saved.top,saved.right-saved.left,saved.bottom-saved.top,flags);
        }
        fullScreen=!fullScreen;fitPending=true;capture(was);
    }
    LRESULT event(HWND h,UINT msg,WPARAM w,LPARAM l){
        switch(msg){
        case WM_SETFOCUS:active=true;capture(true);return 0;
        case WM_KILLFOCUS:active=false;capture(false);return 0;
        case WM_CLOSE:case WM_DESTROY:quit=true;capture(false);return 0;
        case WM_SETCURSOR:if(!automated&&grab&&LOWORD(l)==HTCLIENT){SetCursor(nullptr);return TRUE;}break;
        case WM_LBUTTONDOWN:if(active)capture(true);return 0;
        case WM_RBUTTONDOWN:held[VK_RBUTTON]=true;return 0;
        case WM_RBUTTONUP:held[VK_RBUTTON]=false;return 0;
        case WM_KEYDOWN:
            if(w<256){
                if(w==VK_ESCAPE){quit=true;capture(false);}
                if(!(l&(1ULL<<30))){
                    if(w=='M')muted=!muted;
                    if(w==VK_SPACE&&active&&grab){revolve=!revolve;span=0;}
                    if(w==VK_OEM_MINUS||w==VK_SUBTRACT)sensitivityStep=max(-4,sensitivityStep-1);
                    if(w==VK_OEM_PLUS||w==VK_ADD)sensitivityStep=min(4,sensitivityStep+1);
                    if(w=='0'||w==VK_NUMPAD0)sensitivityStep=0;
                    if(w==VK_F11)fullscreen();
                    if(w==VK_F8&&!automated)takePhoto=true;
                    if(w==VK_TAB)capture(!grab);
                }
                held[w]=true;
            }
            return 0;
        case WM_KEYUP:if(w<256)held[w]=false;return 0;
        case WM_INPUT:
            if(grab){
                RAWINPUT raw{};UINT size=sizeof(raw);
                if(GetRawInputData((HRAWINPUT)l,RID_INPUT,&raw,&size,sizeof(RAWINPUTHEADER))==sizeof(raw)&&
                   raw.header.dwType==RIM_TYPEMOUSE)processMouse(raw.data.mouse);
            }
            break;
        }
        return DefWindowProc(h,msg,w,l);
    }
    static LRESULT CALLBACK trampoline(HWND h,UINT msg,WPARAM w,LPARAM l){
        App* app=(App*)GetWindowLongPtr(h,GWLP_USERDATA);
        if(msg==WM_NCCREATE){
            app=(App*)((CREATESTRUCT*)l)->lpCreateParams;
            app->window=h;SetWindowLongPtr(h,GWLP_USERDATA,(LONG_PTR)app);
        }
        return app?app->event(h,msg,w,l):DefWindowProc(h,msg,w,l);
    }
    void open(int w,int h,bool automatic){
        automated=automatic;
        WNDCLASS wc={};wc.lpfnWndProc=trampoline;wc.hInstance=GetModuleHandle(nullptr);
        wc.hCursor=LoadCursor(nullptr,IDC_ARROW);wc.hIcon=LoadIcon(wc.hInstance,MAKEINTRESOURCE(101));
        wc.lpszClassName=L"RiversBeyondViewer";
        RegisterClass(&wc);
        RECT desktop{};SystemParametersInfo(SPI_GETWORKAREA,0,&desktop,0);
        int width=desktop.right-desktop.left,height=desktop.bottom-desktop.top;
        w=min({w,width-42,(height-74)*16/9})/16*16;h=w*9/16;
        RECT r{0,0,w,h};
        DWORD style=WS_OVERLAPPED|WS_CAPTION|WS_MINIMIZEBOX|WS_SYSMENU;
        AdjustWindowRect(&r,style,FALSE);
        int x=desktop.left+(width-r.right+r.left)/2,y=desktop.top+(height-r.bottom+r.top)/2;
        window=CreateWindowEx(automatic?WS_EX_NOACTIVATE:0,wc.lpszClassName,L"山河彼岸    ·    Rivers Beyond",style,
           x,y,r.right-r.left,r.bottom-r.top,nullptr,nullptr,wc.hInstance,this);
        if(!window)throw std::runtime_error("Window creation failed");
        // This window has no editable text. Leave the user’s IME and other
        // applications untouched while WASD is directed to this client.
        ImmAssociateContext(window,nullptr);
        if(!automatic){
            RAWINPUTDEVICE mouse{1,2,0,window};
            if(!RegisterRawInputDevices(&mouse,1,sizeof(mouse)))throw std::runtime_error("Mouse registration failed");
        }
    }
    void show(){
        ShowWindow(window,automated?SW_SHOWNOACTIVATE:SW_SHOW);
        if(!automated){SetFocus(window);capture(GetFocus()==window);}
    }
    bool messages(){
        MSG msg;
        while(PeekMessage(&msg,nullptr,0,0,PM_REMOVE)){
            if(msg.message==WM_QUIT)quit=true;
            TranslateMessage(&msg);DispatchMessage(&msg);
        }
        return !quit;
    }
    ~App(){capture(false);if(window)DestroyWindow(window);}
};
struct Opt {
    int argc;wchar_t** argv;
    int find(const std::wstring& flag)const{for(int i=1;i<argc;i++)if(argv[i]==flag)return i;return 0;}
    int num(const std::wstring& flag,int def)const{int i=find(flag);return (i&&i+1<argc)?_wtoi(argv[i+1]):def;}
};
fs::path records(){return exeDir().parent_path().parent_path()/L"制作记录";}
#include "occlusion.inl"
int shots(const Opt& args,int width,int height){
    Renderer g;std::ofstream log(records()/L"build"/L"shots.log");
    double start=now();g.init(nullptr,width,height,true);g.sync();
    log<<utf8(g.desc.Description)<<" | "<<width<<"x"<<height<<" | loaded in "<<now()-start<<" s\n"<<std::flush;
    log<<"Shanghai environment | "<<g.probeTime*1000<<" ms | "<<g.probeMb<<" MiB cube | adapter usage before "
       <<g.usageBefore<<" MiB, after "<<g.usageAfter<<" MiB\n"<<std::flush;
    std::ifstream f(records()/L"build"/L"views.txt");
    fs::path output=records()/L"预览";
    float x,z,yaw,pitch,fov,t;std::string name;
    if(!f)throw std::runtime_error("No shots file found");
    int n=std::clamp(args.num(L"-frames",9),1,80);
    g.viewRange.enabled=!args.find(L"-unculled");
    g.panorama=args.find(L"-panorama")!=0;
    g.reuseMirror=!args.find(L"-fullwater");
    g.halfRivers=!args.find(L"-oneside");
    g.detailEnabled=!args.find(L"-fullmesh");
    g.peakEnabled=!args.find(L"-nopeak");
    g.lakeCull=!args.find(L"-nolakecull");
    g.refineRanges=!args.find(L"-widegroups");
    g.useMask=!args.find(L"-directleaves");
    g.coalesce=!args.find(L"-separated");
    const bool frozen=args.find(L"-reference")!=0;
    DepthAudit audit;
    if(args.find(L"-subtract"))audit.subtract(g,records()/L"build");
    if(args.find(L"-sightcheck"))audit.open(g,records()/L"build");
    if(args.find(L"-groups"))g.batchLog.open(records()/L"build"/L"groups.csv");
    const float pan=args.num(L"-pan100",0)*.01f;
    Timing timer;
    std::ofstream csv;
    bool profiling=args.find(L"-timing")!=0;
    bool paired=args.find(L"-paired")!=0&&profiling;
    bool compact=!args.find(L"-openmirror");
    g.viewRange.compact=compact;
    if(profiling){
        timer.create(g.dev.Get(),g.ctx.Get(),n);
        csv.open(records()/L"build"/L"gpu.csv");Timing::header(csv);
    }
    while(f>>name>>x>>z>>yaw>>pitch>>fov>>t){
        if(name.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-_")!=std::string::npos)throw std::runtime_error("Invalid shot name");
        Camera c{{x,footY(x,z)+1.625f,z},yaw,pitch,fov};
        g.reset=true;
        g.reportView=name;
        if(args.find(L"-phase"))g.frame=u32(args.num(L"-phase",0))&1023;
        if(profiling){
            for(int j=0;j<5;j++)g.render(c,t-.016f*(5-j));
            g.sync();g.timing=&timer;timer.start();
        }
        double s=now();
        // The last pose is identical when switching to a time-frozen
        // reference. Difference images then reveal temporal artifacts.
        for(int i=0;i<n;i++){
            // ABBA interleaving compares two reflection paths in one GPU
            // timestamp interval. Outside the profiler no switching occurs.
            if(paired)g.viewRange.compact=((i+1)&2)!=0;
            if(profiling&&args.find(L"-pairtrim"))g.refineRanges=((i+1)&2)!=0;
            if(profiling&&args.find(L"-pairlake"))g.lakeCull=((i+1)&2)!=0;
            if(profiling&&args.find(L"-pairpeak"))g.peakEnabled=((i+1)&2)!=0;
            Camera sample=c;
            sample.yaw+=frozen?0:pan*(i+1-n);
            g.render(sample,t+.016f*(frozen?n-1:i));
            if(i>=n-args.num(L"-series",0))g.snapshot(g.output,output/(name+"-"+std::to_string(i)+".png"));
        }
        g.viewRange.compact=compact;
        if(!audit.groups.empty())audit.test(g,c,name);
        if(profiling){timer.stop();g.timing=nullptr;}
        g.sync();
        if(profiling&&!timer.report(csv,name))log<<"Timestamp interval invalid for "<<name<<"\n";
        double elapsed=now()-s;
        log<<name<<" | "<<g.drawcalls<<" calls | "<<g.triangles<<" tri | "<<1000.*elapsed/n<<" ms\n"<<std::flush;
        if(!args.find(L"-nopic"))g.snapshot(g.output,output/(name+".png"));
    }
    return 0;
}
#include "bench.inl"
#include "sweep.inl"
#include "checkstill.inl"
#include "lookout_test.inl"
#include "checkcontrols.inl"
#include "route.inl"
int play(Opt opt,int w,int h){
    App app;app.open(w,h,false);
    Renderer g;g.init(app.window,w,h);
    g.reuseMirror=!opt.find(L"-fullwater");
    g.lakeCull=!opt.find(L"-nolakecull");
    g.refineRanges=!opt.find(L"-widegroups");
    Walker player;
    // The two entry points share the very same world, controls and walkable
    // route. Only the initial position differs. The bridge is open both ways.
    bool summit=opt.find(L"-summit")!=0||fs::path(opt.argv[0]).filename()==L"直达观景台.exe";
    if(summit){player.p={};player.fov=55.2f;player.pitch=.36f;}
    // Complete one sample sequence before showing fine wires and the foliage.
    for(int k=0;k<8;++k)g.render(player.camera(),0);
    g.present(0);app.show();
    Album album;
    sound::Output ambience;
    if(!opt.find(L"-silent"))ambience.start();
    double start=now();float t=0;
    while(app.messages()){
        double b=now();float dt=std::clamp(float(b-start),.0001f,.080f);start=b;
        if(!app.active||IsIconic(app.window)){
            ambience.set(sound::Listener::at(player,false));
            WaitMessage();start=now();continue;
        }
        app.fit(g);
        app.control(player,g.collider,dt);
        ambience.set(sound::Listener::at(player,!app.muted));
        t+=dt;
        g.render(player.camera(),t);
        album.update(g,app.window,app.takePhoto);app.takePhoto=false;
        g.present(1);
    }
    album.close(g);
    return 0;
}
int start(Opt opt){
    int w=std::clamp(opt.num(L"-width",1920),640,3840);w=(w/16)*16;
    int h=w*9/16;
    if(opt.find(L"-shots"))return shots(opt,w,opt.find(L"-panorama")?w:h);
    if(opt.find(L"-tour")||opt.find(L"-rehearse"))return tour(opt,w,h);
    if(opt.find(L"-soundtest"))return sound::test(records()/L"build");
    if(opt.find(L"-controls"))return checkControls(w,h);
    if(opt.find(L"-routetest"))return testLookout(w,h,true);
    if(opt.find(L"-lookouttest"))return testLookout(w,h);
    if(opt.find(L"-still"))return checkStill(w,h);
    if(opt.find(L"-sweep"))return sweepTest(opt,w,h);
    if(opt.find(L"-probe"))return probe(opt,w,h);
    return play(opt,w,h);
}
}
int WINAPI wWinMain(HINSTANCE,HINSTANCE,PWSTR,int){
    using namespace valley;
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    CoInitializeEx(nullptr,COINIT_MULTITHREADED);
    int n=0;auto* a=CommandLineToArgvW(GetCommandLineW(),&n);
    int result=0;
    try{ result=start({n,a}); }
    catch(std::exception& e){
        if(n>1)std::ofstream(records()/L"build"/L"error.log")<<e.what();
        else MessageBoxA(nullptr,e.what(),"Rivers Beyond - initialization error",MB_OK|MB_ICONERROR);
        result=1;
    }
    LocalFree(a);CoUninitialize();return result;
}
