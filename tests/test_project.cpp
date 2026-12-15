#include "generated_project.hpp"
#include <imgui_internal.h>
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cstring>
#include <iostream>

int main()
{
    using namespace NovaDesignedProject;
    auto options=MakeDesignedAppOptions();
    assert(options.Width>=960&&options.Height>=640&&options.Resizable&&options.Title=="Login - Project");
    auto loginOptions=Window_1::MakeDesignedAppOptions(),settingsOptions=Window_2::MakeDesignedAppOptions();
    assert(loginOptions.Width==420&&loginOptions.Height==228&&loginOptions.Resizable&&loginOptions.CustomTitleBar);
    assert(settingsOptions.Width==340&&settingsOptions.Height==180&&!settingsOptions.Resizable&&!settingsOptions.CustomTitleBar);
    ImGui::CreateContext();
    auto& io=ImGui::GetIO();io.DisplaySize={1280,800};io.IniFilename=nullptr;
    unsigned char* pixels=nullptr; int w=0,h=0;io.Fonts->GetTexDataAsRGBA32(&pixels,&w,&h);
    auto theme=Window_1::MakeDesignedTheme();theme.Animations.Enabled=false;Nova::ApplyTheme(theme);
    ProjectState state;
    assert(state.login.open&&!state.settings.open);
    int clicks=0;
    state.login.ui.events.OnOpenSettings=[&]{++clicks;state.settings.open=true;};
    auto frame=[&](float x=-100,float y=-100,int button=-1)
    {
        io.DeltaTime=1.f/60;io.AddMousePosEvent(x,y);
        if(button!=-1)io.AddMouseButtonEvent(0,button!=0);
        ImGui::NewFrame();DrawProject(state);ImGui::Render();
    };
    frame();frame();frame();
    auto* login=ImGui::FindWindowByName("Login###NovaProjectWindow_1");
    assert(login&&login->Active);
    assert(!ImGui::FindWindowByName("Settings###NovaProjectWindow_2"));
    ImGui::SetWindowPos(login,{50,80},ImGuiCond_Always);
    frame();frame();
    float x=login->Pos.x+60,y=login->Pos.y+48+37;
    frame(x,y);frame(x,y,1);frame(x,y,0);frame();
    assert(clicks==1&&state.settings.open);
    auto* settings=ImGui::FindWindowByName("Settings###NovaProjectWindow_2");
    assert(settings&&settings->Active&&settings!=login);
    assert(!(login->Flags&ImGuiWindowFlags_NoResize)&&(settings->Flags&ImGuiWindowFlags_NoResize));
    const auto fixed=settings->SizeFull;
    ImGui::SetWindowSize(settings,{500,300},ImGuiCond_Always);frame();
    assert(settings->SizeFull.x==fixed.x&&settings->SizeFull.y==fixed.y);
    ImGui::SetWindowPos(settings,{600,80},ImGuiCond_Always);
    frame();frame();
    float cx=settings->DC.CursorStartPos.x+29,cy=settings->DC.CursorStartPos.y+33;
    frame(cx,cy);frame(cx,cy,1);frame(cx,cy,0);assert(state.settings.ui.remember.checked);
    std::snprintf(state.login.ui.name.input,sizeof state.login.ui.name.input,"Retained");
    // Login closes independently of Settings. The application's state remains allocated.
    x=login->WorkRect.Max.x-12-13;y=login->Pos.y+24;
    frame(x,y);frame(x,y,1);frame(x,y,0);
    assert(!state.login.open&&state.settings.open&&state.login.ui.windowAction==Nova::WindowAction::Close);
    frame();assert(state.login.ui.windowAction==Nova::WindowAction::None);
    state.login.open=true;frame();frame();
    assert(std::strcmp(state.login.ui.name.input,"Retained")==0&&state.settings.ui.remember.checked);
    // Stable hidden suffixes produce independent ImGui identifiers.
    assert(login->ID!=settings->ID);
    ImGui::DestroyContext();
    std::cout<<"PASS: combined exported header, independent resize policies and window state, initially hidden settings, cross-window callback, close and reopen\n";
}
