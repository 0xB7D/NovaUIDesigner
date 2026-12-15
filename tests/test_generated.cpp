#ifdef TEST_BLANK_LABELS
#include "generated_blank.hpp"
#else
#include "generated_test.hpp"
#endif
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <iostream>
int main()
{
    ImGui::CreateContext();
    auto& io=ImGui::GetIO();
    io.DisplaySize={2200,1500};io.DeltaTime=1.f/60;io.IniFilename=nullptr;
    unsigned char* pixels=nullptr; int w=0,h=0;
    io.Fonts->GetTexDataAsRGBA32(&pixels,&w,&h);
    auto theme=MakeDesignedTheme();Nova::ApplyTheme(theme);DesignedUIState state;
    for(int i=0;i<3;i++)
    {
        ImGui::NewFrame();
        DrawDesignedWindow(state,theme);
        ImGui::Render();
        assert(ImGui::GetDrawData()->TotalVtxCount>100 || i==0);
    }
    ImGui::DestroyContext();
    std::cout<<"PASS: full catalog exported header compiles, links and renders\n";
}
