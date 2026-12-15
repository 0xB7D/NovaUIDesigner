#include <SDL.h>
#include "imgui_impl_sdl2.h"
#include "imgui_impl_opengl3.h"
#include "imgui_impl_opengl3_loader.h"
#include "designer.hpp"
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
        bool Ready = false;
    };

    SDL_HitTestResult SDLCALL HitTest(SDL_Window* window, const SDL_Point* p, void* data)
    {
        const auto& state = *static_cast<CaptionState*>(data);
        int w = 0, h = 0;
        SDL_GetWindowSize(window, &w, &h);
        if (!(SDL_GetWindowFlags(window) & (SDL_WINDOW_MAXIMIZED | SDL_WINDOW_FULLSCREEN)))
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

    void UpdateScale(SDL_Window* window, Showcase& showcase, CaptionState& caption)
    {
        const float scale = WindowScale(window);
        if (showcase.Theme.Scale != scale)
        {
            showcase.Theme.Scale = scale;
            showcase.RequestThemeApply = true;
        }
        if (caption.Scale != scale)
        {
            caption.Scale = scale;
            SDL_SetWindowMinimumSize(window, static_cast<int>(1050 * scale), static_cast<int>(650 * scale));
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

    bool SmokeRenderIsVisible(int w, int h)
    {
        if (w <= 0 || h <= 0) return false;
        std::vector<unsigned char> pixels(static_cast<size_t>(w) * h * 4);
        glReadPixels(0, 0, w, h, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());
        if (glGetError() != 0) return false;
        // A uniform clear color is not a rendered showcase.
        for (size_t i = 4; i < pixels.size(); i += 4)
            if (std::memcmp(pixels.data(), pixels.data() + i, 3) != 0)
                return true;
        return false;
    }

    void ToggleMaximize(SDL_Window* window)
    {
        if (SDL_GetWindowFlags(window) & SDL_WINDOW_MAXIMIZED) SDL_RestoreWindow(window);
        else SDL_MaximizeWindow(window);
    }
}

int main(int argc, char** argv)
{
    bool smoke = false, noAnimations = false, nativeTitlebar = false, squareCorners = false;
    for (int i = 1; i < argc; ++i)
    {
        if (std::strcmp(argv[i], "--smoke-test") == 0) smoke = true;
        else if (std::strcmp(argv[i], "--no-animations") == 0) noAnimations = true;
        else if (std::strcmp(argv[i], "--square-corners") == 0) squareCorners = true;
        else if (std::strcmp(argv[i], "--native-titlebar") == 0) nativeTitlebar = true;
        else if (std::strcmp(argv[i], "--help") == 0)
        {
            std::puts("NovaUIDesigner [--no-animations] [--native-titlebar] [--square-corners] [--smoke-test]");
            return 0;
        }
        else
        {
            std::fprintf(stderr, "Unknown option: %s\n", argv[i]);
            return 1;
        }
    }

    Host host;
    if (!squareCorners && !nativeTitlebar && !std::getenv("SDL_VIDEODRIVER") && std::getenv("DISPLAY") && std::getenv("WAYLAND_DISPLAY"))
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

    Uint32 flags = SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI | SDL_WINDOW_HIDDEN;
    if (!nativeTitlebar) flags |= SDL_WINDOW_BORDERLESS;
    host.Window = SDL_CreateWindow("NovaUI Designer", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 1280, 800, flags);
    if (!host.Window || !(host.GL = SDL_GL_CreateContext(host.Window)) || SDL_GL_MakeCurrent(host.Window, host.GL) != 0)
    {
        std::fprintf(stderr, "Cannot create OpenGL 3.2 window: %s\n", SDL_GetError());
        return 1;
    }
    const bool vsync = !smoke && SDL_GL_SetSwapInterval(1) == 0;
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

    Showcase showcase;
    showcase.LoadEditorPreferences(Designer::EditorPreferencesPath());
    showcase.InitializeImagePreview();
    UpdateScale(host.Window, showcase, host.Caption);
    SDL_SetWindowSize(host.Window, static_cast<int>(1280 * showcase.Theme.Scale),
                      static_cast<int>(800 * showcase.Theme.Scale));
    if (noAnimations || smoke)
    {
        showcase.Theme.Animations.Enabled = false;
        showcase.Smooth = false;
    }
    Nova::ApplyTheme(showcase.Theme);
    showcase.RequestThemeApply = false;
    // Some video drivers (including headless/offscreen) do not support hit
    // testing. Fall back to native chrome rather than an immovable window.
    if (!nativeTitlebar && SDL_SetWindowHitTest(host.Window, HitTest, &host.Caption) != 0)
    {
        std::fprintf(stderr, "Native hit-test unavailable (%s); using system decorations.\n", SDL_GetError());
        SDL_SetWindowBordered(host.Window, SDL_TRUE);
        nativeTitlebar = true;
    }
    Nova::RoundedWindow roundedWindow;
    if (!nativeTitlebar && !squareCorners) roundedWindow.Update(host.Window, static_cast<int>(showcase.Theme.Rounding * showcase.Theme.Scale));
    Nova::PresentationAnimation presentation;
    presentation.Start(showcase.Theme);
    if (!smoke) SDL_ShowWindow(host.Window);
    const Uint32 windowId = SDL_GetWindowID(host.Window);
    SDL_EventState(SDL_DROPFILE,SDL_ENABLE);
    bool closingRequested = false;
    int frames = 0;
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
                    showcase.Drops.Push(event.drop.file,{float(x),float(y)});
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
                    UpdateScale(host.Window, showcase, host.Caption);
            }
            input |= IsInput(event);
            // A compositor may consume native hit-test events entirely. If it
            // delivers a double-click to us, honor the current maximize setting.
            if (!nativeTitlebar && host.Caption.Ready && event.type == SDL_MOUSEBUTTONDOWN &&
                event.button.windowID == windowId && event.button.button == SDL_BUTTON_LEFT &&
                event.button.clicks == 2 && showcase.Title.ShowMaximize &&
                host.Caption.Bar.ContainsDragPoint(ImVec2(static_cast<float>(event.button.x), static_cast<float>(event.button.y))))
                ToggleMaximize(host.Window);
        }
        const bool minimized = (SDL_GetWindowFlags(host.Window) & SDL_WINDOW_MINIMIZED) != 0;
        if (closingRequested)
        {
            closingRequested = false;
            if (!presentation.IsClosing() && (minimized || !presentation.BeginClose(showcase.Theme))) break;
        }
        if (presentation.IsClosing() && (!presentation.IsRunning() || minimized)) break;
        if (!presentation.IsClosing() && (input || !Nova::AnimationsEnabled(showcase.Theme))) presentation.Finish();
        if (minimized)
        {
            host.Caption.Ready = false;
            SDL_Delay(25);
            continue;
        }
        if (showcase.RequestThemeApply)
        {
            Nova::ApplyTheme(showcase.Theme);
            showcase.RequestThemeApply = false;
        }

        if (!nativeTitlebar && !squareCorners)
            roundedWindow.Update(host.Window, (SDL_GetWindowFlags(host.Window) & (SDL_WINDOW_MAXIMIZED | SDL_WINDOW_FULLSCREEN)) ? 0 : static_cast<int>(showcase.Theme.Rounding * showcase.Theme.Scale));
        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplSDL2_NewFrame();
        if (io.DisplaySize.x <= 0 || io.DisplaySize.y <= 0)
        {
            if (smoke) return 1;
            if (presentation.IsClosing()) break;
            SDL_Delay(25);
            continue;
        }
        ImGui::NewFrame();
        if (smoke)
        {
            showcase.Selected = (frames / 2) % Showcase::PageCount;
            showcase.Orientation = frames < Showcase::PageCount * 2 ? Nova::TabOrientation::Horizontal : Nova::TabOrientation::Vertical;
        }
        host.Caption.Bar = showcase.Draw(io.DisplaySize, (SDL_GetWindowFlags(host.Window) & SDL_WINDOW_MAXIMIZED) != 0);
        host.Caption.ClientSize = io.DisplaySize;
        if (showcase.RequestStartupReplay)
        {
            showcase.RequestStartupReplay = false;
            if (!presentation.IsClosing()) presentation.Start(showcase.Theme);
        }
        if (!Nova::AnimationsEnabled(showcase.Theme)) presentation.Finish();
        const auto motion = presentation.Tick(io.DeltaTime);
        host.Caption.Ready = motion.Finished && !presentation.IsClosing();
        if (smoke && frames == 0)
        {
            const auto& bar = host.Caption.Bar;
            const SDL_Point drag{static_cast<int>((bar.DragMin.x + bar.DragMax.x) / 2),
                                 static_cast<int>((bar.DragMin.y + bar.DragMax.y) / 2)};
            const SDL_Point control{static_cast<int>((bar.DragMax.x + bar.Max.x) / 2), drag.y};
            const SDL_Point corner{1, 1};
            if (HitTest(host.Window, &drag, &host.Caption) != SDL_HITTEST_DRAGGABLE ||
                HitTest(host.Window, &control, &host.Caption) != SDL_HITTEST_NORMAL ||
                HitTest(host.Window, &corner, &host.Caption) != SDL_HITTEST_RESIZE_TOPLEFT)
            {
                std::fprintf(stderr, "Smoke test: caption hit-test routing failed.\n");
                return 1;
            }
        }
        ImGui::Render();
        Nova::ApplyPresentation(ImGui::GetDrawData(), motion);

        int w = 0, h = 0;
        SDL_GL_GetDrawableSize(host.Window, &w, &h);
        if (w > 0 && h > 0)
        {
            glViewport(0, 0, w, h);
            glClearColor(showcase.Theme.Window.x, showcase.Theme.Window.y, showcase.Theme.Window.z, 1.0f);
            glClear(GL_COLOR_BUFFER_BIT);
            ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
            if (smoke && !SmokeRenderIsVisible(w, h))
            {
                std::fprintf(stderr, "Smoke test: empty or invalid rendered frame %d.\n", frames + 1);
                return 1;
            }
            SDL_GL_SwapWindow(host.Window);
        }
        else if (smoke)
        {
            std::fprintf(stderr, "Smoke test: missing drawable.\n");
            return 1;
        }
        if (smoke && ++frames == Showcase::PageCount * 4)
        {
            std::printf("Smoke test passed: %d OpenGL frames, all pages in both orientations; caption hit-test routing.\n", frames);
            break;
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
        if (!vsync && !smoke)
        {
            const Uint32 elapsed = SDL_GetTicks() - frameStart;
            if (elapsed < 16) SDL_Delay(16 - elapsed);
        }
    }
    return 0;
}
