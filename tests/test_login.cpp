#ifdef TEST_BLANK_LABELS
#include "generated_blank_login.hpp"
#else
#include "generated_login.hpp"
#endif
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cstring>
#include <iostream>
int main()
{
    auto options=MakeDesignedAppOptions();
    assert(options.Width==368&&options.Height==112&&options.MinHeight==112&&options.Resizable&&!options.CustomTitleBar&&options.ContentPadding==0);
    ImGui::CreateContext();
    auto& io=ImGui::GetIO();io.DisplaySize={900,600};io.IniFilename=nullptr;
    unsigned char* pixels=nullptr; int w=0,h=0;io.Fonts->GetTexDataAsRGBA32(&pixels,&w,&h);
    auto theme=MakeDesignedTheme();theme.Animations.Enabled=false;Nova::ApplyTheme(theme);
    DesignedUIState state; ImVec2 origin{};
    auto frame=[&](float x,float y,int button=-1,const char* text=nullptr)
    {
        io.DeltaTime=1.f/60;io.AddMousePosEvent(x,y);
        if(button!=-1)io.AddMouseButtonEvent(0,button!=0);if(text)io.AddInputCharactersUTF8(text);
        ImGui::NewFrame();
        ImGui::SetNextWindowPos({40,40});ImGui::SetNextWindowSize({450,220});
        ImGui::Begin("Login test",nullptr,ImGuiWindowFlags_NoDecoration);
        origin=ImGui::GetCursorScreenPos();
        DrawDesignedUI(state,theme);ImGui::End();ImGui::Render();
    };
    frame(-100,-100);frame(-100,-100);
    float tx=origin.x+32,ty=origin.y+31;
    frame(tx,ty);frame(tx,ty,1);frame(tx,ty,0);frame(tx,ty,-1,"Example");
    assert(std::strcmp(state.widget_11.input,"Example")==0);
    float bx=origin.x+60,by=origin.y+79;
    frame(bx,by);frame(bx,by,1);frame(bx,by,0);
    assert(state.widget_9.clicked&&!state.widget_10.clicked);
    frame(bx,by);assert(!state.widget_9.clicked);
    float rx=origin.x+240;
    frame(rx,by);frame(rx,by,1);frame(rx,by,0);
    assert(state.widget_10.clicked&&!state.widget_9.clicked);
    ImGui::DestroyContext();std::cout<<"PASS: exported login input and button click state\n";
}
