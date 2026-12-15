#include "generated_chrome.hpp"
#include <imgui_internal.h>
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <iostream>

int main()
{
    ImGui::CreateContext();
    auto& io=ImGui::GetIO();io.DisplaySize={1000,700};io.IniFilename=nullptr;
    unsigned char* pixels=nullptr; int w=0,h=0;io.Fonts->GetTexDataAsRGBA32(&pixels,&w,&h);
    auto theme=MakeDesignedTheme();theme.Animations.Enabled=false;Nova::ApplyTheme(theme);
    auto options=MakeDesignedAppOptions();
    assert(options.Title=="Window Controls"&&options.Width==400&&options.Height==228&&!options.Resizable&&options.CustomTitleBar&&options.ContentPadding==0);
    assert(options.TitleBar.CenterTitle&&options.TitleBar.ShowIcon&&options.TitleBar.Height==48&&!options.TitleBar.ShowMaximize);
    assert(options.Theme.Visual==MakeDesignedTheme().Visual);
    auto config=MakeDesignedTitleBarConfig();
    assert(config.CenterTitle&&config.ShowIcon&&config.ShowMinimize&&config.ShowClose&&!config.ShowMaximize);
    assert(config.Height==48&&config.ButtonDiameter==16&&config.ButtonSpacing==10);
    DesignedUIState ui;
    auto frame=[&](float x=-100,float y=-100,int button=-1)
    {
        io.DeltaTime=1.f/60;io.AddMousePosEvent(x,y);
        if(button!=-1)io.AddMouseButtonEvent(0,button!=0);
        ImGui::NewFrame();ImGui::SetNextWindowPos({40,40},ImGuiCond_Always);
        DrawDesignedWindow(ui,theme);ImGui::Render();
    };
    frame();frame();frame();
    auto* window=ImGui::FindWindowByName("Window Controls");
    assert(window&&(window->Flags&ImGuiWindowFlags_NoTitleBar)&&(window->Flags&ImGuiWindowFlags_NoResize)&&window->Size.x==400&&window->Size.y==228);
    ImGui::SetWindowSize(window,{600,350},ImGuiCond_Always);frame();
    assert(window->Size.x==400&&window->Size.y==228);
    float x=window->WorkRect.Max.x-12-13,y=window->Pos.y+24;
    frame(x,y);frame(x,y,1);frame(x,y,0);assert(ui.windowAction==Nova::WindowAction::Close);
    frame();assert(ui.windowAction==Nova::WindowAction::None);
    x-=26;frame(x,y);frame(x,y,1);frame(x,y,0);assert(ui.windowAction==Nova::WindowAction::Minimize);
    ImGui::DestroyContext();
    std::cout<<"PASS: generated fixed-size custom title bar, centered title configuration, hidden maximize, real Close and Minimize actions\n";
}
