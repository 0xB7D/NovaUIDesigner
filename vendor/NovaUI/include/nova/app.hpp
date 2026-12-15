#pragma once
#include <nova/nova.hpp>
#include <functional>
#include <string>

namespace Nova
{
    // All sizes are logical pixels; the host handles display scaling.
    struct AppOptions
    {
        std::string Title = "My Nova App";
        int Width = 640, Height = 420;
        int MinWidth = 240, MinHeight = 160;
        bool Resizable = true;
        bool CustomTitleBar = true;
        float ContentPadding = 16.0f;
        Nova::Theme Theme = Nova::SlateTheme();
        Nova::TitleBarConfig TitleBar = [] {
            Nova::TitleBarConfig config;
            config.CenterTitle = true;
            config.ShowIcon = true;
            config.ShowSymbols = true;
            config.Height = 44;
            return config;
        }();
    };

    // Valid throughout a RunApplication call. The native host owns its lifetime.
    struct AppContext
    {
        explicit AppContext(const AppOptions& options);
        AppContext(const AppContext&) = delete;
        AppContext& operator=(const AppContext&) = delete;
        Nova::Theme Theme;
        Nova::TitleBarConfig Title;
        Nova::FileDropQueue Drops;
        ImVec2 ContentSize{}; // available logical content size during Draw callback
        bool CustomTitleBar = true;
        float ContentPadding = 16.0f;
        bool Resizable = true;
        bool RequestThemeApply = false, RequestStartupReplay = false, RequestClose = false;
        void SetTheme(Nova::Theme theme);
        void Close() { RequestClose = true; }
        void ReplayStartup() { RequestStartupReplay = true; }
    private:
        std::string TitleStorage;
    };

    using AppDraw = std::function<void(AppContext&)>;

    // Creates the native window, initializes ImGui, handles input/rendering and
    // calls draw inside the content region every frame. drawWindows is optional
    // and runs outside the host window (e.g. NovaUI Designer multi-window export).
    // Call once on the main thread. Return value is the process exit code.
    int RunApplication(const AppOptions& options, const AppDraw& draw,
                       const AppDraw& drawWindows = {});
}
