#include <nova/app.hpp>
#include "../vendor/NovaUI/platform/app_internal.hpp"
#include <imgui_internal.h>
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <iostream>

// Replace only the OS event loop with a headless ImGui frame. Both generated
// main.cpp files are compiled and executed against the actual NovaUI App API.
int Nova::RunApplication(const AppOptions& options,const AppDraw& draw,const AppDraw& drawWindows)
{
#ifdef TEST_PROJECT_MAIN
    assert(options.Title=="Login - Project"&&options.Width>=960&&options.Height>=640&&options.Resizable);
    assert(!draw&&drawWindows);
#else
    assert(options.Title=="Window Controls"&&options.Width==400&&options.Height==228);
    assert(options.CustomTitleBar&&!options.Resizable&&options.ContentPadding==0);
    assert(options.TitleBar.CenterTitle&&options.TitleBar.ShowIcon&&options.TitleBar.Height==48);
    assert(draw&&!drawWindows);
#endif
    ImGui::CreateContext();
    auto& io=ImGui::GetIO();io.IniFilename=nullptr;io.DisplaySize={float(options.Width),float(options.Height)};
    unsigned char* pixels=nullptr;int w=0,h=0;io.Fonts->GetTexDataAsRGBA32(&pixels,&w,&h);
    AppContext app(options);app.Theme.Animations.Enabled=false;ApplyTheme(app.Theme);
    for(int i=0;i<3;i++)
    {
        io.DeltaTime=1.f/60;ImGui::NewFrame();
        AppDetail::DrawFrame(app,io.DisplaySize,false,draw,drawWindows);ImGui::Render();
    }
#ifdef TEST_PROJECT_MAIN
    assert(ImGui::FindWindowByName("Login###NovaProjectWindow_1"));
    assert(!ImGui::FindWindowByName("Settings###NovaProjectWindow_2"));
#else
    auto* host=ImGui::FindWindowByName("##NovaApplicationHost");
    assert(host&&host->Size.x==400&&host->Size.y==228&&app.ContentSize.x==400&&app.ContentSize.y>=178);
#endif
    ImGui::DestroyContext();
    std::cout<<"PASS: generated main.cpp compiled, linked and ran the real NovaUI application frame with exported options\n";
    return 0;
}
