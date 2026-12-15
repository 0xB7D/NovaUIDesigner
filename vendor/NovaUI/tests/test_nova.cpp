#include "nova/nova.hpp"
#include "showcase.hpp"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <functional>

static int checks=0;
#define CHECK(x) do { ++checks; if (!(x)) { std::fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#x); std::exit(1); } } while(0)

struct IconProbe { ImVec2 Position{}; float Size=0; ImU32 Tint=0; int Calls=0; };
static IconProbe probe[3];
static void Probe0(ImDrawList*,ImVec2 p,float size,ImU32 tint){probe[0]={p,size,tint,probe[0].Calls+1};}
static void Probe1(ImDrawList*,ImVec2 p,float size,ImU32 tint){probe[1]={p,size,tint,probe[1].Calls+1};}
static void Probe2(ImDrawList*,ImVec2 p,float size,ImU32 tint){probe[2]={p,size,tint,probe[2].Calls+1};}

struct Harness
{
    Nova::Theme theme;
    Harness()
    {
        IMGUI_CHECKVERSION();
        ImGui::CreateContext();
        ImGuiIO& io=ImGui::GetIO();
        io.DisplaySize=ImVec2(800,680);
        io.IniFilename=nullptr;
        io.ConfigFlags|=ImGuiConfigFlags_NavEnableKeyboard;
        unsigned char* pixels=nullptr; int w=0,h=0;
        io.Fonts->GetTexDataAsRGBA32(&pixels,&w,&h);
        io.Fonts->SetTexID((ImTextureID)1);
        Nova::ApplyTheme(theme);
    }
    ~Harness() { ImGui::DestroyContext(); }
    void Run(const std::function<void()>& draw, float x=-100, float y=-100, int mouse=-1, const char* input=nullptr)
    {
        auto& io=ImGui::GetIO();
        io.DeltaTime=1.f/60.f;
        io.AddMousePosEvent(x,y);
        if (mouse!=-1) io.AddMouseButtonEvent(0,mouse!=0);
        if (input) io.AddInputCharactersUTF8(input);
        ImGui::NewFrame();
        ImGui::SetNextWindowPos(ImVec2(0,0));
        ImGui::SetNextWindowSize(io.DisplaySize);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding,ImVec2(0,0));
        ImGui::Begin("test",nullptr,ImGuiWindowFlags_NoDecoration|ImGuiWindowFlags_NoMove|ImGuiWindowFlags_NoSavedSettings);
        draw();
        ImGui::End();
        ImGui::PopStyleVar();
        ImGui::Render();
        CHECK(ImGui::GetDrawData()->Valid);
    }
    void Click(const std::function<void()>& draw,float x,float y)
    {
        Run(draw,x,y,0);
        Run(draw,x,y,1);
        Run(draw,x,y,0);
        Run(draw,x,y,0);
    }
};

int main()
{
    Harness test;
    auto near=[](float a,float b) { return std::fabs(a-b)<.001f; };

    // Deterministic easing, duration, retargeting, zero-duration and finite-value behavior.
    CHECK(near(Nova::Ease(0,Nova::Easing::EaseOutCubic),0));
    CHECK(near(Nova::Ease(1,Nova::Easing::EaseInOutCubic),1));
    CHECK(near(Nova::Ease(.5f,Nova::Easing::EaseOutCubic),.875f));
    CHECK(near(Nova::Ease(.25f,Nova::Easing::EaseInOutCubic),.0625f));
    Nova::Tween tween;
    tween.Reset(0);
    CHECK(near(tween.Advance(1,.05f,.20f,Nova::Easing::Linear),.25f));
    CHECK(near(tween.Advance(1,.07f,.20f,Nova::Easing::Linear),.60f));
    CHECK(near(tween.Advance(0,0,.20f,Nova::Easing::Linear),.60f));
    CHECK(near(tween.Advance(0,.10f,.20f,Nova::Easing::Linear),.30f));
    CHECK(near(tween.Advance(0,.10f,.20f,Nova::Easing::Linear),0));
    CHECK(near(tween.Advance(7,0,0),7));
    CHECK(near(tween.Advance(9,-1,.20f),7));
    CHECK(near(tween.Advance(9,.20f,.20f),9));

    Nova::Theme motionTheme;
    Nova::PresentationAnimation presentation;
    presentation.Start(motionTheme);
    auto frame=presentation.Sample();
    CHECK(!frame.Finished && near(frame.Opacity,0) && near(frame.Scale,.96f));
    frame=presentation.Tick(.15f);
    CHECK(!frame.Finished && near(frame.Opacity,.875f) && near(frame.Scale,.995f));
    frame=presentation.Tick(.15f);
    CHECK(frame.Finished && near(frame.Opacity,1) && near(frame.Scale,1));
    CHECK(!presentation.BeginClose(motionTheme));
    motionTheme.Animations.Startup.ReverseOnClose=true;
    CHECK(presentation.BeginClose(motionTheme));
    frame=presentation.Tick(.075f);
    CHECK(!frame.Finished && near(frame.Opacity,.125f) && near(frame.Scale,.965f));
    frame=presentation.Tick(.075f);
    CHECK(frame.Finished && near(frame.Opacity,0) && near(frame.Scale,.96f));
    presentation.Start(motionTheme);
    presentation.Finish();
    CHECK(presentation.Sample().Finished && near(presentation.Sample().Opacity,1));
    motionTheme.Animations.Enabled=false;
    presentation.Start(motionTheme);
    CHECK(presentation.Sample().Finished && near(presentation.Sample().Opacity,1));
    CHECK(!presentation.BeginClose(motionTheme));
    motionTheme.Animations.Enabled=true;
    motionTheme.Animations.Startup.Fade=false;
    motionTheme.Animations.Startup.InitialScale=1;
    presentation.Start(motionTheme);
    CHECK(presentation.Sample().Finished && near(presentation.Sample().Opacity,1) && near(presentation.Sample().Scale,1));

    Nova::PanelAnimation panel;
    Nova::PanelFrame original{ImVec2(10,20),ImVec2(300,200),1,true};
    Nova::PanelFrame maximum{ImVec2(0,0),ImVec2(800,680),1,true};
    panel.Reset(original);
    panel.TransitionTo(maximum,Nova::PanelTransitionKind::Maximize);
    auto panelMid=panel.Tick(.11f);
    CHECK(!panelMid.Finished && panelMid.Size.x>original.Size.x && panelMid.Size.x<maximum.Size.x);
    panel.Tick(.11f);
    CHECK(panel.Sample().Finished && near(panel.Sample().Size.x,800));
    panel.TransitionTo(original,Nova::PanelTransitionKind::Restore);
    auto halfway=panel.Tick(.05f);
    panel.TransitionTo(maximum,Nova::PanelTransitionKind::Maximize);
    CHECK(near(panel.Sample().Size.x,halfway.Size.x));
    panel.Finish();
    CHECK(near(panel.Sample().Size.x,800));
    Nova::PanelFrame closed=maximum; closed.Opacity=0;
    panel.TransitionTo(closed,Nova::PanelTransitionKind::Close);
    CHECK(panel.Tick(.075f).Opacity<1);
    CHECK(panel.Tick(.075f).Finished && near(panel.Sample().Opacity,0));
    motionTheme.Animations.Enabled=false;
    panel.TransitionTo(original,Nova::PanelTransitionKind::Minimize,motionTheme);
    CHECK(panel.Sample().Finished && near(panel.Sample().Size.x,300));

    Nova::TitleBarConfig title;
    Nova::TitleBarResult result;
    Nova::WindowAction last=Nova::WindowAction::None;
    auto renderTitle=[&]()
    {
        result=Nova::TitleBar("title",title);
        if (result.Action!=Nova::WindowAction::None) last=result.Action;
    };
    for (int mask=0;mask<8;++mask)
    {
        title.ShowMinimize=(mask&1)!=0;
        title.ShowMaximize=(mask&2)!=0;
        title.ShowClose=(mask&4)!=0;
        for (int center=0;center<2;++center)
        for (int icon=0;icon<2;++icon)
        {
            title.CenterTitle=center!=0; title.ShowIcon=icon!=0;
            test.Run(renderTitle);
            CHECK(result.VisibleControls==int(title.ShowMinimize)+int(title.ShowMaximize)+int(title.ShowClose));
            CHECK(result.ContainsDragPoint(ImVec2(100,18)));
            CHECK(result.DragMax.x<=result.Max.x);
            CHECK(result.VisibleControls ? !result.ContainsDragPoint(ImVec2(790,18)) : result.ContainsDragPoint(ImVec2(790,18)));
        }
        const Nova::WindowAction actions[]={Nova::WindowAction::Minimize,Nova::WindowAction::MaximizeRestore,Nova::WindowAction::Close};
        int index=0;
        for (int bit=0;bit<3;++bit)
            if (mask&(1<<bit))
            {
                last=Nova::WindowAction::None;
                test.Click(renderTitle,result.DragMax.x+11+22*index,19);
                CHECK(last==actions[bit]);
                ++index;
            }
    }
    // A formerly enabled symbol option cannot introduce glyphs anymore.
    title.ShowMinimize=false; title.ShowMaximize=false; title.ShowClose=true;
    title.ShowSymbolsOnHover=true;
    float redWidth=0; bool foundSymbol=false;
    auto controlVisual=[&]()
    {
        auto* d=ImGui::GetWindowDrawList();
        const int start=d->VtxBuffer.Size;
        result=Nova::TitleBar("symbol-free",title);
        float left=10000,right=-10000;
        const ImU32 oldInk=ImGui::GetColorU32(ImVec4(.15f,.15f,.16f,.85f));
        for (int i=start;i<d->VtxBuffer.Size;++i)
        {
            auto& v=d->VtxBuffer[i];
            if (v.col==oldInk) foundSymbol=true;
            int r=int((v.col>>IM_COL32_R_SHIFT)&255),g=int((v.col>>IM_COL32_G_SHIFT)&255);
            if (r>140 && r>g+45)
            {
                if(v.pos.x<left) left=v.pos.x;
                if(v.pos.x>right) right=v.pos.x;
            }
        }
        redWidth=right-left;
    };
    test.Run(controlVisual);
    const float buttonX=result.DragMax.x+11;
    test.Run(controlVisual,buttonX,19,0);
    float defaultWidth=redWidth;
    for(int i=0;i<7;++i) test.Run(controlVisual,buttonX,19,1);
    CHECK(redWidth>0 && redWidth<defaultWidth);
    CHECK(!foundSymbol);
    for(int i=0;i<7;++i) test.Run(controlVisual,buttonX,19,0);
    CHECK(near(redWidth,defaultWidth));

    bool value=false;
    bool disabled=false;
    auto renderToggle=[&]()
    {
        Nova::ToggleOptions o; o.ShowLabel=false;
        Nova::Toggle("Toggle",&value,o);
        o.Enabled=false;
        Nova::Toggle("Disabled",&disabled,o);
    };
    test.Click(renderToggle,20,11);
    CHECK(value);
    test.Click(renderToggle,20,46);
    CHECK(!disabled);
    test.Click(renderToggle,20,11);
    CHECK(!value);

    int clicks=0;
    auto renderButton=[&]()
    {
        if (Nova::Button("Click")) ++clicks;
        Nova::ButtonOptions o; o.Enabled=false;
        if (Nova::Button("Disabled",o)) ++clicks;
    };
    test.Click(renderButton,20,15);
    CHECK(clicks==1);
    test.Click(renderButton,20,60);
    CHECK(clicks==1);

    for (auto style:{Nova::SliderStyle::Classic,Nova::SliderStyle::Integrated})
    {
        float slider=0.5f;
        auto draw=[&]()
        {
            Nova::SliderOptions o; o.ShowLabel=false; o.ShowValue=false; o.Width=300; o.Style=style; o.Step=.1f;
            Nova::SliderFloat("Value",&slider,0,1,o);
        };
        test.Click(draw,285,13);
        CHECK(slider>=.9f && slider<=1.f);
        test.Click(draw,12,13);
        CHECK(slider<=.1f && slider>=0);
        test.Click(draw,148,13);
        CHECK(std::fabs(slider-.5f)<.001f);
        slider=10;
        test.Run(draw);
        CHECK(slider==1);
    }

    float manual=.5f;
    auto manualSlider=[&]()
    {
        Nova::SliderOptions o; o.Width=300; o.ShowLabel=false; o.ShowValue=false; o.Step=.1f;
        Nova::SliderFloat("Manual",&manual,0,1,o);
    };
    test.Run(manualSlider,150,13,0);
    ImGui::GetIO().AddKeyEvent(ImGuiMod_Ctrl,true);
    test.Run(manualSlider,150,13,1);
    ImGui::GetIO().AddKeyEvent(ImGuiMod_Ctrl,false);
    test.Run(manualSlider,150,13,0);
    test.Run(manualSlider,150,13,0,"0.77");
    ImGui::GetIO().AddKeyEvent(ImGuiKey_Enter,true);
    test.Run(manualSlider,150,13,0);
    ImGui::GetIO().AddKeyEvent(ImGuiKey_Enter,false);
    test.Run(manualSlider,150,13,0);
    CHECK(std::fabs(manual-.8f)<.001f);
    auto inactiveSlider=[&]()
    {
        Nova::SliderOptions o; o.Enabled=false; o.Width=300; o.ShowLabel=false;
        Nova::SliderFloat("Disabled",&manual,0,1,o);
    };
    test.Click(inactiveSlider,20,13);
    CHECK(std::fabs(manual-.8f)<.001f);

    int selected=0;
    Nova::TabItem items[]={{"First"},{"Second"},{"Disabled",{},false}};
    auto renderTabs=[&]()
    {
        Nova::TabOptions o; o.Width=300;
        Nova::Tabs("tabs",items,3,&selected,o);
    };
    test.Click(renderTabs,150,20);
    CHECK(selected==1);
    test.Click(renderTabs,250,20);
    CHECK(selected==1);
    auto vertical=[&]()
    {
        Nova::TabOptions o; o.Orientation=Nova::TabOrientation::Vertical;
        Nova::Tabs("tabs2",items,3,&selected,o);
    };
    test.Click(vertical,50,20);
    CHECK(selected==0);
    test.Click(vertical,50,60);
    CHECK(selected==1);

    // Inline RGBA picker: swatch stays visible, reveal changes layout, no popup,
    // and drag editing updates independently owned normalized color channels.
    ImVec4 sampleColor{.2f,.4f,.6f,.8f};
    Nova::ColorPickerOptions picker;
    float pickerHeight=0;
    bool pickerChanged=false;
    auto renderPicker=[&]()
    {
        const float y=ImGui::GetCursorScreenPos().y;
        pickerChanged |= Nova::ColorPicker("Sample",&sampleColor,picker,test.theme);
        pickerHeight=ImGui::GetCursorScreenPos().y-y;
        CHECK(!ImGui::IsPopupOpen(nullptr,ImGuiPopupFlags_AnyPopupId|ImGuiPopupFlags_AnyPopupLevel));
    };
    test.Run(renderPicker);
    const float closedHeight=pickerHeight;
    test.Click(renderPicker,16,16);
    CHECK(pickerHeight>closedHeight && pickerHeight<closedHeight+50.f);
    for(int i=0;i<20;++i) test.Run(renderPicker);
    CHECK(pickerHeight>closedHeight+25.f);
    CHECK(!pickerChanged);
    const float originalR=sampleColor.x, originalA=sampleColor.w;
    const float fieldY=closedHeight+12;
    test.Run(renderPicker,35,fieldY,0);
    test.Run(renderPicker,35,fieldY,1);
    test.Run(renderPicker,75,fieldY,1);
    test.Run(renderPicker,75,fieldY,0);
    CHECK(pickerChanged && sampleColor.x>originalR);
    CHECK(near(sampleColor.y,.4f) && near(sampleColor.z,.6f) && near(sampleColor.w,originalA));
    test.Run(renderPicker,320,fieldY,0);
    test.Run(renderPicker,320,fieldY,1);
    test.Run(renderPicker,280,fieldY,1);
    test.Run(renderPicker,280,fieldY,0);
    CHECK(sampleColor.w<originalA);
    test.Click(renderPicker,16,16);
    for(int i=0;i<20;++i) test.Run(renderPicker);
    CHECK(near(pickerHeight,closedHeight));
    picker.Duration=0;
    test.Click(renderPicker,16,16);
    CHECK(pickerHeight>closedHeight+25.f);
    test.Click(renderPicker,16,16);
    CHECK(near(pickerHeight,closedHeight));

    // Full-height vertical navigation leaves the tabs at their normal hit targets.
    float expectedBottom=0, drawnBottom=0;
    auto stretchVertical=[&]()
    {
        Nova::TabOptions o;
        o.Orientation=Nova::TabOrientation::Vertical;
        o.StretchDock=true;
        const auto start=ImGui::GetCursorScreenPos();
        expectedBottom=start.y+ImGui::GetContentRegionAvail().y;
        auto* draw=ImGui::GetWindowDrawList();
        const int before=draw->VtxBuffer.Size;
        Nova::Tabs("vertical-stretch",items,3,&selected,o);
        drawnBottom=0;
        for (int i=before;i<draw->VtxBuffer.Size;++i)
            drawnBottom=std::fmax(drawnBottom,draw->VtxBuffer[i].pos.y);
    };
    test.Run(stretchVertical);
    CHECK(std::fabs(drawnBottom-expectedBottom)<2.f);
    test.Click(stretchVertical,50,20);
    CHECK(selected==0);
    test.Click(stretchVertical,50,60);
    CHECK(selected==1);
    test.Click(stretchVertical,50,500);
    CHECK(selected==1);
    ImGui::GetIO().DisplaySize.y=480;
    test.Run(stretchVertical);
    CHECK(std::fabs(drawnBottom-expectedBottom)<2.f);
    ImGui::GetIO().DisplaySize.y=680;
    test.Run(stretchVertical);
    CHECK(std::fabs(drawnBottom-expectedBottom)<2.f);

    // Compact menu bar uses natural widths and leaves the remaining width empty.
    float firstX=0,secondX=0,disabledX=0;
    auto renderMenu=[&]()
    {
        Nova::TabOptions o;
        o.MenuBar=true; o.Height=26; o.Width=500;
        float left=10;
        float firstWidth=20+ImGui::CalcTextSize(items[0].Label).x;
        float secondWidth=20+ImGui::CalcTextSize(items[1].Label).x;
        float thirdWidth=20+ImGui::CalcTextSize(items[2].Label).x;
        firstX=left+firstWidth/2;
        secondX=left+firstWidth+4+secondWidth/2;
        disabledX=left+firstWidth+secondWidth+8+thirdWidth/2;
        Nova::Tabs("menubar",items,3,&selected,o);
    };
    test.Run(renderMenu);
    test.Click(renderMenu,firstX,17);
    CHECK(selected==0);
    test.Click(renderMenu,secondX,17);
    CHECK(selected==1);
    test.Click(renderMenu,disabledX,17);
    CHECK(selected==1);
    test.Click(renderMenu,470,17);
    CHECK(selected==1);

    // Dock fits its natural tab widths, even when Width is larger.
    auto renderDock=[&]()
    {
        Nova::TabOptions o;
        o.Dock=true; o.MenuBar=true; o.CenterDock=false; o.Height=26; o.Width=500;
        float left=4;
        float firstWidth=20+ImGui::CalcTextSize(items[0].Label).x;
        float secondWidth=20+ImGui::CalcTextSize(items[1].Label).x;
        float thirdWidth=20+ImGui::CalcTextSize(items[2].Label).x;
        firstX=left+firstWidth/2;
        secondX=left+firstWidth+4+secondWidth/2;
        disabledX=left+firstWidth+secondWidth+8+thirdWidth/2;
        Nova::Tabs("dock",items,3,&selected,o);
    };
    test.Run(renderDock);
    test.Click(renderDock,firstX,17);
    CHECK(selected==0);
    test.Click(renderDock,secondX,17);
    CHECK(selected==1);
    test.Click(renderDock,disabledX,17);
    CHECK(selected==1);
    test.Click(renderDock,470,17);
    CHECK(selected==1);

    // Centered dock retains left-to-right hit targets, independent of width cap.
    float dockLeft=0,dockRight=0;
    auto centeredDock=[&]()
    {
        Nova::TabOptions o;
        o.Dock=true; o.Height=26; o.Width=500;
        float firstWidth=20+ImGui::CalcTextSize(items[0].Label).x;
        float secondWidth=20+ImGui::CalcTextSize(items[1].Label).x;
        float thirdWidth=20+ImGui::CalcTextSize(items[2].Label).x;
        float width=firstWidth+secondWidth+thirdWidth+16;
        dockLeft=ImGui::GetCursorScreenPos().x+(ImGui::GetContentRegionAvail().x-width)/2;
        dockRight=dockLeft+width;
        firstX=dockLeft+4+firstWidth/2;
        secondX=dockLeft+8+firstWidth+secondWidth/2;
        disabledX=dockLeft+12+firstWidth+secondWidth+thirdWidth/2;
        Nova::Tabs("centeredDock",items,3,&selected,o);
    };
    test.Run(centeredDock);
    CHECK(std::fabs((dockLeft+dockRight)/2-400.0f)<1.0f);
    test.Click(centeredDock,firstX,17);
    CHECK(selected==0);
    test.Click(centeredDock,secondX,17);
    CHECK(selected==1);
    test.Click(centeredDock,disabledX,17);
    CHECK(selected==1);
    test.Click(centeredDock,dockLeft-10,17);
    CHECK(selected==1);
    test.Click(centeredDock,dockRight+10,17);
    CHECK(selected==1);

    // Stretched dock background spans its requested width, tabs stay centered.
    float drawnLeft=0,drawnRight=0;
    auto stretchedDock=[&]()
    {
        Nova::TabOptions o;
        o.Dock=true; o.StretchDock=true; o.Height=26; o.Width=500;
        auto* draw=ImGui::GetWindowDrawList();
        int before=draw->VtxBuffer.Size;
        Nova::Tabs("stretchedDock",items,3,&selected,o);
        drawnLeft=10000; drawnRight=-10000;
        for (int i=before;i<draw->VtxBuffer.Size;++i)
        {
            float x=draw->VtxBuffer[i].pos.x;
            if (x<drawnLeft) drawnLeft=x;
            if (x>drawnRight) drawnRight=x;
        }
    };
    test.Run(stretchedDock);
    CHECK(std::fabs(drawnLeft-150.0f)<2.0f);
    CHECK(std::fabs(drawnRight-650.0f)<2.0f);
    test.Click(stretchedDock,firstX,17);
    CHECK(selected==0);
    test.Click(stretchedDock,secondX,17);
    CHECK(selected==1);
    test.Click(stretchedDock,disabledX,17);
    CHECK(selected==1);
    test.Click(stretchedDock,170,17);
    CHECK(selected==1);
    test.Click(stretchedDock,630,17);
    CHECK(selected==1);

    // Check real selected-highlight vertices as the dock animates between tabs.
    Nova::Theme dockTheme;
    dockTheme.TabSelected=ImVec4(.1f,.8f,.2f,1);
    int animatedSelected=0;
    float indicatorX=0;
    auto animatedDock=[&]()
    {
        Nova::TabOptions o; o.Dock=true; o.StretchDock=true; o.Width=500; o.Height=26;
        auto* d=ImGui::GetWindowDrawList();
        int start=d->VtxBuffer.Size;
        Nova::Tabs("animatedDock",items,3,&animatedSelected,o,dockTheme);
        const ImU32 color=ImGui::GetColorU32(dockTheme.TabSelected);
        indicatorX=10000;
        for(int i=start;i<d->VtxBuffer.Size;++i)
            if(d->VtxBuffer[i].col==color && d->VtxBuffer[i].pos.x<indicatorX)
                indicatorX=d->VtxBuffer[i].pos.x;
    };
    test.Run(animatedDock);
    float startX=indicatorX;
    animatedSelected=1;
    test.Run(animatedDock);
    float intermediateX=indicatorX;
    CHECK(intermediateX>startX);
    for(int i=0;i<16;++i) test.Run(animatedDock);
    float endX=indicatorX;
    CHECK(endX>intermediateX && endX<10000);
    animatedSelected=0;
    test.Run(animatedDock);
    CHECK(indicatorX<endX && indicatorX>startX);
    dockTheme.Animations.DockSelection=0;
    test.Run(animatedDock);
    CHECK(near(indicatorX,startX));

    int contentPage=0;
    float pageAlpha=0;
    auto renderFade=[&]()
    {
        pageAlpha=Nova::TabContentAlpha("fade",contentPage);
    };
    test.Run(renderFade);
    CHECK(near(pageAlpha,1));
    contentPage=1;
    test.Run(renderFade);
    CHECK(pageAlpha>0 && pageAlpha<1);
    for(int i=0;i<10;++i) test.Run(renderFade);
    CHECK(near(pageAlpha,1));
    test.Run([&]()
    {
        const float before=ImGui::GetStyle().Alpha;
        Nova::BeginTabContent("scope",0);
        Nova::EndTabContent();
        CHECK(near(ImGui::GetStyle().Alpha,before));
    });

    char buffer[32]="hello";
    auto renderText=[&]()
    {
        Nova::TextBoxOptions o; o.ShowLabel=false; o.Width=300; o.ClearButton=true;
        Nova::TextBox("text",buffer,sizeof(buffer),o);
    };
    test.Click(renderText,285,16);
    CHECK(buffer[0]=='\0');
    test.Click(renderText,15,16);
    test.Run(renderText,15,16,0,"Nova");
    CHECK(std::strcmp(buffer,"Nova")==0);
    test.Click(renderText,285,16);
    CHECK(buffer[0]=='\0');
    char text[64]="";
    for(auto mode:{Nova::TextMode::SingleLine,Nova::TextMode::MultiLine,Nova::TextMode::Password,Nova::TextMode::Numeric})
        test.Run([&]()
        {
            Nova::TextBoxOptions o; o.Mode=mode; o.Placeholder="Placeholder";
            Nova::TextBox("mode",text,sizeof(text),o);
        });

    test.theme.Scale=1.5f;
    Nova::ApplyTheme(test.theme);
    const auto size=ImGui::GetStyle().ScrollbarSize;
    Nova::ApplyTheme(test.theme);
    CHECK(ImGui::GetStyle().ScrollbarSize==size);
    CHECK(ImGui::GetStyle().FrameRounding==12);

    const auto orbit=Nova::EclipseOrbitTheme();
    CHECK(orbit.Visual==Nova::VisualStyle::EclipseOrbit);
    CHECK(Nova::DefaultTheme().Visual==Nova::VisualStyle::Classic);
    Nova::ApplyTheme(orbit);
    CHECK(ImGui::GetStyle().Colors[ImGuiCol_ChildBg].w==0);
    bool orbitToggle=false, orbitClicked=false;
    auto themedControls=[&]()
    {
        Nova::DrawAtmosphere(orbit);
        Nova::Toggle("Orbit toggle",&orbitToggle,{},orbit);
        Nova::ButtonOptions button; button.Accent=true; button.Size={120,36};
        orbitClicked |= Nova::Button("Orbit action",button,orbit);
    };
    test.Click(themedControls,20,12);
    CHECK(orbitToggle);
    test.Click(themedControls,50,45);
    CHECK(orbitClicked);
    const auto nebula=Nova::NebulaTheme();
    CHECK(nebula.Visual==Nova::VisualStyle::Nebula);
    CHECK(nebula.BorderSize==0);
    Nova::ApplyTheme(nebula);
    CHECK(ImGui::GetStyle().Colors[ImGuiCol_ChildBg].w==0);
    bool nebulaToggle=false, nebulaClicked=false;
    auto nebulaControls=[&]()
    {
        Nova::DrawAtmosphere(nebula);
        Nova::Toggle("Nebula toggle",&nebulaToggle,{},nebula);
        Nova::ButtonOptions button; button.Accent=true; button.Size={120,36};
        nebulaClicked |= Nova::Button("Nebula action",button,nebula);
    };
    test.Click(nebulaControls,20,12);
    CHECK(nebulaToggle);
    test.Click(nebulaControls,50,45);
    CHECK(nebulaClicked);
    const auto vanguard=Nova::VanguardTheme();
    CHECK(vanguard.Visual==Nova::VisualStyle::Vanguard);
    CHECK(vanguard.Rounding==5 && vanguard.BorderSize==1);
    Nova::ApplyTheme(vanguard);
    bool gamingToggle=false, gamingClicked=false;
    auto gamingControls=[&]()
    {
        Nova::DrawAtmosphere(vanguard);
        Nova::Toggle("Vanguard toggle",&gamingToggle,{},vanguard);
        Nova::ButtonOptions button; button.Accent=true; button.Size={120,36};
        gamingClicked |= Nova::Button("Vanguard action",button,vanguard);
    };
    test.Click(gamingControls,20,12);
    CHECK(gamingToggle);
    test.Click(gamingControls,50,45);
    CHECK(gamingClicked);
    const auto mono=Nova::MonoTheme();
    CHECK(mono.Visual==Nova::VisualStyle::Mono);
    CHECK(mono.BorderSize==0);
    CHECK(Nova::ThemeForStyle(Nova::VisualStyle::Mono).Visual==Nova::VisualStyle::Mono);
    CHECK(Nova::ThemeForStyle(Nova::VisualStyle::Vanguard).Visual==Nova::VisualStyle::Vanguard);
    Nova::ApplyTheme(mono);
    bool monoToggle=false, monoClicked=false;
    auto monoControls=[&]()
    {
        Nova::DrawAtmosphere(mono);
        Nova::Toggle("Mono toggle",&monoToggle,{},mono);
        Nova::ButtonOptions button; button.Accent=true; button.Size={120,36};
        monoClicked |= Nova::Button("Mono action",button,mono);
    };
    test.Click(monoControls,20,12);
    CHECK(monoToggle);
    test.Click(monoControls,50,53);
    CHECK(monoClicked);
    const auto ember=Nova::EmberTheme();
    CHECK(ember.Visual==Nova::VisualStyle::Ember);
    CHECK(Nova::ThemeForStyle(Nova::VisualStyle::Ember).Visual==Nova::VisualStyle::Ember);
    Nova::ApplyTheme(ember);
    bool emberToggle=false, emberClicked=false;
    auto emberControls=[&]()
    {
        Nova::DrawAtmosphere(ember);
        Nova::Toggle("Ember toggle",&emberToggle,{},ember);
        Nova::ButtonOptions button; button.Accent=true; button.Size={120,36};
        emberClicked |= Nova::Button("Ember action",button,ember);
    };
    test.Click(emberControls,20,12);
    CHECK(emberToggle);
    test.Click(emberControls,50,45);
    CHECK(emberClicked);
    const auto slate=Nova::SlateTheme();
    CHECK(slate.Visual==Nova::VisualStyle::Slate);
    CHECK(Nova::ThemeForStyle(Nova::VisualStyle::Slate).Visual==Nova::VisualStyle::Slate);
    Nova::ApplyTheme(slate);
    bool slateToggle=false, slateClicked=false;
    auto slateControls=[&]()
    {
        Nova::DrawAtmosphere(slate);
        Nova::Toggle("Slate toggle",&slateToggle,{},slate);
        Nova::ButtonOptions button; button.Accent=true; button.Size={120,36};
        slateClicked |= Nova::Button("Slate action",button,slate);
    };
    test.Click(slateControls,20,12);
    CHECK(slateToggle);
    test.Click(slateControls,50,45);
    CHECK(slateClicked);
    Nova::ApplyTheme(test.theme);

    // v1.21 structure controls: actual input events and geometry, not only render smoke.
    Nova::ApplyTheme(test.theme=Nova::DefaultTheme());
    Nova::Theme structureTheme=Nova::DefaultTheme();
    Nova::SplitOptions splitOptions;
    splitOptions.Size={400,180};
    splitOptions.MinimumFirst=80; splitOptions.MinimumSecond=90;
    float ratio=.5f, firstWidth=0,secondWidth=0;
    int firstCalls=0,secondCalls=0;
    auto renderSplit=[&]()
    {
        Nova::SplitPanel("split-test",&ratio,[&](){
            ++firstCalls; firstWidth=ImGui::GetWindowSize().x; ImGui::TextUnformatted("First");
        },[&](){
            ++secondCalls; secondWidth=ImGui::GetWindowSize().x; ImGui::TextUnformatted("Second");
        },splitOptions,structureTheme);
    };
    test.Run(renderSplit);
    CHECK(firstCalls==1 && secondCalls==1);
    CHECK(std::fabs(firstWidth+secondWidth-392)<2);
    test.Run(renderSplit,200,90,0);
    test.Run(renderSplit,200,90,1);
    test.Run(renderSplit,260,90,1);
    test.Run(renderSplit,260,90,0);
    CHECK(ratio>.60f && ratio<.70f);
    CHECK(firstWidth>secondWidth);
    const float priorKeyRatio=ratio;
    ImGui::GetIO().AddKeyEvent(ImGuiKey_RightArrow,true);
    test.Run(renderSplit,260,90,0);
    ImGui::GetIO().AddKeyEvent(ImGuiKey_RightArrow,false);
    test.Run(renderSplit,260,90,0);
    CHECK(ratio>priorKeyRatio);
    ratio=4;
    test.Run(renderSplit);
    CHECK(ratio<=1.f-90.f/392.f+.001f);
    ratio=NAN;
    test.Run(renderSplit);
    CHECK(near(ratio,.5f));
    splitOptions.Axis=Nova::SplitAxis::Vertical;
    splitOptions.Size={300,240};
    ratio=.5f;
    test.Run(renderSplit,150,120,0);
    test.Run(renderSplit,150,120,1);
    test.Run(renderSplit,150,150,1);
    test.Run(renderSplit,150,150,0);
    CHECK(ratio>.55f);
    splitOptions.Axis=Nova::SplitAxis::Horizontal;

    bool treeOpen=false,nestedOpen=false,leafClicked=false;
    ImVec2 nestedPos{},leafPos{};
    int bodies=0;
    auto renderTree=[&]()
    {
        Nova::TreeOptions root; root.Height=160;
        if(Nova::BeginTreeNode("tree-test",&treeOpen,root,structureTheme))
        {
            ++bodies;
            nestedPos=ImGui::GetCursorScreenPos();
            Nova::TreeOptions nested; nested.Height=60;
            if(Nova::BeginTreeNode("branch",&nestedOpen,nested,structureTheme))
            {
                leafPos=ImGui::GetCursorScreenPos();
                leafClicked|=Nova::TreeLeaf("leaf",false,structureTheme);
                Nova::EndTreeNode();
            }
            Nova::EndTreeNode();
        }
    };
    test.Run(renderTree);
    CHECK(bodies==0);
    test.Click(renderTree,50,12);
    CHECK(treeOpen);
    for(int i=0;i<24;++i) test.Run(renderTree);
    CHECK(bodies>0);
    test.Click(renderTree,nestedPos.x+30,nestedPos.y+10);
    CHECK(nestedOpen);
    for(int i=0;i<24;++i) test.Run(renderTree);
    test.Click(renderTree,leafPos.x+35,leafPos.y+10);
    CHECK(leafClicked);
    test.Click(renderTree,50,12);
    CHECK(!treeOpen);
    for(int i=0;i<24;++i) test.Run(renderTree);
    const int closedBodies=bodies;
    test.Run(renderTree);
    CHECK(bodies==closedBodies);

    int activeAccordion=-1;
    ImVec2 secondHeader{};
    auto renderAccordion=[&]()
    {
        Nova::AccordionOptions o; o.Height=55;
        if(Nova::BeginAccordionItem("First section",0,&activeAccordion,o,structureTheme))
        { ImGui::TextUnformatted("First body"); Nova::EndAccordionItem(); }
        secondHeader=ImGui::GetCursorScreenPos();
        if(Nova::BeginAccordionItem("Second section",1,&activeAccordion,o,structureTheme))
        { ImGui::TextUnformatted("Second body"); Nova::EndAccordionItem(); }
    };
    test.Run(renderAccordion);
    test.Click(renderAccordion,40,12);
    CHECK(activeAccordion==0);
    for(int i=0;i<24;++i) test.Run(renderAccordion);
    test.Click(renderAccordion,40,secondHeader.y+12);
    CHECK(activeAccordion==1);
    for(int i=0;i<24;++i) test.Run(renderAccordion);
    test.Click(renderAccordion,40,secondHeader.y+12);
    CHECK(activeAccordion==-1);

    Nova::DataTableSort sort;
    int cells=0;
    auto renderTable=[&]()
    {
        const Nova::DataColumn cols[]={{"Name",120,true},{"Count",0,true}};
        Nova::DataTableOptions o; o.Height=150;
        if(Nova::BeginDataTable("sort-test",cols,2,o,structureTheme))
        {
            sort=Nova::GetDataTableSort();
            Nova::DataTableNextRow();
            if(Nova::DataTableNextColumn()) { ++cells; ImGui::TextUnformatted("Item"); }
            if(Nova::DataTableNextColumn()) { ++cells; ImGui::TextUnformatted("10"); }
            Nova::EndDataTable();
        }
    };
    test.Run(renderTable);
    CHECK(sort.Column==0 && !sort.Descending && cells==2);
    test.Click(renderTable,240,12);
    CHECK(sort.Column==1);
    bool descended=sort.Descending;
    test.Click(renderTable,240,12);
    CHECK(sort.Column==1 && sort.Descending!=descended);

    int stepInt=2;
    Nova::StepperOptions stepOptions; stepOptions.Width=220; stepOptions.ShowLabel=false;
    auto renderStepper=[&](){ Nova::StepperInt("number",&stepInt,0,4,2,stepOptions,structureTheme); };
    test.Run(renderStepper);
    test.Click(renderStepper,203,17);
    CHECK(stepInt==4);
    test.Click(renderStepper,203,17);
    CHECK(stepInt==4);
    test.Click(renderStepper,16,17);
    CHECK(stepInt==2);
    stepOptions.Enabled=false;
    test.Click(renderStepper,16,17);
    CHECK(stepInt==2);
    stepOptions.Enabled=true;
    stepInt=999;
    test.Run(renderStepper);
    CHECK(stepInt==4);
    // Direct typing is committed on Enter, independently of plus/minus actions.
    test.Click(renderStepper,105,17);
    ImGui::GetIO().AddKeyEvent(ImGuiMod_Ctrl,true);
    ImGui::GetIO().AddKeyEvent(ImGuiKey_A,true);
    test.Run(renderStepper,105,17,0);
    ImGui::GetIO().AddKeyEvent(ImGuiKey_A,false);
    ImGui::GetIO().AddKeyEvent(ImGuiMod_Ctrl,false);
    test.Run(renderStepper,105,17,0);
    test.Run(renderStepper,105,17,0,"3");
    ImGui::GetIO().AddKeyEvent(ImGuiKey_Enter,true);
    test.Run(renderStepper,105,17,0);
    ImGui::GetIO().AddKeyEvent(ImGuiKey_Enter,false);
    test.Run(renderStepper,105,17,0);
    CHECK(stepInt==3);
    float stepFloat=.5f;
    auto renderFloatStepper=[&](){ Nova::StepperFloat("float-number",&stepFloat,0,1,.25f,stepOptions,structureTheme); };
    test.Run(renderFloatStepper);
    test.Click(renderFloatStepper,203,17);
    CHECK(near(stepFloat,.75f));
    test.Click(renderFloatStepper,16,17);
    CHECK(near(stepFloat,.5f));
    stepFloat=NAN;
    test.Run(renderFloatStepper);
    CHECK(near(stepFloat,0));

    // v1.22 studio widgets: data ranges, pointer selection, search/keyboard
    // activation, and scoped file-drop event consumption.
    const float chartA[]={-2.f,1.f,NAN,4.f,2.f};
    const float chartB[]={2.f,3.f,5.f,-1.f,0.f};
    const Nova::ChartSeries chartSeries[]={{"A",chartA},{"B",chartB}};
    Nova::ChartOptions chartOptions; chartOptions.Height=180;
    Nova::ChartResult chartResult;
    int chartClicked=-1;
    auto chartDraw=[&]()
    {
        chartResult=Nova::Chart("##chart-test",chartSeries,2,5,chartOptions,structureTheme);
        if(chartResult.ClickedIndex>=0) chartClicked=chartResult.ClickedIndex;
    };
    test.Run(chartDraw,400,80,0);
    CHECK(near(chartResult.Minimum,-2) && near(chartResult.Maximum,5));
    CHECK(chartResult.HoveredIndex==2);
    test.Click(chartDraw,400,80);
    CHECK(chartClicked==2);
    for(auto kind:{Nova::ChartKind::Area,Nova::ChartKind::Bars,Nova::ChartKind::Line})
    {
        chartOptions.Kind=kind;
        test.Run(chartDraw);
        CHECK(near(chartResult.Minimum,-2) && near(chartResult.Maximum,5));
    }
    chartOptions.AutoRange=false; chartOptions.Minimum=10; chartOptions.Maximum=20;
    test.Run(chartDraw);
    CHECK(near(chartResult.Minimum,10) && near(chartResult.Maximum,20));
    const float flat[]={4,4,4};
    const Nova::ChartSeries flatSeries[]={{"flat",flat}};
    test.Run([&](){
        const auto r=Nova::Chart("flat",flatSeries,1,3,{},structureTheme);
        CHECK(r.Minimum<4 && r.Maximum>4);
    });

    Nova::FileDropQueue dropQueue;
    std::vector<std::string> received;
    Nova::FileDropOptions dropOptions; dropOptions.Height=100;
    int accepted=0;
    auto dropDraw=[&](){ accepted=Nova::FileDropZone("drop-test",dropQueue,received,dropOptions,structureTheme); };
    CHECK(!dropQueue.Push("",{20,20}));
    CHECK(!dropQueue.Push("bad",{NAN,20}));
    CHECK(dropQueue.Push("a.txt",{20,20}));
    CHECK(dropQueue.Push("b.txt",{50,50}));
    CHECK(dropQueue.Push("outside.txt",{20,180}));
    test.Run(dropDraw);
    CHECK(accepted==2 && received.size()==2 && received[0]=="a.txt" && received[1]=="b.txt");
    CHECK(dropQueue.Events.size()==1 && dropQueue.Events[0].Path=="outside.txt");
    test.Run(dropDraw);
    CHECK(accepted==0 && received.size()==2);
    dropQueue.Clear();
    dropOptions.Enabled=false;
    CHECK(dropQueue.Push("disabled.txt",{20,20}));
    test.Run(dropDraw);
    CHECK(accepted==0 && dropQueue.Events.size()==1);
    dropQueue.Clear();
    dropOptions.Enabled=true;
    auto dragDraw=[&]()
    {
        dropDraw();
        ImGui::Button("Drag path",{160,32});
        if(ImGui::BeginDragDropSource())
        {
            constexpr char path[]="dragged.txt";
            ImGui::SetDragDropPayload("NOVA_FILE_PATH",path,sizeof path);
            ImGui::TextUnformatted(path);
            ImGui::EndDragDropSource();
        }
    };
    test.Run(dragDraw,30,125,0);
    test.Run(dragDraw,30,125,1);
    test.Run(dragDraw,45,125,1);
    test.Run(dragDraw,45,45,1);
    test.Run(dragDraw,45,45,1);
    test.Run(dragDraw,45,45,0);
    CHECK(accepted==1 && received.size()==1 && received[0]=="dragged.txt");

    Nova::CommandPaletteState palette;
    const Nova::CommandItem commands[]={{"Appearance","Theme","colors"},{"Disabled","No","chart",false},
        {"Studio","Tools","chart graph"},{"General","Main","home"}};
    int chosen=-1;
    auto paletteDraw=[&]()
    {
        const auto next=Nova::CommandPalette("palette-test",commands,4,palette,structureTheme);
        if(next>=0) chosen=next;
    };
    palette.Open();
    test.Run(paletteDraw);
    test.Run(paletteDraw);
    CHECK(palette.Selected==0);
    test.Run(paletteDraw,-100,-100,0,"chart");
    CHECK(std::strcmp(palette.Query,"chart")==0);
    CHECK(palette.Selected==2);
    ImGui::GetIO().AddKeyEvent(ImGuiKey_Enter,true);
    test.Run(paletteDraw);
    ImGui::GetIO().AddKeyEvent(ImGuiKey_Enter,false);
    test.Run(paletteDraw);
    CHECK(chosen==2);
    chosen=-1;
    palette.Open();
    test.Run(paletteDraw);
    test.Run(paletteDraw);
    CHECK(palette.Selected==0 && palette.Query[0]==0);
    ImGui::GetIO().AddKeyEvent(ImGuiKey_DownArrow,true);
    test.Run(paletteDraw);
    ImGui::GetIO().AddKeyEvent(ImGuiKey_DownArrow,false);
    test.Run(paletteDraw);
    CHECK(palette.Selected==2); // disabled item skipped
    ImGui::GetIO().AddKeyEvent(ImGuiKey_Escape,true);
    test.Run(paletteDraw);
    ImGui::GetIO().AddKeyEvent(ImGuiKey_Escape,false);
    test.Run(paletteDraw);
    CHECK(chosen==-1);

    // Forms: Gregorian arithmetic, real mouse/keyboard events and caller-owned values.
    CHECK(Nova::DaysInMonth(2000,2)==29);
    CHECK(Nova::DaysInMonth(1900,2)==28);
    CHECK(Nova::DaysInMonth(2024,2)==29);
    CHECK(Nova::DaysInMonth(2025,2)==28);
    CHECK(Nova::DaysInMonth(0,1)==0 && Nova::DaysInMonth(10000,1)==0);
    CHECK(Nova::DaysInMonth(2026,13)==0);
    CHECK(!Nova::IsValidDate({2025,2,29}) && Nova::IsValidDate({2024,2,29}));
    CHECK(!Nova::IsValidDate({2026,1,0}) && !Nova::IsValidDate({2026,4,31}));
    CHECK(Nova::Weekday({1,1,1})==0);
    CHECK(Nova::Weekday({2000,1,1})==5);
    CHECK(Nova::Weekday({2026,12,14})==0);
    CHECK(Nova::Weekday({2026,12,20})==6);
    CHECK(Nova::Weekday({2026,2,29})==-1);
    Nova::ApplyTheme(structureTheme);
    int crumb=-1;
    const char* crumbs[]={"First","Second","Current"};
    auto crumbsDraw=[&](){ const int c=Nova::Breadcrumbs("test-crumbs",crumbs,3,structureTheme); if(c>=0) crumb=c; };
    test.Run(crumbsDraw);
    test.Click(crumbsDraw,15,14);
    CHECK(crumb==0);
    const float crumbSecond=ImGui::CalcTextSize("First").x+14+4+12+4+8;
    test.Click(crumbsDraw,crumbSecond,14);
    CHECK(crumb==1);
    const float crumbThird=crumbSecond-8+ImGui::CalcTextSize("Second").x+14+4+12+4+8;
    test.Click(crumbsDraw,crumbThird,14);
    CHECK(crumb==1); // current item is not actionable

    int radio=0;
    ImVec2 radioB{},radioDisabled{};
    auto radioDraw=[&]()
    {
        Nova::RadioButton("One",&radio,0,true,structureTheme);
        Nova::RadioButton("Two",&radio,1,true,structureTheme);
        { auto a=ImGui::GetItemRectMin(),b=ImGui::GetItemRectMax(); radioB={(a.x+b.x)*.5f,(a.y+b.y)*.5f}; }
        Nova::RadioButton("Disabled",&radio,2,false,structureTheme);
        { auto a=ImGui::GetItemRectMin(),b=ImGui::GetItemRectMax(); radioDisabled={(a.x+b.x)*.5f,(a.y+b.y)*.5f}; }
    };
    test.Run(radioDraw);
    test.Click(radioDraw,radioB.x,radioB.y);
    CHECK(radio==1);
    test.Click(radioDraw,radioB.x,radioB.y);
    CHECK(radio==1);
    test.Click(radioDraw,radioDisabled.x,radioDisabled.y);
    CHECK(radio==1);

    Nova::TagInputState tagState;
    Nova::TagInputOptions tagOptions; tagOptions.MaxTags=2;
    std::vector<std::string> tags{"Alpha"};
    ImVec2 addCenter{};
    auto tagDraw=[&]()
    {
        Nova::TagInput("Tags",tags,tagState,tagOptions,structureTheme);
        auto a=ImGui::GetItemRectMin(), b=ImGui::GetItemRectMax();
        addCenter={(a.x+b.x)*.5f,(a.y+b.y)*.5f};
    };
    test.Run(tagDraw);
    std::strcpy(tagState.Draft,"  Beta  ");
    test.Click(tagDraw,addCenter.x,addCenter.y);
    CHECK(tags.size()==2 && tags[1]=="Beta" && !tagState.Draft[0]);
    std::strcpy(tagState.Draft,"Gamma");
    test.Click(tagDraw,addCenter.x,addCenter.y);
    CHECK(tags.size()==2 && std::strcmp(tagState.Draft,"Gamma")==0);
    const float chipY=ImGui::GetTextLineHeightWithSpacing()+14;
    test.Click(tagDraw,12,chipY);
    CHECK(tags.size()==1 && tags[0]=="Beta");
    std::strcpy(tagState.Draft,"Beta");
    test.Click(tagDraw,addCenter.x,addCenter.y);
    CHECK(tags.size()==1 && std::strcmp(tagState.Draft,"Beta")==0);
    tagState.Draft[0]=0;
    test.Click(tagDraw,20,addCenter.y);
    test.Run(tagDraw,20,addCenter.y,0,"Delta");
    ImGui::GetIO().AddKeyEvent(ImGuiKey_Enter,true);
    test.Run(tagDraw,20,addCenter.y,0);
    ImGui::GetIO().AddKeyEvent(ImGuiKey_Enter,false);
    test.Run(tagDraw);
    CHECK(tags.size()==2 && tags[1]=="Delta");
    tagOptions.Enabled=false; test.Click(tagDraw,12,chipY);
    CHECK(tags.size()==2);

    Nova::CivilDate date{2024,2,29};
    Nova::DatePickerState calendar;
    ImVec2 dateButton{};
    auto dateDraw=[&]()
    {
        Nova::DatePicker("Date",&date,calendar,structureTheme);
        if(!calendar.Expanded)
        {
            auto a=ImGui::GetItemRectMin(),b=ImGui::GetItemRectMax();
            dateButton={(a.x+b.x)*.5f,(a.y+b.y)*.5f};
        }
    };
    test.Run(dateDraw);
    test.Click(dateDraw,dateButton.x,dateButton.y);
    CHECK(calendar.Expanded && calendar.Year==2024 && calendar.Month==2);
    const float calendarH=std::max(27.f,ImGui::GetTextLineHeight()+6.f);
    const float headerY=dateButton.y+17+ImGui::GetStyle().ItemSpacing.y+calendarH*.5f;
    test.Click(dateDraw,785,headerY);
    CHECK(calendar.Month==3 && date.Month==2 && date.Day==29);
    test.Click(dateDraw,15,headerY);
    CHECK(calendar.Month==2);
    // Thursday Feb 1, 2024: fourth column of first row.
    const float dayY=headerY+calendarH+4+ImGui::GetTextLineHeight()+4+4;
    test.Click(dateDraw,400,dayY);
    CHECK(!calendar.Expanded && date.Year==2024 && date.Month==2 && date.Day==1);

    calendar.Expanded=true; calendar.Year=2024; calendar.Month=12;
    test.Run(dateDraw);
    test.Click(dateDraw,785,headerY);
    CHECK(calendar.Year==2025 && calendar.Month==1 && date.Year==2024);
    test.Click(dateDraw,15,headerY);
    CHECK(calendar.Year==2024 && calendar.Month==12);
    calendar.Year=9999; calendar.Month=12;
    test.Run(dateDraw);
    test.Click(dateDraw,785,headerY);
    CHECK(calendar.Year==9999 && calendar.Month==12);
    calendar.Year=1; calendar.Month=1;
    test.Run(dateDraw);
    test.Click(dateDraw,15,headerY);
    CHECK(calendar.Year==1 && calendar.Month==1);
    ImGui::GetIO().AddKeyEvent(ImGuiMod_Shift,true);
    test.Click(dateDraw,785,headerY);
    ImGui::GetIO().AddKeyEvent(ImGuiMod_Shift,false);
    test.Run(dateDraw);
    CHECK(calendar.Year==2 && calendar.Month==1);

    Nova::CivilTime time{40,-3};
    auto timeDraw=[&](){Nova::TimePicker("Time",&time,structureTheme);};
    test.Run(timeDraw);
    CHECK(time.Hour==23 && time.Minute==0);
    test.Click(timeDraw,777,ImGui::GetTextLineHeightWithSpacing()*2+17);
    CHECK(time.Minute==1 && time.Hour==23);
    test.Run([&](){Nova::StatusBar("Ready","Test details",Nova::StatusTone::Success,structureTheme);CHECK(ImGui::GetItemRectSize().x>0);});

    // Collection widgets: texture-backed selection, page bounds, list actions,
    // rating, overlay cursor stability, reduced motion and both scrollbar axes.
    Nova::GalleryItem galleryItems[4];
    galleryItems[0].Label="Texture"; galleryItems[0].Texture=ImTextureID(1234);
    galleryItems[0].ImageSize={200,100};
    galleryItems[1].Label="Two"; galleryItems[2].Label="Three"; galleryItems[3].Label="Four";
    int gallerySelected=-1;
    auto galleryDraw=[&](){ Nova::ImageGallery("test-gallery",galleryItems,4,&gallerySelected,{},structureTheme); };
    test.Run(galleryDraw);
    bool drewTexture=false;
    for(int i=0;i<ImGui::GetDrawData()->CmdListsCount;++i)
        for(const auto& cmd:ImGui::GetDrawData()->CmdLists[i]->CmdBuffer)
            if(cmd.GetTexID()==ImTextureID(1234)) drewTexture=true;
    CHECK(drewTexture);
    test.Click(galleryDraw,90,35);
    CHECK(gallerySelected==0);
    test.Click(galleryDraw,510,35);
    CHECK(gallerySelected==2);
    gallerySelected=99;test.Run(galleryDraw);
    CHECK(gallerySelected==-1);
    Nova::GalleryOptions disabledGallery; disabledGallery.Enabled=false;
    test.Click([&](){Nova::ImageGallery("disabled-gallery",galleryItems,4,&gallerySelected,disabledGallery,structureTheme);},100,40);
    CHECK(gallerySelected==-1);

    int page=3,count=8;
    auto pagesDraw=[&](){ Nova::Pagination("test-pages",&page,count,structureTheme); };
    test.Run(pagesDraw);
    const float unit=std::max(30.f,ImGui::CalcTextSize("999").x+10.f);
    test.Click(pagesDraw,unit*.5f,15);
    CHECK(page==2);
    test.Click(pagesDraw,unit*.5f+4+unit,15);
    CHECK(page==0);
    test.Click(pagesDraw,9*(unit+4)+unit*.5f,15);
    CHECK(page==1);
    count=0;test.Run(pagesDraw);CHECK(page==-1);
    count=1000000;page=999999;test.Run(pagesDraw);CHECK(page==999999);

    bool fabPressed=false;ImVec2 fabCenter{};
    auto fabDraw=[&]()
    {
        ImGui::TextUnformatted("Content");
        const auto before=ImGui::GetCursorScreenPos();
        if(Nova::FloatingActionButton("test-fab",{}, {},structureTheme)) fabPressed=true;
        const auto after=ImGui::GetCursorScreenPos();
        CHECK(before.x==after.x && before.y==after.y);
        auto a=ImGui::GetItemRectMin(),b=ImGui::GetItemRectMax();fabCenter={(a.x+b.x)*.5f,(a.y+b.y)*.5f};
    };
    test.Run(fabDraw);
    CHECK(fabCenter.x>700&&fabCenter.y>600);
    test.Click(fabDraw,fabCenter.x,fabCenter.y);
    CHECK(fabPressed);

    std::vector<std::string> editable{"First","Second"};
    Nova::EditableListState listState; ImVec2 deleteCenter{};
    auto listDraw=[&]()
    {
        Nova::EditableList("test-list",editable,listState,{},structureTheme);
        auto a=ImGui::GetItemRectMin(),b=ImGui::GetItemRectMax();deleteCenter={(a.x+b.x)*.5f,(a.y+b.y)*.5f};
    };
    test.Run(listDraw);
    test.Click(listDraw,20,14);
    CHECK(listState.Selected==0 && std::strcmp(listState.Draft,"First")==0);
    std::strcpy(listState.Draft,"  Edited  ");
    test.Click(listDraw,20,deleteCenter.y);
    CHECK(editable[0]=="Edited");
    // Command positions are natural-width buttons: Save, New, Up, Down, Delete.
    const float gap=ImGui::GetStyle().ItemSpacing.x;
    const float down=ImGui::CalcTextSize("Save").x+24+gap+ImGui::CalcTextSize("New").x+24+gap+
                     ImGui::CalcTextSize("Up").x+24+gap+10;
    test.Click(listDraw,down,deleteCenter.y);
    CHECK(listState.Selected==1 && editable[1]=="Edited");
    test.Click(listDraw,deleteCenter.x,deleteCenter.y);
    CHECK(listState.Selected==-1 && editable.size()==1 && editable[0]=="Second");
    std::strcpy(listState.Draft,"Third");
    test.Click(listDraw,20,deleteCenter.y);
    CHECK(editable.size()==2 && editable[1]=="Third");
    std::strcpy(listState.Draft,"  ");
    test.Click(listDraw,20,deleteCenter.y);
    CHECK(editable[1]=="Third");

    editable[0]=std::string(200,'x');
    test.Run(listDraw);
    test.Click(listDraw,20,14);
    CHECK(listState.Selected==0 && std::strlen(listState.Draft)==127);
    test.Click(listDraw,20,deleteCenter.y);
    CHECK(editable[0].size()==200); // unchanged truncated draft is not destructive

    int stars=0;
    auto ratingDraw=[&](){Nova::Rating("##stars",&stars,5,true,structureTheme);};
    test.Run(ratingDraw);
    test.Click(ratingDraw,2*37+16,16);
    CHECK(stars==3);
    test.Click(ratingDraw,2*37+16,16);
    CHECK(stars==0);
    stars=100; test.Run(ratingDraw);CHECK(stars==5);

    Nova::SkeletonOptions skeleton; skeleton.Size={240,20};
    auto skeletonTheme=structureTheme;skeletonTheme.Animations.Enabled=true;
    test.Run([&](){Nova::Skeleton("skeleton",skeleton,skeletonTheme);});
    const int animatedVertices=ImGui::GetDrawData()->TotalVtxCount;
    skeletonTheme.Animations.Enabled=false;
    test.Run([&](){Nova::Skeleton("skeleton",skeleton,skeletonTheme);});
    CHECK(ImGui::GetDrawData()->TotalVtxCount<=animatedVertices);

    float offset=0;
    Nova::ScrollbarOptions scroll;scroll.Length=200;scroll.MinimumThumb=10;
    auto scrollDraw=[&](){Nova::Scrollbar("test-scroll",&offset,100,20,scroll,structureTheme);};
    test.Run(scrollDraw);
    test.Run(scrollDraw,6,20,1);
    test.Run(scrollDraw,6,100,1);
    test.Run(scrollDraw,6,100,0);
    CHECK(near(offset,40));
    test.Click(scrollDraw,6,190);
    CHECK(near(offset,80));
    ImGui::GetIO().AddKeyEvent(ImGuiKey_PageUp,true);
    test.Run(scrollDraw,6,190,0);
    ImGui::GetIO().AddKeyEvent(ImGuiKey_PageUp,false);
    test.Run(scrollDraw);
    CHECK(near(offset,60));
    scroll.Vertical=false;offset=0;
    test.Run(scrollDraw);
    test.Click(scrollDraw,100,6);
    CHECK(near(offset,40));
    scroll.Enabled=false;
    test.Click(scrollDraw,190,6);
    CHECK(near(offset,40));
    offset=999;
    test.Run([&](){Nova::Scrollbar("short-scroll",&offset,10,20,scroll,structureTheme);});
    CHECK(near(offset,0));

    // Images and icons: alignment, fit and UVs, native click behavior, disabled
    // controls, independent toggle symbols, and drawing all built-in painters.
    auto iconTheme=Nova::DefaultTheme();iconTheme.Animations.Enabled=false;
    Nova::ApplyTheme(iconTheme);
    const auto probeIcon=Nova::Icons::Image(Probe0,IM_COL32(50,90,120,255));
    Nova::ButtonOptions iconButton;iconButton.Size={180,40};iconButton.Image=probeIcon;iconButton.ImageSize=24;iconButton.ImageSpacing=10;
    int iconClicks=0;
    auto iconDraw=[&](){if(Nova::Button("Button text",iconButton,iconTheme)) ++iconClicks;};
    test.Run(iconDraw);
    const float leftX=probe[0].Position.x;
    CHECK(probe[0].Size==24 && probe[0].Tint==IM_COL32(50,90,120,255));
    iconButton.ImagePosition=Nova::IconPosition::Right;
    test.Run(iconDraw);
    CHECK(probe[0].Position.x>leftX+24);
    CHECK(probe[0].Position.x+24<=180);
    test.Click(iconDraw,160,20);CHECK(iconClicks==1);
    iconButton.Enabled=false;
    test.Click(iconDraw,160,20);CHECK(iconClicks==1);
    iconButton.Enabled=true;iconButton.Size={32,28};
    test.Run(iconDraw);CHECK(probe[0].Position.x>=0 && probe[0].Position.x+probe[0].Size<=32.1f);

    Nova::ButtonOptions iconOnly;iconOnly.Size={44,44};iconOnly.ImageSize=20;
    auto iconOnlyDraw=[&](){if(Nova::IconButton("tool",probeIcon,iconOnly,iconTheme,"Tool")) ++iconClicks;};
    test.Run(iconOnlyDraw);
    CHECK(near(probe[0].Position.x,12) && near(probe[0].Position.y,12));
    test.Click(iconOnlyDraw,22,22);CHECK(iconClicks==2);
    iconOnly.Enabled=false;test.Click(iconOnlyDraw,22,22);CHECK(iconClicks==2);

    const auto texture=Nova::TextureImage(ImTextureID(789),{200,100},{.1f,.2f},{.9f,.8f},IM_COL32(100,110,120,255));
    Nova::ImageOptions imageOptions;imageOptions.Size={100,100};
    auto imageDraw=[&](){Nova::Image(texture,imageOptions,iconTheme);};
    test.Run(imageDraw);
    auto inspectTexture=[&](float expectedW,float expectedH)
    {
        bool found=false;float minx=1e8f,miny=1e8f,maxx=-1e8f,maxy=-1e8f,minU=1e8f,maxU=-1e8f;
        for(int i=0;i<ImGui::GetDrawData()->CmdListsCount;++i)
        {
            const auto* list=ImGui::GetDrawData()->CmdLists[i];
            for(const auto& cmd:list->CmdBuffer) if(cmd.GetTexID()==ImTextureID(789))
            {
                found=true;
                for(unsigned j=0;j<cmd.ElemCount;++j)
                {
                    const auto& v=list->VtxBuffer[list->IdxBuffer[cmd.IdxOffset+j]+cmd.VtxOffset];
                    minx=std::min(minx,v.pos.x);miny=std::min(miny,v.pos.y);maxx=std::max(maxx,v.pos.x);maxy=std::max(maxy,v.pos.y);
                    minU=std::min(minU,v.uv.x);maxU=std::max(maxU,v.uv.x);
                    CHECK(v.col==IM_COL32(100,110,120,255));
                }
            }
        }
        CHECK(found && near(maxx-minx,expectedW) && near(maxy-miny,expectedH));
        CHECK(near(minU,.1f) && near(maxU,.9f));
    };
    inspectTexture(100,50);
    imageOptions.PreserveAspect=false;test.Run(imageDraw);inspectTexture(100,100);
    imageOptions.PreserveAspect=true;imageOptions.Size={120,0};test.Run(imageDraw);inspectTexture(120,60);
    Nova::ButtonOptions pictureButton;pictureButton.Size={120,80};pictureButton.HorizontalPadding=8;
    auto pictureDraw=[&](){if(Nova::ImageButton("picture",texture,pictureButton,iconTheme)) ++iconClicks;};
    test.Run(pictureDraw);inspectTexture(104,52);
    test.Click(pictureDraw,60,40);CHECK(iconClicks==3);

    bool iconToggle=false;
    Nova::ToggleOptions toggleIcons;toggleIcons.Width=58;toggleIcons.Height=30;
    toggleIcons.Image=probeIcon;toggleIcons.OnImage=Nova::Icons::Image(Probe1);toggleIcons.OffImage=Nova::Icons::Image(Probe2);
    auto toggleDraw=[&](){Nova::Toggle("Sound",&iconToggle,toggleIcons,iconTheme);};
    test.Run(toggleDraw);
    CHECK(probe[2].Calls>0&&probe[2].Size>0);
    const auto offCenter=probe[2].Position.x+probe[2].Size*.5f;
    const auto labelLeft=probe[0].Position.x;
    test.Click(toggleDraw,5,15);
    CHECK(iconToggle && probe[1].Calls>0);
    CHECK(probe[1].Position.x+probe[1].Size*.5f>offCenter);
    toggleIcons.ImagePosition=Nova::IconPosition::Right;
    test.Run(toggleDraw);CHECK(probe[0].Position.x>labelLeft);
    toggleIcons.Enabled=false;test.Click(toggleDraw,5,15);CHECK(iconToggle);
    toggleIcons.Enabled=true;toggleIcons.LabelOnRight=true;
    test.Run(toggleDraw);CHECK(probe[0].Position.x>58);
    toggleIcons.ShowLabel=false;test.Run(toggleDraw);CHECK(probe[0].Position.x>58);

    // Every theme's thumb stays within its switch; icons have positive geometry.
    for(auto theme:{Nova::DefaultTheme(),Nova::EclipseOrbitTheme(),Nova::NebulaTheme(),Nova::VanguardTheme(),Nova::MonoTheme(),Nova::EmberTheme(),Nova::SlateTheme()})
    {
        theme.Animations.Enabled=false;Nova::ApplyTheme(theme);
        auto draw=[&](){Nova::Toggle("themed",&iconToggle,toggleIcons,theme);};
        test.Run(draw);CHECK(probe[1].Size>0 && probe[1].Position.x>=0 && probe[1].Position.x+probe[1].Size<=58);
    }
    auto monoIcons=Nova::MonoTheme();monoIcons.Animations.Enabled=false;
    Nova::ApplyTheme(monoIcons);iconToggle=true;
    test.Run([&](){Nova::Toggle("mono-contrast",&iconToggle,toggleIcons,monoIcons);});
    CHECK((probe[1].Tint&~IM_COL32_A_MASK)==(IM_COL32_WHITE&~IM_COL32_A_MASK));
    iconToggle=false;
    test.Run([&](){Nova::Toggle("mono-contrast",&iconToggle,toggleIcons,monoIcons);});
    CHECK((probe[2].Tint&~IM_COL32_A_MASK)==0);
    toggleIcons.AutoThumbTint=false;toggleIcons.OffImage.Tint=IM_COL32(19,31,61,255);
    test.Run([&](){Nova::Toggle("mono-contrast",&iconToggle,toggleIcons,monoIcons);});
    CHECK(probe[2].Tint==IM_COL32(19,31,61,255));
    const Nova::Icons::Painter builtins[]={Nova::Icons::Settings,Nova::Icons::Folder,Nova::Icons::Save,Nova::Icons::Trash,
        Nova::Icons::ArrowRight,Nova::Icons::ArrowLeft,Nova::Icons::Download,Nova::Icons::Volume,Nova::Icons::VolumeOff,
        Nova::Icons::Moon,Nova::Icons::Sun,Nova::Icons::Eye,Nova::Icons::Lock,Nova::Icons::Picture,Nova::Icons::Heart,
        Nova::Icons::Star,Nova::Icons::Refresh,Nova::Icons::Info,Nova::Icons::Bell,Nova::Icons::Bolt};
    test.Run([&](){for(auto painter:builtins){Nova::Image(Nova::Icons::Image(painter),{{24,24}},iconTheme);ImGui::SameLine();}});
    CHECK(ImGui::GetDrawData()->TotalVtxCount>0);

    // ListView: full-row hit targets, stable literal keys, sorting, disabled rows,
    // vector icon placement and large-list virtualization.
    Nova::ListViewColumn lvCols[]={{"Name",0},{"Type",100},{"Size",80}};
    const char* lvCells[][3]={{"Untitled###literal.ahk","Script","17 KB"},{"A very long filename that should truncate safely.txt","Document","1 KB"},{"Disabled","Folder","-"}};
    Nova::ListViewRow lvRows[]={{"first###id",lvCells[0],3,Nova::Icon{{},{},{},Probe0},true},
                              {"second###id",lvCells[1],3,{},true},{"disabled",lvCells[2],3,{},false}};
    Nova::ListViewState lvState{0,false};Nova::ListViewOptions lvOpts;lvOpts.Height=180;
    Nova::ListViewResult lvResult;std::string lvSelected;int lvClicked=-1,lvActivated=-1;bool sortChanged=false;
    auto lvTheme=Nova::NebulaTheme();lvTheme.Animations.Enabled=false;Nova::ApplyTheme(lvTheme);
    auto drawList=[&](){
        lvResult=Nova::ListView("test-list",lvCols,3,lvRows,3,lvSelected.c_str(),lvState,lvOpts,lvTheme);
        if(lvResult.Clicked>=0){lvClicked=lvResult.Clicked;lvSelected=lvRows[lvClicked].Key;}
        if(lvResult.Activated>=0)lvActivated=lvResult.Activated;
        sortChanged|=lvResult.SortChanged;
    };
    probe[0]={};
    test.Run(drawList);test.Run(drawList);
    CHECK(probe[0].Calls>0&&probe[0].Position.x>=7&&probe[0].Size<=16.01f);
    const auto iconPosition=probe[0].Position;
    // Click the right-hand size column rather than the filename.
    test.Click(drawList,740,iconPosition.y+8);
    CHECK(lvClicked==0&&lvSelected=="first###id");
    for(int frame=0;frame<24;++frame)test.Run(drawList);
    lvActivated=-1;
    test.Click(drawList,740,iconPosition.y+8);
    test.Click(drawList,740,iconPosition.y+8);
    CHECK(lvActivated==0);
    test.Click(drawList,740,iconPosition.y+8+2*(33+4));
    CHECK(lvClicked==0&&lvSelected=="first###id");
    test.Click(drawList,750,iconPosition.y-22);
    CHECK(sortChanged&&lvState.SortColumn==2&&!lvState.Descending);
    sortChanged=false;test.Click(drawList,750,iconPosition.y-22);
    CHECK(sortChanged&&lvState.Descending);
    // Disabled whole list cannot click or activate.
    lvOpts.Enabled=false;lvClicked=-1;lvActivated=-1;
    test.Click(drawList,740,iconPosition.y+8);
    CHECK(lvClicked==-1&&lvActivated==-1);
    lvOpts.Enabled=true;
    std::vector<Nova::ListViewRow> many(10000,lvRows[0]);
    std::vector<std::string> manyKeys(many.size());
    for(std::size_t i=0;i<many.size();++i){manyKeys[i]=std::to_string(i);many[i].Key=manyKeys[i].c_str();}
    probe[0]={};
    test.Run([&](){Nova::ListView("large-list",lvCols,3,many.data(),static_cast<int>(many.size()),nullptr,lvState,lvOpts,lvTheme);});
    CHECK(probe[0].Calls<30);
    test.Run([&](){Nova::ListView("empty-list",lvCols,3,nullptr,0,nullptr,lvState,lvOpts,lvTheme);});
    CHECK(ImGui::GetDrawData()->TotalVtxCount>0);
    // Tiny and scaled layouts must not assert or run unbounded.
    auto scaled=lvTheme;scaled.Scale=1.5f;
    test.Run([&](){ImGui::BeginChild("narrow-list",{120,130});Nova::ListView("narrow",lvCols,3,lvRows,3,nullptr,lvState,lvOpts,scaled);ImGui::EndChild();});

    Showcase showcase;
    for (auto theme:{Nova::DefaultTheme(),Nova::EclipseOrbitTheme(),Nova::NebulaTheme(),Nova::VanguardTheme(),Nova::MonoTheme(),Nova::EmberTheme(),Nova::SlateTheme()})
    for (auto orientation:{Nova::TabOrientation::Horizontal,Nova::TabOrientation::Vertical})
    for (int page=0;page<Showcase::PageCount;++page)
    {
        showcase.Theme=theme;
        Nova::ApplyTheme(theme);
        showcase.Orientation=orientation;
        showcase.Selected=page;
        ImGui::NewFrame();
        showcase.Draw(ImGui::GetIO().DisplaySize,false);
        ImGui::Render();
        CHECK(ImGui::GetDrawData()->TotalVtxCount>0);
    }

    // The renderer-facing transform changes both vertices and clipping coordinates.
    test.Run([](){ Nova::Button("Presentation sample"); });
    auto* data=ImGui::GetDrawData();
    CHECK(data->CmdListsCount>0);
    auto* list=data->CmdLists[0];
    CHECK(list->VtxBuffer.Size>0 && list->CmdBuffer.Size>0);
    const auto vertex=list->VtxBuffer[0];
    const auto clip=list->CmdBuffer[0].ClipRect;
    const float centerX=data->DisplayPos.x+data->DisplaySize.x*.5f;
    Nova::ApplyPresentation(data,Nova::PresentationFrame{.5f,.96f,false});
    CHECK(near(list->VtxBuffer[0].pos.x,centerX+(vertex.pos.x-centerX)*.96f));
    CHECK(near(list->CmdBuffer[0].ClipRect.x,centerX+(clip.x-centerX)*.96f));
    const int alpha=(vertex.col>>IM_COL32_A_SHIFT)&255;
    const int newAlpha=(list->VtxBuffer[0].col>>IM_COL32_A_SHIFT)&255;
    CHECK(std::abs(newAlpha-int(alpha*.5f+.5f))<=1);

    std::printf("Nova UI: %d checks passed.\n",checks);
}
