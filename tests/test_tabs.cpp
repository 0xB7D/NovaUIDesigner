#include "generated_tabs.hpp"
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
    unsigned char* pixels=nullptr;int w=0,h=0;io.Fonts->GetTexDataAsRGBA32(&pixels,&w,&h);
    auto theme=MakeDesignedTheme();theme.Animations.Enabled=false;Nova::ApplyTheme(theme);
    DesignedUIState state;ImVec2 origin{};
    auto frame=[&](float x,float y,int button=-1,const char* text=nullptr)
    {
        io.DeltaTime=1.f/60;io.AddMousePosEvent(x,y);
        if(button!=-1)io.AddMouseButtonEvent(0,button!=0);if(text)io.AddInputCharactersUTF8(text);
        ImGui::NewFrame();
        ImGui::SetNextWindowPos({40,40});ImGui::SetNextWindowSize({750,550});
        ImGui::Begin("Tabbed export test",nullptr,ImGuiWindowFlags_NoDecoration);
        origin=ImGui::GetCursorScreenPos();DrawDesignedUI(state,theme);ImGui::End();ImGui::Render();
    };
    frame(-100,-100);frame(-100,-100);
    auto click=[&](float x,float y){frame(x,y);frame(x,y,1);frame(x,y,0);};
    float x=origin.x+16,y=origin.y+16,body=y+52;
    click(x+32,body+31);frame(x+32,body+31,-1,"Example");
    assert(std::strcmp(state.widget_2.input,"Example")==0);
    click(x+70,body+80);assert(state.widget_3.clicked&&!state.widget_5.clicked);
    click(x+350,y+20);assert(state.widget_1.index==1&&!state.widget_3.clicked);
    click(x+24,body+28);assert(state.widget_4.checked);
    click(x+70,body+80);assert(state.widget_5.clicked&&!state.widget_3.clicked);
    // Nested tabs selected by the native navigation widget.
    click(x+16+220,body+110+20);assert(state.widget_6.index==1);
    click(x+90,y+20);assert(state.widget_1.index==0);
    assert(std::strcmp(state.widget_2.input,"Example")==0);
    click(x+350,y+20);assert(state.widget_1.index==1&&state.widget_4.checked&&state.widget_6.index==1);
    ImGui::DestroyContext();std::cout<<"PASS: native exported tab clicks, hidden page event isolation, nested navigation, and retained independent state\n";
}
