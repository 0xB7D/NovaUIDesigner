#include "app_internal.hpp"
#include <algorithm>
#include <cmath>

namespace Nova
{
    AppContext::AppContext(const AppOptions& options)
        : Theme(options.Theme), Title(options.TitleBar), CustomTitleBar(options.CustomTitleBar),
          ContentPadding(std::isfinite(options.ContentPadding)?std::clamp(options.ContentPadding,0.f,128.f):16.f),
          Resizable(options.Resizable), TitleStorage(options.Title)
    {
        Title.Title = TitleStorage.c_str();
        Title.ShowMaximize = Title.ShowMaximize && Resizable;
    }

    void AppContext::SetTheme(Nova::Theme theme)
    {
        theme.Scale = Theme.Scale; // DPI belongs to the native host.
        Theme = theme;
        RequestThemeApply = true;
    }
}

namespace Nova::AppDetail
{
    TitleBarResult DrawFrame(AppContext& app, ImVec2 clientSize, bool maximized,
                             const AppDraw& draw, const AppDraw& drawWindows)
    {
        const auto scale = app.Theme.Scale;
        ImGui::SetNextWindowPos({0,0});
        ImGui::SetNextWindowSize(clientSize);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0,0));
        ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.f);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.f);
        ImGui::PushStyleColor(ImGuiCol_WindowBg, app.Theme.Window);
        TitleBarResult result;
        if (ImGui::Begin("##NovaApplicationHost", nullptr,
            ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove |
            ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoScrollbar |
            ImGuiWindowFlags_NoScrollWithMouse))
        {
            DrawAtmosphere(app.Theme);
            app.Title.Maximized = maximized;
            app.Title.ShowMaximize = app.Title.ShowMaximize && app.Resizable;
            if (app.CustomTitleBar)
            {
                ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, {ImGui::GetStyle().ItemSpacing.x,0.f});
                result = TitleBar("caption", app.Title, app.Theme);
                ImGui::PopStyleVar();
            }
            ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(app.ContentPadding*scale,app.ContentPadding*scale));
            if (ImGui::BeginChild("##content",{0,0},ImGuiChildFlags_AlwaysUseWindowPadding,
                                  ImGuiWindowFlags_NoBackground))
            {
                auto available=ImGui::GetContentRegionAvail();
                app.ContentSize = {std::max(0.f,available.x)/scale,std::max(0.f,available.y)/scale};
                if(draw)draw(app);
            }
            ImGui::EndChild();
            ImGui::PopStyleVar();
        }
        ImGui::End();
        ImGui::PopStyleColor();
        ImGui::PopStyleVar(3);
        if(drawWindows)drawWindows(app);
        return result;
    }
}
