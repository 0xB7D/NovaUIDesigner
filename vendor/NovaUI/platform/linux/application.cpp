#include <SDL.h>
#include "imgui_impl_sdl2.h"
#include "imgui_impl_opengl3.h"
#include "imgui_impl_opengl3_loader.h"
#include "../app_internal.hpp"
#include "nova/rounded_window.hpp"
#include <cstdlib>

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <vector>

namespace
{
    struct CaptionState
    {
        Nova::TitleBarResult Bar;
        ImVec2 ClientSize = ImVec2(0, 0);
        float Scale = 0.0f;
        bool Ready = false, Resizable = true;
        int MinWidth = 240, MinHeight = 160;
    };

    SDL_HitTestResult SDLCALL HitTest(SDL_Window* window, const SDL_Point* p, void* data)
    {
        const auto& state = *static_cast<CaptionState*>(data);
        int w = 0, h = 0;
        SDL_GetWindowSize(window, &w, &h);
        if (state.Resizable && !(SDL_GetWindowFlags(window) & (SDL_WINDOW_MAXIMIZED | SDL_WINDOW_FULLSCREEN)))
        {
            const int edge = std::max(4, static_cast<int>(7 * state.Scale));
            const bool l = p->x < edge, r = p->x >= w - edge;
            const bool t = p->y < edge, b = p->y >= h - edge;
            if (t && l) return SDL_HITTEST_RESIZE_TOPLEFT;
            if (t && r) return SDL_HITTEST_RESIZE_TOPRIGHT;
            if (b && l) return SDL_HITTEST_RESIZE_BOTTOMLEFT;
            if (b && r) return SDL_HITTEST_RESIZE_BOTTOMRIGHT;
            if (t) return SDL_HITTEST_RESIZE_TOP;
            if (b) return SDL_HITTEST_RESIZE_BOTTOM;
            if (l) return SDL_HITTEST_RESIZE_LEFT;
            if (r) return SDL_HITTEST_RESIZE_RIGHT;
        }
        // Only the caption's drag zone belongs to the window manager. The
        // colored control buttons must remain ordinary ImGui input targets.
        if (state.Ready && state.ClientSize.x == w && state.ClientSize.y == h &&
            state.Bar.ContainsDragPoint(ImVec2(static_cast<float>(p->x), static_cast<float>(p->y))))
            return SDL_HITTEST_DRAGGABLE;
        return SDL_HITTEST_NORMAL;
    }

    float WindowScale(SDL_Window* window)
    {
        // Wayland uses logical client coordinates; the ImGui SDL backend handles
        // framebuffer scaling separately. Avoid using framebuffer scale twice.
        return std::clamp(ImGui_ImplSDL2_GetContentScaleForWindow(window), 1.0f, 3.0f);
    }

    void UpdateScale(SDL_Window* window, Nova::AppContext& app, CaptionState& caption)
    {
        const float scale = WindowScale(window);
        if (app.Theme.Scale != scale)
        {
            app.Theme.Scale = scale;
            app.RequestThemeApply = true;
        }
        if (caption.Scale != scale)
        {
            caption.Scale = scale;
            SDL_SetWindowMinimumSize(window, static_cast<int>(caption.MinWidth * scale), static_cast<int>(caption.MinHeight * scale));
        }
    }

    bool IsInput(const SDL_Event& e)
    {
        return e.type == SDL_MOUSEBUTTONDOWN || e.type == SDL_MOUSEWHEEL ||
               e.type == SDL_KEYDOWN || e.type == SDL_TEXTINPUT || e.type == SDL_FINGERDOWN;
    }

    // RAII makes every failed initialization path shut down in the right order.
    struct Host
    {
        SDL_Window* Window = nullptr;
        SDL_GLContext GL = nullptr;
        bool SDL = false, ImGuiContext = false, Platform = false, Renderer = false;
        CaptionState Caption;

        ~Host()
        {
            if (Window && GL) SDL_GL_MakeCurrent(Window, GL);
            if (Renderer) ImGui_ImplOpenGL3_Shutdown();
            if (Platform) ImGui_ImplSDL2_Shutdown();
            if (ImGuiContext) ImGui::DestroyContext();
            if (Window) SDL_SetWindowHitTest(Window, nullptr, nullptr);
            if (GL) SDL_GL_DeleteContext(GL);
            if (Window) SDL_DestroyWindow(Window);
            if (SDL) SDL_Quit();
        }
    };

    void ToggleMaximize(SDL_Window* window)
    {
        if (SDL_GetWindowFlags(window) & SDL_WINDOW_MAXIMIZED) SDL_RestoreWindow(window);
        else SDL_MaximizeWindow(window);
    }
}

int Nova::RunApplication(const Nova::AppOptions& options, const Nova::AppDraw& draw, const Nova::AppDraw& drawWindows)
{
    if(ImGui::GetCurrentContext())return 1;
    AppContext app(options);
    bool nativeTitlebar=!options.CustomTitleBar;
    const int minWidth=std::clamp(options.MinWidth,1,8192);
    const int minHeight=std::clamp(options.MinHeight,1,8192);
    const int width=std::clamp(options.Width,minWidth,8192);
    const int height=std::clamp(options.Height,minHeight,8192);
    Host host;
    host.Caption.Resizable=options.Resizable;host.Caption.MinWidth=minWidth;host.Caption.MinHeight=minHeight;
    if (!nativeTitlebar && !std::getenv("SDL_VIDEODRIVER") && std::getenv("DISPLAY") && std::getenv("WAYLAND_DISPLAY"))
        SDL_SetHint(SDL_HINT_VIDEODRIVER, "x11");
#ifdef SDL_HINT_IME_SHOW_UI
    SDL_SetHint(SDL_HINT_IME_SHOW_UI, "1");
#endif
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER | SDL_INIT_GAMECONTROLLER) != 0)
    {
        std::fprintf(stderr, "SDL initialization failed: %s\n", SDL_GetError());
        return 1;
    }
    host.SDL = true;
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 2);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    SDL_GL_SetAttribute(SDL_GL_RED_SIZE, 8);
    SDL_GL_SetAttribute(SDL_GL_GREEN_SIZE, 8);
    SDL_GL_SetAttribute(SDL_GL_BLUE_SIZE, 8);
    SDL_GL_SetAttribute(SDL_GL_ALPHA_SIZE, 8);

    Uint32 flags = SDL_WINDOW_OPENGL | SDL_WINDOW_ALLOW_HIGHDPI | SDL_WINDOW_HIDDEN;
    if(options.Resizable) flags |= SDL_WINDOW_RESIZABLE;
    if (!nativeTitlebar) flags |= SDL_WINDOW_BORDERLESS;
    host.Window = SDL_CreateWindow(options.Title.c_str(), SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, width, height, flags);
    if (!host.Window || !(host.GL = SDL_GL_CreateContext(host.Window)) || SDL_GL_MakeCurrent(host.Window, host.GL) != 0)
    {
        std::fprintf(stderr, "Cannot create OpenGL 3.2 window: %s\n", SDL_GetError());
        return 1;
    }
    const bool vsync = SDL_GL_SetSwapInterval(1) == 0;
    if (!vsync) SDL_GL_SetSwapInterval(0);

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    host.ImGuiContext = true;
    auto& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    io.IniFilename = nullptr;
    // Common distro fonts, with a bundled fallback from Dear ImGui.
    const char* fonts[] = {
        "/usr/share/fonts/truetype/ubuntu/Ubuntu-R.ttf",
        "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf"
    };
    bool loaded = false;
    for (const char* font : fonts)
    {
        if (std::FILE* file = std::fopen(font, "rb"))
        {
            std::fclose(file);
            loaded = io.Fonts->AddFontFromFileTTF(font, 15.0f) != nullptr;
            if (loaded) break;
        }
    }
    if (!loaded) io.Fonts->AddFontDefaultVector();
    if (!ImGui_ImplSDL2_InitForOpenGL(host.Window, host.GL))
    {
        std::fprintf(stderr, "ImGui SDL2 initialization failed.\n");
        return 1;
    }
    host.Platform = true;
    if (!ImGui_ImplOpenGL3_Init("#version 150"))
    {
        std::fprintf(stderr, "ImGui OpenGL initialization failed.\n");
        return 1;
    }
    host.Renderer = true;

    UpdateScale(host.Window, app, host.Caption);
    SDL_SetWindowSize(host.Window, static_cast<int>(width * app.Theme.Scale),
                      static_cast<int>(height * app.Theme.Scale));
    Nova::ApplyTheme(app.Theme);
    app.RequestThemeApply = false;
    // Some video drivers (including headless/offscreen) do not support hit
    // testing. Fall back to native chrome rather than an immovable window.
    if (!nativeTitlebar && SDL_SetWindowHitTest(host.Window, HitTest, &host.Caption) != 0)
    {
        std::fprintf(stderr, "Native hit-test unavailable (%s); using system decorations.\n", SDL_GetError());
        SDL_SetWindowBordered(host.Window, SDL_TRUE);
        nativeTitlebar = true;
        app.CustomTitleBar=false;
    }
    Nova::RoundedWindow roundedWindow;
    if (!nativeTitlebar) roundedWindow.Update(host.Window, static_cast<int>(app.Theme.Rounding * app.Theme.Scale));
    Nova::PresentationAnimation presentation;
    presentation.Start(app.Theme);
    SDL_ShowWindow(host.Window);
    const Uint32 windowId = SDL_GetWindowID(host.Window);
    SDL_EventState(SDL_DROPFILE,SDL_ENABLE);
    bool closingRequested = false;
    while (true)
    {
        const Uint32 frameStart = SDL_GetTicks();
        SDL_Event event;
        bool input = false;
        while (SDL_PollEvent(&event))
        {
            ImGui_ImplSDL2_ProcessEvent(&event);
            if(event.type==SDL_DROPFILE)
            {
                if(event.drop.windowID==windowId && event.drop.file)
                {
                    int x=0,y=0;
                    SDL_GetMouseState(&x,&y);
                    app.Drops.Push(event.drop.file,{float(x),float(y)});
                    input=true;
                }
                SDL_free(event.drop.file);
            }
            else if(event.type==SDL_DROPTEXT) SDL_free(event.drop.file);
            if (event.type == SDL_QUIT) closingRequested = true;
            if (event.type == SDL_WINDOWEVENT && event.window.windowID == windowId)
            {
                if (event.window.event == SDL_WINDOWEVENT_CLOSE) closingRequested = true;
                if (event.window.event == SDL_WINDOWEVENT_MOVED || event.window.event == SDL_WINDOWEVENT_DISPLAY_CHANGED)
                {
                    const float before=app.Theme.Scale;
                    UpdateScale(host.Window, app, host.Caption);
                    if(!options.Resizable&&app.Theme.Scale!=before)
                        SDL_SetWindowSize(host.Window,static_cast<int>(width*app.Theme.Scale),static_cast<int>(height*app.Theme.Scale));
                }
            }
            input |= IsInput(event);
            // A compositor may consume native hit-test events entirely. If it
            // delivers a double-click to us, honor the current maximize setting.
            if (!nativeTitlebar && host.Caption.Ready && event.type == SDL_MOUSEBUTTONDOWN &&
                event.button.windowID == windowId && event.button.button == SDL_BUTTON_LEFT &&
                event.button.clicks == 2 && app.Resizable && app.Title.ShowMaximize &&
                host.Caption.Bar.ContainsDragPoint(ImVec2(static_cast<float>(event.button.x), static_cast<float>(event.button.y))))
                ToggleMaximize(host.Window);
        }
        const bool minimized = (SDL_GetWindowFlags(host.Window) & SDL_WINDOW_MINIMIZED) != 0;
        if (closingRequested)
        {
            closingRequested = false;
            if (!presentation.IsClosing() && (minimized || !presentation.BeginClose(app.Theme))) break;
        }
        if (presentation.IsClosing() && (!presentation.IsRunning() || minimized)) break;
        if (!presentation.IsClosing() && (input || !Nova::AnimationsEnabled(app.Theme))) presentation.Finish();
        if (minimized)
        {
            host.Caption.Ready = false;
            SDL_Delay(25);
            continue;
        }
        if (app.RequestThemeApply)
        {
            Nova::ApplyTheme(app.Theme);
            app.RequestThemeApply = false;
        }

        if (!nativeTitlebar)
            roundedWindow.Update(host.Window, (SDL_GetWindowFlags(host.Window) & (SDL_WINDOW_MAXIMIZED | SDL_WINDOW_FULLSCREEN)) ? 0 : static_cast<int>(app.Theme.Rounding * app.Theme.Scale));
        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplSDL2_NewFrame();
        if (io.DisplaySize.x <= 0 || io.DisplaySize.y <= 0)
        {
            if (presentation.IsClosing()) break;
            SDL_Delay(25);
            continue;
        }
        ImGui::NewFrame();
        host.Caption.Bar=Nova::AppDetail::DrawFrame(app,io.DisplaySize,
            (SDL_GetWindowFlags(host.Window) & SDL_WINDOW_MAXIMIZED) != 0,draw,drawWindows);
        app.Drops.Clear();
        if(app.RequestClose){closingRequested=true;app.RequestClose=false;}
        host.Caption.ClientSize = io.DisplaySize;
        if (app.RequestStartupReplay)
        {
            app.RequestStartupReplay = false;
            if (!presentation.IsClosing()) presentation.Start(app.Theme);
        }
        if (!Nova::AnimationsEnabled(app.Theme)) presentation.Finish();
        const auto motion = presentation.Tick(io.DeltaTime);
        host.Caption.Ready = motion.Finished && !presentation.IsClosing();
        ImGui::Render();
        Nova::ApplyPresentation(ImGui::GetDrawData(), motion);

        int w = 0, h = 0;
        SDL_GL_GetDrawableSize(host.Window, &w, &h);
        if (w > 0 && h > 0)
        {
            glViewport(0, 0, w, h);
            glClearColor(app.Theme.Window.x, app.Theme.Window.y, app.Theme.Window.z, 1.0f);
            glClear(GL_COLOR_BUFFER_BIT);
            ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
            SDL_GL_SwapWindow(host.Window);
        }
        if (!presentation.IsClosing())
        {
            switch (host.Caption.Bar.Action)
            {
            case Nova::WindowAction::Minimize: SDL_MinimizeWindow(host.Window); break;
            case Nova::WindowAction::MaximizeRestore: ToggleMaximize(host.Window); break;
            case Nova::WindowAction::Close: closingRequested = true; break;
            default: break;
            }
        }
        if (!vsync)
        {
            const Uint32 elapsed = SDL_GetTicks() - frameStart;
            if (elapsed < 16) SDL_Delay(16 - elapsed);
        }
    }
    return 0;
}
