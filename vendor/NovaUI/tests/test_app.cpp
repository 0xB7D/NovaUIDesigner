#include <nova/app.hpp>
#include "../platform/app_internal.hpp"
#include <imgui_internal.h>
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cstring>
#include <iostream>

int main()
{
    Nova::AppOptions options;
    options.Title="Starter test";
    options.Width=560;
    options.Height=340;
    options.Resizable=false;
    options.Theme=Nova::SlateTheme();
    Nova::AppContext app(options);
    assert(!app.Resizable&&!app.Title.ShowMaximize&&std::strcmp(app.Title.Title,"Starter test")==0);

    ImGui::CreateContext();
    auto& io=ImGui::GetIO();
    io.DisplaySize={560,340};
    io.IniFilename=nullptr;
    unsigned char* pixels=nullptr; int w=0,h=0;
    io.Fonts->GetTexDataAsRGBA32(&pixels,&w,&h);
    app.Theme.Animations.Enabled=false;
    Nova::ApplyTheme(app.Theme);
    int bodyFrames=0, outerFrames=0, clicks=0;
    ImVec2 buttonPos{};
    auto draw=[&](Nova::AppContext& context)
    {
        ++bodyFrames;
        assert(&context==&app&&app.ContentSize.x>0&&app.ContentSize.y>0);
        auto* current=ImGui::GetCurrentWindow();
        assert(std::strstr(current->Name,"##content")&&current->ParentWindow);
        Nova::ButtonOptions button;button.Size={140,36};
        if(Nova::Button("Click",button,app.Theme))++clicks;
        auto a=ImGui::GetItemRectMin(), b=ImGui::GetItemRectMax();
        buttonPos={(a.x+b.x)*.5f,(a.y+b.y)*.5f};
    };
    auto outer=[&](Nova::AppContext& context)
    {
        ++outerFrames;
        assert(&context==&app);
        ImGui::SetNextWindowPos({350,100});
        ImGui::SetNextWindowSize({150,80});
        ImGui::Begin("Separate designed window");ImGui::TextUnformatted("Extra window");ImGui::End();
    };
    auto frame=[&](float x=-100,float y=-100,int down=-1)
    {
        io.DeltaTime=1.f/60;io.AddMousePosEvent(x,y);
        if(down>=0)io.AddMouseButtonEvent(0,down!=0);
        ImGui::NewFrame();
        auto caption=Nova::AppDetail::DrawFrame(app,io.DisplaySize,false,draw,outer);
        ImGui::Render();
        assert(caption.VisibleControls==2);
        return caption;
    };
    frame();frame();auto caption=frame();
    assert(bodyFrames==3&&outerFrames==3&&ImGui::FindWindowByName("Separate designed window"));
    frame(buttonPos.x,buttonPos.y);frame(buttonPos.x,buttonPos.y,1);frame(buttonPos.x,buttonPos.y,0);
    assert(clicks==1);
    float x=caption.Max.x-app.Title.Padding-(app.Title.ButtonDiameter+app.Title.ButtonSpacing)*.5f;
    float y=(caption.Min.y+caption.Max.y)*.5f;
    frame(x,y);frame(x,y,1);auto closed=frame(x,y,0);
    assert(closed.Action==Nova::WindowAction::Close);
    app.Close();assert(app.RequestClose);
    app.ReplayStartup();assert(app.RequestStartupReplay);
    app.Theme.Scale=1.5f;app.SetTheme(Nova::EmberTheme());
    assert(app.RequestThemeApply&&app.Theme.Scale==1.5f&&app.Theme.Visual==Nova::VisualStyle::Ember);
    // Native-decorated host draws content without a duplicate custom title.
    app.CustomTitleBar=false;app.Theme.Scale=1;
    Nova::ApplyTheme(app.Theme);
    io.AddMousePosEvent(-100,-100);ImGui::NewFrame();
    auto native=Nova::AppDetail::DrawFrame(app,io.DisplaySize,true,draw,outer);ImGui::Render();
    assert(native.VisibleControls==0&&native.Action==Nova::WindowAction::None);
    ImGui::DestroyContext();
    std::cout<<"PASS: application options, content callback, independent extra windows, button input, caption actions, theme and close requests, native title-bar fallback\n";
}
