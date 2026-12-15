#include "generated_responsive.hpp"
#include <imgui_internal.h>
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cstring>
#include <iostream>

int main()
{
    ImGui::CreateContext();
    auto& io=ImGui::GetIO();io.DisplaySize={1400,1000};io.IniFilename=nullptr;
    unsigned char* pixels=nullptr; int w=0,h=0;io.Fonts->GetTexDataAsRGBA32(&pixels,&w,&h);
    auto theme=MakeDesignedTheme();theme.Animations.Enabled=false;Nova::ApplyTheme(theme);
    DesignedUIState state;ImVec2 origin{};ImGuiWindow* host=nullptr;int contentWidth=400,contentHeight=240;
    auto frame=[&](float x=-100,float y=-100,int button=-1)
    {
        io.DeltaTime=1.f/60;io.AddMousePosEvent(x,y);
        if(button!=-1)io.AddMouseButtonEvent(0,button!=0);
        ImGui::NewFrame();
        ImGui::SetNextWindowPos({40,40});ImGui::SetNextWindowSize({float(contentWidth)+2*ImGui::GetStyle().WindowPadding.x,float(contentHeight)+2*ImGui::GetStyle().WindowPadding.y});
        ImGui::Begin("Responsive host",nullptr,ImGuiWindowFlags_NoDecoration);
        origin=ImGui::GetCursorScreenPos();host=ImGui::GetCurrentWindow();
        DrawDesignedUI(state,theme);ImGui::End();ImGui::Render();
    };
    auto child=[&](ImGuiWindow* parent,int id)->ImGuiWindow*
    {
        // Widget IDs are scoped by the owning window and widget ID.
        for(auto* window:GImGui->Windows)if(window->ParentWindow==parent&&window->ChildId==ImHashStr("widget",0,ImHashData(&id,sizeof(id),parent==host?ImHashStr("DesignedUI",0,parent->ID):parent->ID)))return window;
        return nullptr;
    };
    frame();frame();frame();
    auto* input=child(host,1);auto* tabs=child(host,2);
    assert(input&&tabs&&input->Size.x==376&&tabs->Size.y==174);
    std::strcpy(state.widget_1.input,"Retained");
    contentWidth=800;contentHeight=480;frame();frame();frame();
    input=child(host,1);tabs=child(host,2);
    assert(input&&tabs&&input->Size.x==776&&tabs->Size.y==414);
    ImGuiWindow* page=nullptr;
    for(auto* window:GImGui->Windows)if(window->ParentWindow==tabs&&std::strstr(window->Name,"/page_"))page=window;
    assert(page);
    auto* left=child(page,3);auto* right=child(page,4);
    assert(left&&right&&left->Size.x==376&&right->Size.x==376&&left->Size.y==346);
    assert(!std::strcmp(state.widget_1.input,"Retained"));
    float x=right->Pos.x+20,y=right->Pos.y+15;
    frame(x,y);frame(x,y,1);frame(x,y,0);
    assert(state.widget_4.clicked&&!state.widget_3.clicked);
    ImGui::DestroyContext();
    std::cout<<"PASS: exported responsive layout follows host resize, nested widget geometry, retained input and clicks\n";
}
