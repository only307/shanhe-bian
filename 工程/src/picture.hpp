#pragma once
#include "draw.hpp"
#include <future>

namespace valley {
// One outstanding exposure. Keep both GPU synchronization and PNG encoding
// off the critical path. This service is dormant until the player presses F8.
struct Album {
    Tex copy;
    ComPtr<ID3D11Query> ready;
    std::future<std::wstring> saved;
    double restore=0;
    bool pending=false;
    static std::wstring write(vector<u8> bgra,u32 w,u32 h){
        HRESULT hr=CoInitializeEx(nullptr,COINIT_MULTITHREADED);
        if(FAILED(hr))throw std::runtime_error("Photo encoding unavailable");
        struct COM { ~COM(){CoUninitialize();} } com;
        auto folder=exeDir()/L"照片";
        fs::create_directory(folder);
        DWORD flags=GetFileAttributesW(folder.c_str());
        if(flags==INVALID_FILE_ATTRIBUTES||(flags&FILE_ATTRIBUTE_REPARSE_POINT))throw std::runtime_error("Photo folder unavailable");
        SYSTEMTIME t{};GetLocalTime(&t);
        wchar_t name[128]{};
        swprintf_s(name,L"山河彼岸_%04d%02d%02d_%02d%02d%02d_%03d.png",
            t.wYear,t.wMonth,t.wDay,t.wHour,t.wMinute,t.wSecond,t.wMilliseconds);
        auto dest=folder/name;
        if(fs::exists(dest))throw std::runtime_error("Duplicate photo");
        Renderer::savePng(bgra,dest,w,h);
        return std::wstring(L"山河彼岸    ·    已保存    照片\\")+name;
    }
    void finish(Renderer& g){
        vector<u8> pixels;
        g.copyFrame(copy,pixels);
        pending=false;
        saved=std::async(std::launch::async,write,std::move(pixels),g.width,g.height);
    }
    void update(Renderer& g,HWND window,bool request){
        auto status=[&](const std::wstring& text){
            SetWindowTextW(window,text.c_str());restore=now()+2.7;
        };
        try{
            if(restore&&now()>restore){SetWindowTextW(window,L"山河彼岸    ·    Rivers Beyond");restore=0;}
            if(saved.valid()&&saved.wait_for(std::chrono::seconds(0))==std::future_status::ready)status(saved.get());
            if(pending&&g.ctx->GetData(ready.Get(),nullptr,0,D3D11_ASYNC_GETDATA_DONOTFLUSH)==S_OK)finish(g);
            if(request&&!pending&&!saved.valid()){
                if(!copy)copy=g.staging();
                if(!ready){
                    D3D11_QUERY_DESC q{D3D11_QUERY_EVENT,0};
                    DX(g.dev->CreateQuery(&q,&ready));
                }
                g.ctx->CopyResource(copy.Get(),g.output.tex.Get());
                g.ctx->End(ready.Get());pending=true;
            }
        }catch(...){
            pending=false;status(L"山河彼岸    ·    照片保存失败，请检查目录写入权限和磁盘空间");
        }
    }
    void close(Renderer& g){
        try{
            if(pending){g.sync();finish(g);}
            if(saved.valid())saved.get();
        }catch(...){}
    }
};
}
