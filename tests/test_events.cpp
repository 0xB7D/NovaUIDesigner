#include "generated_events.hpp"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cstring>
#include <iostream>

int main()
{
    ImGui::CreateContext();
    auto& io=ImGui::GetIO();io.DisplaySize={1000,700};io.IniFilename=nullptr;
    unsigned char* pixels=nullptr; int w=0,h=0;io.Fonts->GetTexDataAsRGBA32(&pixels,&w,&h);
    auto theme=MakeDesignedTheme();theme.Animations.Enabled=false;Nova::ApplyTheme(theme);
    DesignedUIState ui;
    int changes=0,submits=0,logins=0,checks=0,tabs=0,pageClicks=0,disabledClicks=0;
    ui.events.OnNameChanged=[&]{++changes;};
    ui.events.OnSubmitted=[&]{++submits;assert(std::strcmp(ui.username.input,"Example")==0);};
    ui.events.OnLoginClicked=[&]{++logins;assert(std::strcmp(ui.username.input,"Example")==0);};
    ui.events.OnRememberChanged=[&]{++checks;};
    ui.events.OnTabChanged=[&]{++tabs;};
    ui.events.OnPageButton=[&,count=0]() mutable {pageClicks=++count;};
    ui.events.OnDisabled=[&]{++disabledClicks;};
    ImVec2 origin{};
    auto frame=[&](float x=-100,float y=-100,int button=-1,const char* text=nullptr)
    {
        io.DeltaTime=1.f/60;io.AddMousePosEvent(x,y);
        if(button!=-1)io.AddMouseButtonEvent(0,button!=0);if(text)io.AddInputCharactersUTF8(text);
        ImGui::NewFrame();
        ImGui::SetNextWindowPos({40,40});ImGui::SetNextWindowSize({700,500});
        ImGui::Begin("Events test",nullptr,ImGuiWindowFlags_NoDecoration);
        origin=ImGui::GetCursorScreenPos();
        DrawDesignedUI(ui,theme);ImGui::End();ImGui::Render();
    };
    auto click=[&](float x,float y){frame(x,y);frame(x,y,1);frame(x,y,0);frame(x,y);};
    frame();frame();assert(changes==0&&tabs==0&&logins==0);
    float tx=origin.x+32,ty=origin.y+31;
    click(tx,ty);frame(tx,ty,-1,"Example");assert(changes==1&&std::strcmp(ui.username.input,"Example")==0);
    io.AddKeyEvent(ImGuiKey_Enter,true);frame(tx,ty);io.AddKeyEvent(ImGuiKey_Enter,false);frame(tx,ty);
    assert(submits==1&&changes==1);
    click(origin.x+50,origin.y+80);assert(logins==1);
    click(origin.x+320,origin.y+80);assert(disabledClicks==0);
    click(origin.x+25,origin.y+122);assert(checks==1&&ui.remember.checked);
    click(origin.x+16+36,origin.y+162+52+28);assert(pageClicks==1);
    click(origin.x+16+350,origin.y+162+20);assert(tabs==1&&ui.tabs.index==1);
    click(origin.x+16+36,origin.y+162+52+28);assert(pageClicks==2);
    frame();frame();assert(changes==1&&submits==1&&logins==1&&checks==1&&tabs==1&&pageClicks==2);
    ui.remember.checked=false;frame();assert(checks==1);
    // Callback assignment is optional. State remains available for binding.
    ui.events.OnLoginClicked={};click(origin.x+50,origin.y+80);assert(logins==1);
    ImGui::DestroyContext();std::cout<<"PASS: named generated state, real click/change/submit/tab events, shared handlers, disabled and unbound callbacks\n";
}
