// Offline test for the project's interactive Win32 launch path.
// The Win32 desktop object exists for this check only. Never call SwitchDesktop.
// The application is run with -silent to keep the user's audio undisturbed.
// No global input events or access to existing windows.
#include <windows.h>
#include <cstdio>
#include <cwchar>
#include <string>
struct OwnedWindow { DWORD process; HWND game{},dialog{}; };
static BOOL CALLBACK findOwned(HWND w,LPARAM data){
    auto& target=*reinterpret_cast<OwnedWindow*>(data);
    DWORD pid=0;GetWindowThreadProcessId(w,&pid);
    if(pid!=target.process)return TRUE;
    wchar_t kind[100]{};GetClassNameW(w,kind,100);
    if(wcscmp(kind,L"RiversBeyondViewer")==0)target.game=w;
    if(wcscmp(kind,L"#32770")==0)target.dialog=w;
    return TRUE;
}
static bool owns(HWND w,DWORD pid){
    DWORD n=0;if(!w||!GetWindowThreadProcessId(w,&n))return false;
    return n==pid;
}
int wmain(int argc,wchar_t** argv){
    if(argc<3||argc>4)return 2;
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    std::wstring mode=argc==4?argv[3]:L"";
    bool picture=mode==L"photo";if(picture)mode=L"";
    if(!mode.empty()&&mode!=L"probe"&&mode!=L"tour"&&mode!=L"seams")return 2;
    bool automatic=!mode.empty();
    auto name=L"RiversBeyondLocalTest"+std::to_wstring(GetCurrentProcessId())+L"T"+std::to_wstring(GetTickCount64());
    HDESK previous=GetThreadDesktop(GetCurrentThreadId());
    HDESK temporary=CreateDesktopW(name.c_str(),nullptr,nullptr,0,
        DESKTOP_CREATEWINDOW|DESKTOP_ENUMERATE|DESKTOP_READOBJECTS|DESKTOP_WRITEOBJECTS,nullptr);
    if(!temporary){std::printf("Cannot isolate the interactive check, no game started. %lu\n",GetLastError());return 3;}
    if(!SetThreadDesktop(temporary)){std::printf("Cannot attach the tester to its own surface; no game started. %lu\n",GetLastError());CloseDesktop(temporary);return 3;}
    STARTUPINFOW si{};si.cb=sizeof(si);si.lpDesktop=name.data();
    PROCESS_INFORMATION game{};
    std::wstring args=std::wstring(L"\"")+argv[1]+L"\" -silent";
    if(automatic)args+=mode==L"probe"?L" -probe -seconds 10":mode==L"tour"?L" -tour":L" -tour -seams";
    if(!CreateProcessW(argv[1],args.data(),nullptr,nullptr,FALSE,0,nullptr,argv[2],&si,&game)){
        std::printf("Launch failed %lu\n",GetLastError());SetThreadDesktop(previous);CloseDesktop(temporary);return 4;
    }
    auto start=GetTickCount64();
    OwnedWindow app{game.dwProcessId};
    bool appeared=false,ready=false;
    RECT r{};
    for(int i=0;i<400;i++){
        if(WaitForSingleObject(game.hProcess,40)==WAIT_OBJECT_0)break;
        EnumDesktopWindows(temporary,findOwned,reinterpret_cast<LPARAM>(&app));
        if(app.dialog)break;
        if(owns(app.game,app.process)&&IsWindowVisible(app.game)){
            appeared=true;
            DWORD_PTR reply=0;
            if(SendMessageTimeoutW(app.game,WM_NULL,0,0,SMTO_ABORTIFHUNG|SMTO_BLOCK,2000,&reply)){
                if(GetClientRect(app.game,&r)&&r.right>0&&r.bottom>0){ready=true;break;}
            }
        }
    }
    if(automatic){
        std::printf("Isolated desktop / Present(1) / -%ls / no desktop switch or user input.\n",mode.c_str());
        std::printf("Window %d, ready %d, %ld x %ld, %.3f seconds.\n",int(appeared),int(ready),r.right,r.bottom,(GetTickCount64()-start)*.001);
        bool done=ready&&WaitForSingleObject(game.hProcess,540000)==WAIT_OBJECT_0;
        if(!done){
            if(owns(app.dialog,app.process))PostMessageW(app.dialog,WM_CLOSE,0,0);
            if(owns(app.game,app.process))PostMessageW(app.game,WM_CLOSE,0,0);
            WaitForSingleObject(game.hProcess,4000);
        }
        DWORD result=STILL_ACTIVE;GetExitCodeProcess(game.hProcess,&result);
        CloseHandle(game.hThread);CloseHandle(game.hProcess);SetThreadDesktop(previous);CloseDesktop(temporary);
        std::printf("Completed %d, exit code %lu.\n",int(done),result);
        return done&&result==0?0:5;
    }
    std::printf("Interactive path: -silent only. Private test surface. No system input or desktop switch.\n");
    std::printf("Owned game window created %d, ready after first frame %d, client %ld x %ld, %.3f seconds.\n",
      int(appeared),int(ready),r.right,r.bottom,(GetTickCount64()-start)*.001);
    bool responsive=false,clean=false;
    if(ready&&picture&&owns(app.game,app.process)){
        PostMessageW(app.game,WM_KEYDOWN,VK_F8,1);
        PostMessageW(app.game,WM_KEYUP,VK_F8,1);
        std::printf("Sent photo request to this game HWND only.\n");
    }
    if(ready&&WaitForSingleObject(game.hProcess,1650)==WAIT_TIMEOUT&&owns(app.game,app.process)){
        DWORD_PTR result=0;
        responsive=SendMessageTimeoutW(app.game,WM_NULL,0,0,SMTO_ABORTIFHUNG|SMTO_BLOCK,2000,&result)!=0;
        if(responsive){
            PostMessageW(app.game,WM_KEYDOWN,VK_ESCAPE,1);
            clean=WaitForSingleObject(game.hProcess,4500)==WAIT_OBJECT_0;
        }
    }
    if(!clean){
        if(owns(app.dialog,app.process))PostMessageW(app.dialog,WM_CLOSE,0,0);
        if(owns(app.game,app.process))PostMessageW(app.game,WM_CLOSE,0,0);
        WaitForSingleObject(game.hProcess,3000);
    }
    DWORD exitCode=STILL_ACTIVE;GetExitCodeProcess(game.hProcess,&exitCode);
    std::printf("Responsive %d. Escape message sent to game only, exited %d. Process status %lu.\n",
      int(responsive),int(clean),exitCode);
    CloseHandle(game.hThread);CloseHandle(game.hProcess);SetThreadDesktop(previous);CloseDesktop(temporary);
    bool ok=appeared&&ready&&responsive&&clean&&exitCode==0;
    std::printf("%s\n",ok?"PASS":"INCOMPLETE");
    return ok?0:5;
}
