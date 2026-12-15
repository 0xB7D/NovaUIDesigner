#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <windowsx.h>
#include <shellapi.h>
#include <string>
#include <d3d11.h>
#include <dwmapi.h>
#include "imgui_impl_win32.h"
#include "imgui_impl_dx11.h"
#include "../app_internal.hpp"
#include <algorithm>

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND,UINT,WPARAM,LPARAM);

namespace
{
    ID3D11Device* Device = nullptr;
    ID3D11DeviceContext* Context = nullptr;
    IDXGISwapChain* SwapChain = nullptr;
    ID3D11RenderTargetView* Target = nullptr;
    UINT ResizeWidth=0, ResizeHeight=0;
    float PendingDpi=0;
    bool AllowDoubleClickMaximize=true, CustomChrome=true, AllowResize=true;
    int MinWidth=240, MinHeight=160;
    Nova::TitleBarResult Caption;
    bool CaptionReady=false;
    bool CloseRequested=false;
    bool InputRequested=false;
    Nova::FileDropQueue PendingDrops;

    void ReleaseTarget()
    {
        if (Target) { Target->Release(); Target=nullptr; }
    }
    bool CreateTarget()
    {
        ID3D11Texture2D* buffer=nullptr;
        if (FAILED(SwapChain->GetBuffer(0,IID_PPV_ARGS(&buffer)))) return false;
        HRESULT hr=Device->CreateRenderTargetView(buffer,nullptr,&Target);
        buffer->Release();
        return SUCCEEDED(hr);
    }
    void Cleanup()
    {
        ReleaseTarget();
        if (SwapChain) { SwapChain->Release(); SwapChain=nullptr; }
        if (Context) { Context->Release(); Context=nullptr; }
        if (Device) { Device->Release(); Device=nullptr; }
    }
    bool CreateDevice(HWND hwnd)
    {
        DXGI_SWAP_CHAIN_DESC desc{};
        desc.BufferCount=2;
        desc.BufferDesc.Format=DXGI_FORMAT_R8G8B8A8_UNORM;
        desc.BufferUsage=DXGI_USAGE_RENDER_TARGET_OUTPUT;
        desc.OutputWindow=hwnd;
        desc.SampleDesc.Count=1;
        desc.Windowed=TRUE;
        desc.SwapEffect=DXGI_SWAP_EFFECT_DISCARD;
        const D3D_FEATURE_LEVEL levels[]={D3D_FEATURE_LEVEL_11_0,D3D_FEATURE_LEVEL_10_0};
        HRESULT hr=D3D11CreateDeviceAndSwapChain(nullptr,D3D_DRIVER_TYPE_HARDWARE,nullptr,0,
            levels,2,D3D11_SDK_VERSION,&desc,&SwapChain,&Device,nullptr,&Context);
        if (FAILED(hr))
            hr=D3D11CreateDeviceAndSwapChain(nullptr,D3D_DRIVER_TYPE_WARP,nullptr,0,
                levels,2,D3D11_SDK_VERSION,&desc,&SwapChain,&Device,nullptr,&Context);
        if (FAILED(hr)) return false;
        return CreateTarget();
    }
    LRESULT CALLBACK WndProc(HWND hwnd,UINT msg,WPARAM wp,LPARAM lp)
    {
        switch(msg)
        {
        case WM_NCCALCSIZE:
            if (CustomChrome && wp)
            {
                if (IsZoomed(hwnd))
                {
                    auto* p=reinterpret_cast<NCCALCSIZE_PARAMS*>(lp);
                    MONITORINFO mi{}; mi.cbSize=sizeof(mi);
                    if (GetMonitorInfoW(MonitorFromWindow(hwnd,MONITOR_DEFAULTTONEAREST),&mi))
                        p->rgrc[0]=mi.rcWork;
                }
                return 0;
            }
            break;
        case WM_NCHITTEST:
        {
            if(!CustomChrome)break;
            POINT p{GET_X_LPARAM(lp),GET_Y_LPARAM(lp)};
            ScreenToClient(hwnd,&p);
            RECT r{};
            GetClientRect(hwnd,&r);
            if (AllowResize && !IsZoomed(hwnd))
            {
                const int edge=static_cast<int>(7*ImGui_ImplWin32_GetDpiScaleForHwnd(hwnd));
                const bool l=p.x<edge, rt=p.x>=r.right-edge, top=p.y<edge, bottom=p.y>=r.bottom-edge;
                if (top && l) return HTTOPLEFT;
                if (top && rt) return HTTOPRIGHT;
                if (bottom && l) return HTBOTTOMLEFT;
                if (bottom && rt) return HTBOTTOMRIGHT;
                if (top) return HTTOP;
                if (bottom) return HTBOTTOM;
                if (l) return HTLEFT;
                if (rt) return HTRIGHT;
            }
            if (CaptionReady && Caption.ContainsDragPoint(ImVec2(static_cast<float>(p.x),static_cast<float>(p.y))))
                return HTCAPTION;
            return HTCLIENT;
        }
        case WM_NCLBUTTONDBLCLK:
            if (wp==HTCAPTION && !AllowDoubleClickMaximize) return 0;
            break;
        case WM_GETMINMAXINFO:
        {
            auto* info=reinterpret_cast<MINMAXINFO*>(lp);
            const float scale=ImGui_ImplWin32_GetDpiScaleForHwnd(hwnd);
            info->ptMinTrackSize.x=static_cast<LONG>(MinWidth*scale);
            info->ptMinTrackSize.y=static_cast<LONG>(MinHeight*scale);
            return 0;
        }
        case WM_DPICHANGED:
        {
            PendingDpi=HIWORD(wp)/96.0f;
            const RECT* r=reinterpret_cast<const RECT*>(lp);
            SetWindowPos(hwnd,nullptr,r->left,r->top,r->right-r->left,r->bottom-r->top,SWP_NOZORDER|SWP_NOACTIVATE);
            return 0;
        }
        case WM_SIZE:
            if (wp!=SIZE_MINIMIZED)
            {
                ResizeWidth=LOWORD(lp);
                ResizeHeight=HIWORD(lp);
            }
            return 0;
        case WM_DROPFILES:
        {
            const HDROP drop=reinterpret_cast<HDROP>(wp);
            POINT point{};
            if(DragQueryPoint(drop,&point))
            {
                const UINT count=DragQueryFileW(drop,0xFFFFFFFFu,nullptr,0);
                for(UINT i=0;i<count && PendingDrops.Events.size()<256;++i)
                {
                    const UINT length=DragQueryFileW(drop,i,nullptr,0);
                    if(!length || length>=32768) continue;
                    std::wstring wide(length+1,L'\0');
                    if(!DragQueryFileW(drop,i,wide.data(),length+1)) continue;
                    const int bytes=WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,wide.c_str(),-1,nullptr,0,nullptr,nullptr);
                    if(bytes<=1 || bytes>32768) continue;
                    std::string utf8(bytes,'\0');
                    if(WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,wide.c_str(),-1,utf8.data(),bytes,nullptr,nullptr))
                        PendingDrops.Push(utf8.c_str(),{float(point.x),float(point.y)});
                }
            }
            DragFinish(drop);
            InputRequested=true;
            return 0;
        }
        case WM_CLOSE:
            CloseRequested=true;
            return 0;
        case WM_LBUTTONDOWN:
        case WM_RBUTTONDOWN:
        case WM_MBUTTONDOWN:
        case WM_XBUTTONDOWN:
        case WM_MOUSEWHEEL:
        case WM_MOUSEHWHEEL:
        case WM_KEYDOWN:
        case WM_SYSKEYDOWN:
            InputRequested=true;
            break;
        case WM_DESTROY:
            PostQuitMessage(0);
            return 0;
        }
        if (ImGui::GetCurrentContext() && ImGui_ImplWin32_WndProcHandler(hwnd,msg,wp,lp))
            return 1;
        return DefWindowProcW(hwnd,msg,wp,lp);
    }
}

int Nova::RunApplication(const Nova::AppOptions& options, const Nova::AppDraw& draw, const Nova::AppDraw& drawWindows)
{
    if(ImGui::GetCurrentContext())return 1;
    AppContext app(options);
    CustomChrome=options.CustomTitleBar;AllowResize=options.Resizable;
    AllowDoubleClickMaximize=AllowResize&&(!CustomChrome||app.Title.ShowMaximize);
    MinWidth=std::clamp(options.MinWidth,1,8192);MinHeight=std::clamp(options.MinHeight,1,8192);
    ResizeWidth=ResizeHeight=0;PendingDpi=0;CaptionReady=CloseRequested=InputRequested=false;Caption={};PendingDrops.Clear();
    const int width=std::clamp(options.Width,MinWidth,8192);
    const int height=std::clamp(options.Height,MinHeight,8192);
    ImGui_ImplWin32_EnableDpiAwareness();
    HINSTANCE instance=GetModuleHandleW(nullptr);
    WNDCLASSEXW wc{};
    wc.cbSize=sizeof(wc);
    wc.style=CS_CLASSDC|CS_DBLCLKS;
    wc.lpfnWndProc=WndProc;
    wc.hInstance=instance;
    wc.hCursor=LoadCursorW(nullptr,IDC_ARROW);
    wc.hIcon=LoadIconW(nullptr,IDI_APPLICATION);
    wc.lpszClassName=L"NovaUIApplication";
    if (!RegisterClassExW(&wc)) return 1;
    float scale=ImGui_ImplWin32_GetDpiScaleForMonitor(MonitorFromPoint(POINT{0,0},MONITOR_DEFAULTTOPRIMARY));
    const int chars=MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,options.Title.c_str(),-1,nullptr,0);
    std::wstring title=chars>0?std::wstring(chars,L'\0'):L"Nova UI";
    if(chars>0)MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,options.Title.c_str(),-1,title.data(),chars);
    const DWORD style=AllowResize?(WS_OVERLAPPEDWINDOW):(WS_OVERLAPPED|WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX);
    RECT bounds{0,0,static_cast<LONG>(width*scale),static_cast<LONG>(height*scale)};
    if(!CustomChrome)AdjustWindowRectEx(&bounds,style,FALSE,0);
    HWND hwnd=CreateWindowExW(0,wc.lpszClassName,title.c_str(),style,
        CW_USEDEFAULT,CW_USEDEFAULT,bounds.right-bounds.left,bounds.bottom-bounds.top,nullptr,nullptr,instance,nullptr);
    if (!hwnd || !CreateDevice(hwnd))
    {
        Cleanup();
        if (hwnd) DestroyWindow(hwnd);
        UnregisterClassW(wc.lpszClassName,instance);
        MessageBoxW(nullptr,L"Unable to initialize DirectX 11.",L"Nova UI",MB_ICONERROR);
        return 1;
    }
    // DWM's Windows 11 corner preference; older systems may ignore it.
    const DWORD cornerPreference=2;
    if(CustomChrome)DwmSetWindowAttribute(hwnd,static_cast<DWMWINDOWATTRIBUTE>(33),&cornerPreference,sizeof(cornerPreference));
    SetWindowPos(hwnd,nullptr,0,0,0,0,SWP_FRAMECHANGED|SWP_NOMOVE|SWP_NOSIZE|SWP_NOZORDER);
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    auto& io=ImGui::GetIO();
    io.ConfigFlags|=ImGuiConfigFlags_NavEnableKeyboard;
    io.IniFilename=nullptr;
    // Segoe UI is installed with Windows; use ImGui's embedded fallback if not found.
    if (GetFileAttributesW(L"C:\\Windows\\Fonts\\segoeui.ttf")!=INVALID_FILE_ATTRIBUTES)
        io.Fonts->AddFontFromFileTTF("C:\\Windows\\Fonts\\segoeui.ttf",15.0f);
    else
        io.Fonts->AddFontDefaultVector();
    app.Theme.Scale=ImGui_ImplWin32_GetDpiScaleForHwnd(hwnd);
    // Respect the Windows client-animation preference by default.
    BOOL animationsAllowed=TRUE;
    if (SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION,0,&animationsAllowed,0) && !animationsAllowed)
    {
        app.Theme.Animations.Enabled=false;
    }
    Nova::ApplyTheme(app.Theme);
    if (!ImGui_ImplWin32_Init(hwnd))
    {
        ImGui::DestroyContext(); Cleanup(); DestroyWindow(hwnd); UnregisterClassW(wc.lpszClassName,instance); return 1;
    }
    if (!ImGui_ImplDX11_Init(Device,Context))
    {
        ImGui_ImplWin32_Shutdown(); ImGui::DestroyContext(); Cleanup(); DestroyWindow(hwnd); UnregisterClassW(wc.lpszClassName,instance); return 1;
    }
    Nova::PresentationAnimation presentation;
    presentation.Start(app.Theme);
    DragAcceptFiles(hwnd,TRUE);
    ShowWindow(hwnd,SW_SHOWDEFAULT);
    UpdateWindow(hwnd);
    bool done=false,occluded=false;
    int status=0;
    while (!done)
    {
        MSG msg{};
        while (PeekMessageW(&msg,nullptr,0,0,PM_REMOVE))
        {
            if (msg.message==WM_QUIT) done=true;
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
        if (done) break;
        if (CloseRequested)
        {
            CloseRequested=false;
            if (!presentation.IsClosing())
            {
                if (IsIconic(hwnd) || occluded || !presentation.BeginClose(app.Theme))
                {
                    DestroyWindow(hwnd);
                    break;
                }
            }
        }
        if (presentation.IsClosing() && (!presentation.IsRunning() || IsIconic(hwnd)))
        {
            DestroyWindow(hwnd);
            break;
        }
        if (!presentation.IsClosing() && (InputRequested || !Nova::AnimationsEnabled(app.Theme)))
            presentation.Finish(); // input during startup skips the entrance; no mismatched hit targets
        InputRequested=false;
        if (IsIconic(hwnd)) { Sleep(20); continue; }
        if (occluded && SwapChain->Present(0,DXGI_PRESENT_TEST)==DXGI_STATUS_OCCLUDED)
        {
            if (presentation.IsClosing()) { DestroyWindow(hwnd); break; }
            Sleep(20); continue;
        }
        occluded=false;
        if (ResizeWidth && ResizeHeight)
        {
            Context->OMSetRenderTargets(0,nullptr,nullptr);
            ReleaseTarget();
            HRESULT hr=SwapChain->ResizeBuffers(0,ResizeWidth,ResizeHeight,DXGI_FORMAT_UNKNOWN,0);
            ResizeWidth=ResizeHeight=0;
            if (FAILED(hr)||!CreateTarget()) { status=1; break; }
        }
        if (PendingDpi>0)
        {
            app.Theme.Scale=PendingDpi; PendingDpi=0;
            app.RequestThemeApply=true;
        }
        if (app.RequestThemeApply)
        {
            Nova::ApplyTheme(app.Theme); app.RequestThemeApply=false;
        }
        ImGui_ImplDX11_NewFrame();
        ImGui_ImplWin32_NewFrame();
        ImGui::NewFrame();
        app.Drops.Events.swap(PendingDrops.Events);
        PendingDrops.Clear();
        Caption=Nova::AppDetail::DrawFrame(app,io.DisplaySize,IsZoomed(hwnd)!=FALSE,draw,drawWindows);
        app.Drops.Clear();
        if(app.RequestClose){CloseRequested=true;app.RequestClose=false;}
        if (app.RequestStartupReplay)
        {
            app.RequestStartupReplay=false;
            if (!presentation.IsClosing()) presentation.Start(app.Theme);
        }
        if (!Nova::AnimationsEnabled(app.Theme))
            presentation.Finish();
        const Nova::PresentationFrame motion=presentation.Tick(io.DeltaTime);
        CaptionReady=motion.Finished && !presentation.IsClosing();
        AllowDoubleClickMaximize=AllowResize&&(!CustomChrome||app.Title.ShowMaximize);
        ImGui::Render();
        Nova::ApplyPresentation(ImGui::GetDrawData(),motion);
        const float clear[]={app.Theme.Window.x,app.Theme.Window.y,app.Theme.Window.z,1};
        Context->OMSetRenderTargets(1,&Target,nullptr);
        Context->ClearRenderTargetView(Target,clear);
        ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
        HRESULT hr=SwapChain->Present(1,0);
        occluded=hr==DXGI_STATUS_OCCLUDED;
        if (FAILED(hr)) { status=1; break; }
        if (presentation.IsClosing())
            continue;
        switch(Caption.Action)
        {
        case Nova::WindowAction::Minimize: PostMessageW(hwnd,WM_SYSCOMMAND,SC_MINIMIZE,0); break;
        case Nova::WindowAction::MaximizeRestore: PostMessageW(hwnd,WM_SYSCOMMAND,IsZoomed(hwnd)?SC_RESTORE:SC_MAXIMIZE,0); break;
        case Nova::WindowAction::Close: PostMessageW(hwnd,WM_CLOSE,0,0); break;
        default: break;
        }
    }
    ImGui_ImplDX11_Shutdown();
    ImGui_ImplWin32_Shutdown();
    ImGui::DestroyContext();
    Cleanup();
    if (IsWindow(hwnd)) DestroyWindow(hwnd);
    UnregisterClassW(wc.lpszClassName,instance);
    return status;
}
