#include "showcase.hpp"
#include <algorithm>
#include <cstring>
#include <cstdio>

// Original procedural sample art, no platform-specific texture upload is needed.
static void GallerySample(ImDrawList* d,ImVec2 a,ImVec2 b,int i)
{
    const ImU32 sky[][2]={{IM_COL32(19,24,49,255),IM_COL32(106,64,126,255)},
        {IM_COL32(16,54,76,255),IM_COL32(95,167,174,255)},
        {IM_COL32(46,27,42,255),IM_COL32(183,83,50,255)},
        {IM_COL32(15,21,35,255),IM_COL32(55,69,117,255)}};
    const ImU32 accent[]={IM_COL32(233,163,199,255),IM_COL32(198,240,235,255),IM_COL32(255,195,112,255),IM_COL32(155,183,250,255)};
    const ImU32 front[]={IM_COL32(28,30,55,255),IM_COL32(24,62,82,255),IM_COL32(66,32,41,255),IM_COL32(24,32,56,255)};
    const int k=i%4, variant=i/4;
    auto p=[&](float x,float y){return ImVec2(a.x+(b.x-a.x)*x,a.y+(b.y-a.y)*y);};
    d->AddRectFilledMultiColor(a,b,sky[k][0],sky[k][0],sky[k][1],sky[k][1]);
    const float r=(b.y-a.y)*(.18f+.025f*k);
    d->AddCircleFilled(p(.70f-variant*.16f,.31f+variant*.08f),r,accent[k],24);
    if(k==3)
    {
        for(int j=0;j<12;++j) d->AddCircleFilled(p(.05f+float((j*37)%86)/100,.04f+float((j*13)%80)/100),.9f,accent[k]);
        d->AddEllipse(p(.70f-variant*.16f,.31f+variant*.08f),{r*1.65f,r*.42f},accent[k],-.31f,32,1.2f);
    }
    else
    {
        d->AddTriangleFilled(p(0,1),p(.31f+variant*.08f,.30f-variant*.035f),p(.64f,1),front[k]);
        d->AddTriangleFilled(p(.29f,1),p(.66f,.49f),p(1,1),front[k]);
        d->AddTriangleFilled(p(.22f,.52f),p(.31f+variant*.08f,.30f-variant*.035f),p(.39f,.48f),accent[k]);
        d->AddQuadFilled(p(0,.84f),p(.42f,.77f),p(1,.90f),p(1,1),front[k]);
    }
}

static void GallerySample2(ImDrawList* d,ImVec2 a,ImVec2 b,int i){GallerySample(d,a,b,i+4);}
static void GallerySample3(ImDrawList* d,ImVec2 a,ImVec2 b,int i){GallerySample(d,a,b,i+8);}

// The demo's custom raster is stored in the ImGui-owned atlas, avoiding
// backend-specific lifetime management. UVs are retrieved from the live atlas.
void Showcase::InitializeImagePreview()
{
    auto* atlas=ImGui::GetIO().Fonts;
    if(ImageRect>=0||!atlas) return;
    ImFontAtlasRect rect;
    atlas->TexPixelsUseColors=true;
    ImageRect=atlas->AddCustomRect(96,64,&rect);
    if(ImageRect<0||!atlas->TexData||atlas->TexData->Format!=ImTextureFormat_RGBA32) {ImageRect=-1;return;}
    for(int y=0;y<64;++y) for(int x=0;x<96;++x)
    {
        const float u=float(x)/95.f,v=float(y)/63.f;
        unsigned char* pixel=static_cast<unsigned char*>(atlas->TexData->GetPixelsAt(rect.x+x,rect.y+y));
        const float light=std::max(0.f,1.f-std::hypot(u-.64f,v-.32f)*1.6f);
        const bool mountain=v>.44f+std::fabs(u-.35f)*.92f || v>.60f+std::fabs(u-.76f)*.75f;
        pixel[0]=static_cast<unsigned char>(mountain?20+28*v:26+55*light+24*v);
        pixel[1]=static_cast<unsigned char>(mountain?37+28*v:38+110*light);
        pixel[2]=static_cast<unsigned char>(mountain?62+35*v:70+115*light);
        if(std::hypot(u-.64f,(v-.32f)*.667f)<.105f){pixel[0]=178;pixel[1]=231;pixel[2]=255;}
        pixel[3]=255;
    }
}
static void PreviewPainter(ImDrawList* d,ImVec2 p,float size,ImU32 tint)
{
    GallerySample(d,p,{p.x+size,p.y+size},1);
    (void)tint;
}
Nova::Icon Showcase::PreviewImage() const
{
    auto* atlas=ImGui::GetIO().Fonts;ImFontAtlasRect r;
    if(ImageRect>=0&&atlas->GetCustomRect(ImageRect,&r))
        return Nova::TextureImage(atlas->TexRef,{float(r.w),float(r.h)},r.uv0,r.uv1);
    return Nova::Icons::Image(PreviewPainter);
}

Showcase::Showcase()
{
    Theme = Nova::SlateTheme();
    Title.Title = "Nova UI";
    Title.CenterTitle = true;
    Title.ShowIcon = true;
    Motion.At(3.0, 1.0f);
    Clock.Play();
}

Nova::TitleBarResult Showcase::Draw(ImVec2 clientSize, bool maximized)
{
    auto& t = Theme;
    auto px = [&](float n) { return n * t.Scale; };
    const bool orbit = t.Visual!=Nova::VisualStyle::Classic;
    const bool nebula = t.Visual==Nova::VisualStyle::Nebula;
    const bool vanguard = t.Visual==Nova::VisualStyle::Vanguard;
    const bool mono = t.Visual==Nova::VisualStyle::Mono;
    const bool ember = t.Visual==Nova::VisualStyle::Ember;
    const bool slate = t.Visual==Nova::VisualStyle::Slate;
    Title.Maximized = maximized;
    Title.Height = slate?44.f:ember?40.f:mono?46.f:orbit?52.f:38.f;
    Title.ButtonDiameter = orbit?21.f:13.f;
    ImGui::SetNextWindowPos(ImVec2(0,0));
    ImGui::SetNextWindowSize(clientSize);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding,ImVec2(0,0));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding,0);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize,0);
    ImGui::Begin("##NovaHost",nullptr,ImGuiWindowFlags_NoDecoration|ImGuiWindowFlags_NoMove|
                 ImGuiWindowFlags_NoSavedSettings|ImGuiWindowFlags_NoScrollbar|ImGuiWindowFlags_NoScrollWithMouse);
    Nova::DrawAtmosphere(t);
    // Keep the caption and dock in the non-scrolling area.
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing,ImVec2(ImGui::GetStyle().ItemSpacing.x,0));
    Nova::TitleBarResult result = Nova::TitleBar("caption",Title,t);
    Nova::TabItem tabs[] = {{"General"},{"Inputs"},{"Appearance"},{"Title bar"},{"Widgets"},{"Effects"},{"Tools"},{"Structure"},{"Studio"},{"Forms"},{"Gallery"},{"Icons"}};
    if (nebula || vanguard || ember || slate)
    {
        const Nova::Icons::Painter icons[]={Nova::Icons::Home,Nova::Icons::Type,Nova::Icons::Sliders,Nova::Icons::Minus,Nova::Icons::Grid,Nova::Icons::Pulse,Nova::Icons::Search,Nova::Icons::Grid,Nova::Icons::Pulse,Nova::Icons::Type,Nova::Icons::Grid,Nova::Icons::Picture};
        for(int i=0;i<PageCount;++i)
            tabs[i].Image=Nova::Icons::Image(icons[i],ImGui::ColorConvertFloat4ToU32(t.Muted));
    }
    Nova::TabOptions options;
    options.Orientation = Orientation;
    if (options.Orientation==Nova::TabOrientation::Horizontal)
    {
        options.Dock = true;
        options.CenterDock = true;
        options.StretchDock = true;
        options.Width = (result.Max.x-result.Min.x)/t.Scale-40.0f;
        if (options.Width < 1.0f) options.Width = 1.0f;
        options.EqualWidth = false;
        options.ShowIcons = !(nebula || vanguard || ember || slate) || clientSize.x/t.Scale>=1380.f;
        options.Height = ember?29.f:orbit?34.f:26.f;
        options.Spacing = 4.0f;
        options.SlideSelection = vanguard || mono || ember || slate;
        ImGui::SetCursorScreenPos(ImVec2(result.Min.x,result.Max.y+px(ember?6:10)));
        Nova::Tabs("navigation",tabs,PageCount,&Selected,options,t);
    }
    ImGui::PopStyleVar(4);
    // Only page content scrolls. Horizontal navigation remains pinned at the top.
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding,ImVec2(px(ember?14:mono?28:20),px(ember?10:mono?22:16)));
    ImGui::BeginChild("##workspace",ImVec2(0,0),ImGuiChildFlags_AlwaysUseWindowPadding);
    ImGui::PopStyleVar();
    if (options.Orientation==Nova::TabOrientation::Vertical)
    {
        options.StretchDock = true;
        options.SlideSelection = vanguard || mono || ember || slate;
        if(orbit) options.Height=slate?34.f:ember?31.f:38.f;
        Nova::Tabs("navigation",tabs,PageCount,&Selected,options,t);
        ImGui::SameLine();
        ImGui::BeginChild("##page",ImVec2(0,0));
    }

    Nova::BeginTabContent("page-fade",Selected,t);
    Nova::ToggleOptions toggle;
    toggle.AlignRight = true;
    if(ember || slate) { toggle.Height=20; toggle.Width=36; }
    if (Selected==0)
    {
        if (orbit)
        {
            Nova::LayoutOptions layout;
            layout.MinColumnWidth=280;
            if(mono) layout.Gap={42,24};
            else if(ember) layout.Gap={12,10};
            if (Nova::BeginColumns("general-grid",2,layout,t))
            {
                if (Nova::BeginCard("Preferences",t))
                {
                    Nova::Toggle("Enable feature",&Enabled,toggle,t);
                    Nova::Toggle("Automatic updates",&Automatic,toggle,t);
                    if (Nova::Toggle("Smooth animations",&Smooth,toggle,t)) t.Animations.Enabled=Smooth;
                    Nova::ToggleOptions unavailable=toggle; unavailable.Enabled=false;
                    bool off=false; Nova::Toggle("Unavailable option",&off,unavailable,t);
                }
                Nova::EndCard();
                Nova::NextColumn();
                if (Nova::BeginCard("Playback",t))
                {
                    Nova::SliderOptions classic; classic.Format="%.0f%%";
                    Nova::SliderFloat("Volume",&Volume,0,100,classic,t);
                    Nova::SliderOptions integrated;
                    integrated.Style=Nova::SliderStyle::Integrated; integrated.Format="%.2fx"; integrated.Step=.05f;
                    Nova::SliderFloat("Speed",&Speed,.25f,5.f,integrated,t);
                }
                Nova::EndCard();
                Nova::EndColumns();
            }
            Nova::ButtonOptions primary; primary.Accent=true; primary.Size=ember?ImVec2(108,34):ImVec2(130,40);
            if (Nova::Button("Apply",primary,t)) ++Saves;
            ImGui::SameLine();
            if (Nova::Button("Reset",{},t))
            {
                Volume=65; Speed=1.5f; Enabled=true; Automatic=false; Smooth=true;
                t.Animations.Enabled=true; t.AnimationSeconds=-1.f; Saves=0;
            }
            ImGui::SameLine();
            Nova::ButtonOptions disabled; disabled.Enabled=false; Nova::Button("Disabled",disabled,t);
        }
        else
        {
        Nova::Toggle("Enable feature",&Enabled,toggle,t);
        Nova::Toggle("Automatic updates",&Automatic,toggle,t);
        if (Nova::Toggle("Smooth animations",&Smooth,toggle,t))
            t.Animations.Enabled = Smooth;
        Nova::ToggleOptions unavailable = toggle;
        unavailable.Enabled = false;
        bool off = false;
        Nova::Toggle("Unavailable option",&off,unavailable,t);
        ImGui::Spacing();
        ImGui::Separator();
        Nova::SliderOptions classic;
        classic.Format = "%.1f%%";
        Nova::SliderFloat("Volume",&Volume,0,100,classic,t);
        Nova::SliderOptions integrated;
        integrated.Style = Nova::SliderStyle::Integrated;
        integrated.Format = "%.2fx";
        integrated.Step = .05f;
        Nova::SliderFloat("Speed",&Speed,.25f,5.f,integrated,t);
        ImGui::Spacing();
        Nova::ButtonOptions primary;
        primary.Accent = true;
        primary.Size = ImVec2(120,36);
        if (Nova::Button("Apply",primary,t)) ++Saves;
        ImGui::SameLine();
        if (Nova::Button("Reset",{},t))
        {
            Volume=65; Speed=1.5f; Enabled=true; Automatic=false; Smooth=true;
            t.Animations.Enabled=true; t.AnimationSeconds=-1.0f; Saves=0;
        }
        ImGui::SameLine();
        Nova::ButtonOptions disabled; disabled.Enabled=false;
        Nova::Button("Disabled",disabled,t);
        }
    }
    else if (Selected==1)
    {
        Nova::TextBox("Username",Username,sizeof(Username),{},t);
        Nova::TextBoxOptions search;
        search.Placeholder = "Search...";
        search.ClearButton = true;
        Nova::TextBox("Search",Search,sizeof(Search),search,t);
        Nova::TextBoxOptions description;
        description.Mode = Nova::TextMode::MultiLine;
        description.Placeholder = "Description...";
        description.Height = 100;
        Nova::TextBox("Description",Description,sizeof(Description),description,t);
        Nova::TextBoxOptions password;
        password.Mode = Nova::TextMode::Password;
        password.Placeholder = "Password...";
        Nova::TextBox("Password",Password,sizeof(Password),password,t);
    }
    else if (Selected==2)
    {
        const bool compact=ImGui::GetContentRegionAvail().x/t.Scale<800.f;
        const char* styles[]={"Classic",compact?"Orbit":"Eclipse / Orbit","Nebula","Vanguard","Mono","Ember","Slate"};
        int style=static_cast<int>(t.Visual);
        bool styleChanged=false;
        if(ImGui::GetContentRegionAvail().x/t.Scale<600.f)
        {
            ImGui::SetNextItemWidth(-1);
            styleChanged=ImGui::Combo("##theme style",&style,styles,7);
        }
        else styleChanged=Nova::Segmented("theme style",styles,7,&style,t);
        if (styleChanged)
        {
            const float scale=t.Scale;
            t=Nova::ThemeForStyle(static_cast<Nova::VisualStyle>(style));
            t.Scale=scale; Smooth=true; RequestThemeApply=true;
        }
        bool vertical = Orientation==Nova::TabOrientation::Vertical;
        if (Nova::Toggle("Vertical navigation",&vertical,toggle,t))
            Orientation = vertical ? Nova::TabOrientation::Vertical : Nova::TabOrientation::Horizontal;
        Nova::Toggle("Startup animation",&t.Animations.Startup.Enabled,toggle,t);
        Nova::Toggle("Animate close",&t.Animations.Startup.ReverseOnClose,toggle,t);
        if (Nova::Button("Replay startup",{},t))
            RequestStartupReplay=true;
        Nova::SliderOptions slider; slider.Step=1; slider.Format="%.0f px";
        if (Nova::SliderFloat("Corner radius",&t.Rounding,0,28,slider,t))
            RequestThemeApply = true;
        if (Nova::ColorPicker("Accent color",&t.Accent,{},t))
            RequestThemeApply=true;
        if (Nova::Button("Restore default theme",{},t))
        {
            const float scale=t.Scale;
            t=Nova::ThemeForStyle(t.Visual); t.Scale=scale;
            Smooth=true; RequestThemeApply=true;
        }
    }
    else if (Selected==3)
    {
        Nova::Toggle("Show minimize",&Title.ShowMinimize,toggle,t);
        Nova::Toggle("Show maximize",&Title.ShowMaximize,toggle,t);
        Nova::Toggle("Show close",&Title.ShowClose,toggle,t);
        Nova::Toggle("Centered title",&Title.CenterTitle,toggle,t);
        Nova::Toggle("Application icon",&Title.ShowIcon,toggle,t);
        if (Nova::Button("Reset title bar",{},t))
        {
            Title = Nova::TitleBarConfig{};
            Title.Title = "Nova UI"; Title.ShowIcon = true; Title.CenterTitle = true;
        }
    }

    else if (Selected==4)
    {
        const char* modes[] = {"Automatic", "Quality", "Balanced", "Performance"};
        Nova::LayoutOptions layout;
        layout.MinColumnWidth = 240;
        if(mono) layout.Gap={42,24};
            else if(ember) layout.Gap={12,10};
        if (Nova::BeginColumns("widget-grid",2,layout,t))
        {
            if (Nova::BeginCard("Selection",t))
            {
                Nova::SearchDropdown("Mode",modes,4,&Choice,Dropdown,t);
                Nova::MultiSelect("Layers",modes,4,Layers,&MultiSearch,t);
                const char* sizes[] = {"Small","Medium","Large"};
                Nova::Segmented("size",sizes,3,&Segment,t);
                Nova::Checkbox("Enable preview",&Check,t);
            }
            Nova::EndCard();
            Nova::NextColumn();
            if (Nova::BeginCard("Adjustments",t))
            {
                Nova::RangeSlider("Range",&Low,&High,0,100,t);
                Nova::Knob("Gain",&Gain,0,100,78,t);
                ImGui::SameLine();
                Nova::VerticalSlider("Level",&Level,0,1,78,t);
            }
            Nova::EndCard();
            Nova::EndColumns();
        }
        if (Nova::BeginCollapsibleCard("Indicators",&Expanded,155,t))
        {
            Nova::ProgressBar("Progress",Gain/100.0f,{},t);
            float samples[] = {.25f,.42f,.31f,.68f,.53f,.76f,.58f,.91f,.72f};
            Nova::MiniGraph("signal",samples,9,0,1,52,t);
            Nova::Loading(Nova::Indicator::Spinner,20,t);
            ImGui::SameLine();
            Nova::Loading(Nova::Indicator::Dots,20,t);
            ImGui::SameLine();
            Nova::Badge("Ready",ImVec4(.25f,.8f,.55f,1),t);
            Nova::EndCollapsibleCard();
        }
        if (Nova::Button("Open confirmation",{},t)) Confirm.Open();
        Nova::Tooltip("Try an animated confirmation dialog",t);
        if (Nova::BeginContextMenu("widget-context",t))
        {
            if (ImGui::MenuItem("Reset range")) { Low=25; High=75; }
            Nova::EndContextMenu();
        }
        if (Nova::ConfirmDialog("Confirm action","Apply these demo settings?",Confirm,t)==Nova::Decision::Confirmed)
            Nova::Log::Success("Settings applied",true);
    }
    else if (Selected==5)
    {
        if (t.Animations.Enabled) Clock.Advance(ImGui::GetIO().DeltaTime);
        float phase = Clock.Sample(Motion);
        ImGui::TextUnformatted("Effects Studio");
        ImGui::TextDisabled("Live draw-list effects");
        const auto p = ImGui::GetCursorScreenPos();
        const float w = ImGui::GetContentRegionAvail().x;
        const float h = px(240);
        auto* dl = ImGui::GetWindowDrawList();
        const ImVec2 end{p.x+w,p.y+h};
        dl->AddRectFilled(p,end,mono?IM_COL32(20,20,20,255):nebula?IM_COL32(11,13,18,255):IM_COL32(12,17,25,255),px(vanguard?4:12));
        dl->PushClipRect(p,end,true);
        Nova::Effects::Canvas fx(dl);
        const ImU32 teal=(nebula||vanguard||mono||ember||slate)?ImGui::ColorConvertFloat4ToU32(t.Accent):IM_COL32(66,220,214,220);
        const ImVec2 a{p.x+w*.18f,p.y+h*.62f}, b{p.x+w*.82f,p.y+h*.38f};
        if (FxGradient) fx.RadialGradient({p.x+w*.5f,p.y+h*.5f},px(125),ember?IM_COL32(180,55,65,75):mono?IM_COL32(160,160,160,65):nebula?IM_COL32(95,75,180,90):IM_COL32(35,115,140,110),IM_COL32(35,115,140,0));
        if (FxShadow) fx.SoftShadow({a.x-px(21),a.y-px(21)},{a.x+px(21),a.y+px(21)},IM_COL32(0,0,0,200),px(15),{0,7},px(15));
        if (FxGlow) { fx.GlowLine(a,b,teal,px(14),px(2)); fx.Glow(a,px(42),teal); fx.Glow(b,px(42),teal); }
        dl->AddLine(a,b,teal,px(2));
        if (FxDash) fx.MarchingLine({a.x,p.y+h*.82f},{b.x,p.y+h*.82f},teal,phase*4,px(9),px(6),px(2));
        if (FxPulse) fx.PulseRing(b,px(55),teal,phase,px(2));
        dl->AddCircleFilled(a,px(7),IM_COL32(230,255,255,255));
        dl->AddCircleFilled(b,px(7),IM_COL32(230,255,255,255));
        dl->PopClipRect();
        ImGui::Dummy({w,h});
        Nova::Toggle("Glow",&FxGlow,toggle,t);
        Nova::Toggle("Radial gradient",&FxGradient,toggle,t);
        Nova::Toggle("Pulse ring",&FxPulse,toggle,t);
        Nova::Toggle("Soft shadow",&FxShadow,toggle,t);
        Nova::Toggle("Moving dashed line",&FxDash,toggle,t);
        if (Nova::Button(Clock.Playing()?"Pause timeline":"Play timeline",{},t))
        { if (Clock.Playing()) Clock.Pause(); else Clock.Play(); }
        ImGui::SameLine();
        if (Nova::Button("All off",{},t)) FxGlow=FxGradient=FxPulse=FxShadow=FxDash=false;
    }
    else if (Selected==6)
    {
        if (!Logged) { Nova::Log::Info("Nova UI initialized"); Nova::Log::Success("Component showcase ready"); Logged=true; }
        ImGui::TextUnformatted("Notifications and console");
        if (Nova::Button("Info",{},t)) Nova::Log::Info("An information message",true);
        ImGui::SameLine();
        if (Nova::Button("Success",{},t)) Nova::Log::Success("Operation completed",true);
        ImGui::SameLine();
        if (Nova::Button("Clear log",{},t)) Nova::Log::Clear();
        ConsoleView.height = px(230);
        Nova::Console("Event log",ConsoleView);
        ImGui::Spacing();
        ImGui::TextUnformatted("Vector icons");
        const Nova::Icons::Painter icons[] = {Nova::Icons::Search,Nova::Icons::Check,Nova::Icons::Plus,Nova::Icons::Play,Nova::Icons::Pause,Nova::Icons::Home};
        for (auto icon:icons) { Nova::Icons::Show(icon,24); ImGui::SameLine(); }
        ImGui::NewLine();
        Nova::Keybind("Notification hotkey",DemoKey);
        if (!Nova::IsBindingKey() && DemoKey!=ImGuiKey_None && ImGui::IsKeyPressed(DemoKey,false))
            Nova::Log::Info("Demo hotkey pressed",true);
    }
    else if (Selected==7)
    {
        ImGui::TextUnformatted("Asset browser");
        const char* data[][3]={{"Atlas.png","Texture","12 KB"},{"Background.png","Texture","8 MB"},
            {"Project notes with a very long filename.md","Document","4 KB"},{"Preset A.json","Profile","3 KB"},
            {"UI glyphs","Folder","-"},{"Default.json","Profile","1 KB"}};
        const char* keys[]={"atlas","background","notes","preset","glyphs","default"};
        const Nova::Icons::Painter icons[]={Nova::Icons::Picture,Nova::Icons::Picture,Nova::Icons::Type,
            Nova::Icons::Settings,Nova::Icons::Folder,Nova::Icons::Settings};
        const int sizes[]={12,8192,4,3,0,1};
        int order[]={0,1,2,3,4,5};
        std::stable_sort(std::begin(order),std::end(order),[&](int a,int b)
        {
            int cmp=ResourceSort.SortColumn==2?(sizes[a]>sizes[b])-(sizes[a]<sizes[b]):
                std::strcmp(data[a][ResourceSort.SortColumn==1?1:0],data[b][ResourceSort.SortColumn==1?1:0]);
            return ResourceSort.Descending?cmp>0:cmp<0;
        });
        Nova::ListViewRow listRows[6];
        for(int i=0;i<6;++i)
        {
            int j=order[i];
            listRows[i]={keys[j],data[j],3,Nova::Icons::Image(icons[j],j==4?IM_COL32(232,184,105,255):ImGui::ColorConvertFloat4ToU32(t.Muted)),true};
        }
        const Nova::ListViewColumn listCols[]={{"Name",0},{"Type",100},{"Size",80}};
        Nova::ListViewOptions listOptions;listOptions.Height=282;
        const auto listResult=Nova::ListView("asset-list",listCols,3,listRows,6,ResourceSelected.c_str(),ResourceSort,listOptions,t);
        if(listResult.Clicked>=0)ResourceSelected=listRows[listResult.Clicked].Key;
        if(listResult.Activated>=0)ResourceAction=std::string("Opened ")+listRows[listResult.Activated].Cells[0];
        if(!ResourceAction.empty())ImGui::TextUnformatted(ResourceAction.c_str());
        Nova::SplitOptions split;
        split.Size={0,284}; split.MinimumFirst=150; split.MinimumSecond=240;
        Nova::SplitPanel("asset-workspace",&SplitRatio,[&]()
        {
            ImGui::TextUnformatted("Workspace");
            ImGui::Separator();
            Nova::TreeOptions root; root.Height=182;
            if(Nova::BeginTreeNode("Project",&TreeWorkspace,root,t))
            {
                if(Nova::TreeLeaf("Dashboard",TreeSelected==0,t)) TreeSelected=0;
                Nova::TreeOptions nested; nested.Height=62;
                if(Nova::BeginTreeNode("Assets",&TreeAssets,nested,t))
                {
                    if(Nova::TreeLeaf("Textures",TreeSelected==1,t)) TreeSelected=1;
                    if(Nova::TreeLeaf("Icons",TreeSelected==2,t)) TreeSelected=2;
                    Nova::EndTreeNode();
                }
                if(Nova::TreeLeaf("Settings",TreeSelected==3,t)) TreeSelected=3;
                Nova::EndTreeNode();
            }
        },[&]()
        {
            ImGui::TextUnformatted("Resources");
            ImGui::Separator();
            struct Row { const char* name; const char* kind; int count; };
            static const Row rows[]={{"Atlas","Texture",12},{"UI glyphs","Icon",24},{"Preset A","Profile",3},{"Background","Texture",8},{"Default","Profile",1}};
            const Nova::DataColumn cols[]={{"Name",0,true},{"Type",0,true},{"Count",64,true}};
            Nova::DataTableOptions data; data.Height=198;
            if(Nova::BeginDataTable("resources",cols,3,data,t))
            {
                const auto sort=Nova::GetDataTableSort();
                int order[]={0,1,2,3,4};
                std::stable_sort(std::begin(order),std::end(order),[&](int a,int b)
                {
                    const int cmp=sort.Column==1?std::strcmp(rows[a].kind,rows[b].kind):
                                  sort.Column==2?(rows[a].count>rows[b].count)-(rows[a].count<rows[b].count):
                                  std::strcmp(rows[a].name,rows[b].name);
                    return sort.Descending?cmp>0:cmp<0;
                });
                for(int i:order)
                {
                    Nova::DataTableNextRow();
                    if(Nova::DataTableNextColumn()) ImGui::TextUnformatted(rows[i].name);
                    if(Nova::DataTableNextColumn()) ImGui::TextUnformatted(rows[i].kind);
                    if(Nova::DataTableNextColumn()) ImGui::Text("%d",rows[i].count);
                }
                Nova::EndDataTable();
            }
        },split,t);
        Nova::LayoutOptions columns; columns.MinColumnWidth=260;
        if(Nova::BeginColumns("structure-settings",2,columns,t))
        {
            if(Nova::BeginCard("Accordion",t))
            {
                Nova::AccordionOptions section; section.Height=65;
                if(Nova::BeginAccordionItem("Display",0,&AccordionActive,section,t))
                {
                    Nova::Toggle("Show preview",&Preview,toggle,t);
                    Nova::EndAccordionItem();
                }
                if(Nova::BeginAccordionItem("Playback",1,&AccordionActive,section,t))
                {
                    Nova::Toggle("Loop playback",&LoopPreview,toggle,t);
                    Nova::EndAccordionItem();
                }
                if(Nova::BeginAccordionItem("Quality",2,&AccordionActive,section,t))
                {
                    Nova::Checkbox("Smooth animations",&Smooth,t);
                    t.Animations.Enabled=Smooth;
                    Nova::EndAccordionItem();
                }
            }
            Nova::EndCard();
            Nova::NextColumn();
            if(Nova::BeginCard("Numeric steppers",t))
            {
                Nova::StepperInt("Samples",&SampleCount,1,128,1,{},t);
                Nova::StepperFloat("Intensity",&Intensity,0,1,.05f,{},t);
            }
            Nova::EndCard();
            Nova::EndColumns();
        }
    }
    else if (Selected==8)
    {
        const char* modes[]={"Line","Area","Bars"};
        Nova::Segmented("chart kind",modes,3,&ChartMode,t);
        const float input[]={22,35,30,51,44,63,59,76,68,85,72,81};
        const float output[]={18,23,29,25,42,38,53,47,63,59,70,65};
        const char* samples[]={"01","02","03","04","05","06","07","08","09","10","11","12"};
        const Nova::ChartSeries series[]={{"Input",input},{"Output",output}};
        Nova::ChartOptions chart;
        chart.Kind=static_cast<Nova::ChartKind>(ChartMode);
        chart.Height=190; chart.AutoRange=false; chart.Minimum=0; chart.Maximum=100;
        Nova::Chart("Signal history",series,2,12,chart,t,samples);
        Nova::LayoutOptions columns; columns.MinColumnWidth=260;
        if(Nova::BeginColumns("studio-controls",2,columns,t))
        {
            if(Nova::BeginCard("Command palette",t))
            {
                ImGui::TextWrapped("Search and run showcase actions.");
                Nova::ButtonOptions launch; launch.Accent=true; launch.Size={-1,36};
                if(Nova::Button("Open palette  (Ctrl+K)",launch,t)) Palette.Open();
                ImGui::TextDisabled("Navigate with Up / Down");
            }
            Nova::EndCard();
            Nova::NextColumn();
            if(Nova::BeginCard("File drop",t))
            {
                Nova::FileDropOptions zone; zone.Height=80;
                if(Nova::FileDropZone("files",Drops,DroppedFiles,zone,t)>0)
                    Nova::Log::Success("File paths received",true);
                Nova::Button("Drag sample.txt",{},t);
                if(ImGui::BeginDragDropSource())
                {
                    constexpr char sample[]="sample.txt";
                    ImGui::SetDragDropPayload("NOVA_FILE_PATH",sample,sizeof sample);
                    ImGui::TextUnformatted(sample);
                    ImGui::EndDragDropSource();
                }
                if(!DroppedFiles.empty())
                {
                    ImGui::SameLine();
                    if(Nova::Button("Clear",{},t)) DroppedFiles.clear();
                    if(!DroppedFiles.empty())
                    {
                        ImGui::Text("%zu file(s)",DroppedFiles.size());
                        for(const auto& file:DroppedFiles)
                        {
                            const auto slash=file.find_last_of("/\\");
                            ImGui::TextUnformatted(file.c_str()+(slash==std::string::npos?0:slash+1));
                        }
                    }
                }
                else ImGui::TextDisabled("No files dropped");
            }
            Nova::EndCard();
            Nova::EndColumns();
        }
    }
    else if (Selected==9)
    {
        const char* crumbs[]={"Workspace","Projects","Export"};
        if(Nova::BeginCard("Navigation",t))
        {
            const int ancestor=Nova::Breadcrumbs("project-path",crumbs,CrumbDepth,t);
            if(ancestor>=0) CrumbDepth=ancestor+1;
            if(CrumbDepth<3)
            {
                if(Nova::Button(crumbs[CrumbDepth],{},t)) ++CrumbDepth;
            }
        }
        Nova::EndCard();
        Nova::LayoutOptions columns; columns.MinColumnWidth=290;
        if(Nova::BeginColumns("forms-grid",2,columns,t))
        {
            if(Nova::BeginCard("Project metadata",t))
            {
                Nova::TagInput("Tags",Tags,TagDraft,{},t);
                ImGui::Spacing();
                ImGui::TextUnformatted("Export format");
                const char* formats[]={"Source archive","Native bundle","Manifest only"};
                Nova::RadioGroup("format",formats,3,&ExportMode,true,t);
                ImGui::Spacing();
                Nova::TimePicker("Scheduled time",&ExportTime,t);
            }
            Nova::EndCard();
            Nova::NextColumn();
            if(Nova::BeginCard("Schedule",t))
                Nova::DatePicker("Export date",&ExportDate,Calendar,t);
            Nova::EndCard();
            Nova::EndColumns();
        }
        char detail[96];
        std::snprintf(detail,sizeof detail,"%zu tags  |  %04d-%02d-%02d  %02d:%02d",Tags.size(),ExportDate.Year,ExportDate.Month,ExportDate.Day,ExportTime.Hour,ExportTime.Minute);
        Nova::StatusBar("Ready to export",detail,Nova::StatusTone::Success,t);
    }
    else if (Selected==10)
    {
        const char* labels[][4]={{"Dusk","Glacier","Ember","Orbit"},{"Cloud","Tide","Solar","Midnight"},{"Rose","Frost","Cinder","Cosmos"}};
        GalleryPage=std::clamp(GalleryPage,0,2);
        if(Nova::BeginCard("Asset collection",t))
        {
            Nova::GalleryItem items[4];
            for(int i=0;i<4;++i) {items[i].Label=labels[GalleryPage][i];items[i].Paint=GalleryPage==0?GallerySample:GalleryPage==1?GallerySample2:GallerySample3;}
            Nova::GalleryOptions gallery; gallery.MinTileWidth=115; gallery.ImageHeight=88;
            Nova::ImageGallery("assets-gallery",items,4,&GallerySelection,gallery,t);
            if(Nova::Pagination("asset-pages",&GalleryPage,3,t)) GallerySelection=-1;
        }
        Nova::EndCard();
        Nova::LayoutOptions columns; columns.MinColumnWidth=290;
        if(Nova::BeginColumns("collection-grid",2,columns,t))
        {
            if(Nova::BeginCard("Editable list",t))
            {
                Nova::EditableList("asset-list",Assets,AssetList,{},t);
                Nova::Gap(3,t);
                ImGui::TextUnformatted("Preview rating");
                Nova::Rating("##rating",&Stars,5,true,t);
            }
            Nova::EndCard();
            Nova::NextColumn();
            if(Nova::BeginCard("Loading & scrolling",t))
            {
                Nova::ToggleOptions loading;loading.AlignRight=true;
                Nova::Toggle("Loading preview",&LoadingPreview,loading,t);
                if(LoadingPreview)
                {
                    Nova::Skeleton("title",{{150,14},true},t);
                    Nova::Skeleton("line1",{{0,10},true},t);
                    Nova::Skeleton("line2",{{200,10},true},t);
                }
                else
                {
                    ImGui::TextUnformatted("Preview ready");
                    ImGui::TextDisabled("All assets are available.");
                    ImGui::TextDisabled("Selected: %s",GallerySelection>=0&&GallerySelection<4?labels[GalleryPage][GallerySelection]:"None");
                }
                const float track=px(12),height=px(124),gap=px(6);
                const float childWidth=std::max(40.f,ImGui::GetContentRegionAvail().x-track-gap);
                if(ScrollRequest>=0){ImGui::SetNextWindowScroll({-1,ScrollRequest});ScrollRequest=-1;}
                ImGui::BeginChild("##asset-scroll",{childWidth,height},ImGuiChildFlags_Borders,ImGuiWindowFlags_NoScrollbar);
                for(int i=0;i<16;++i) ImGui::Text("Asset record   %02d",i+1);
                const float offset=ImGui::GetScrollY(), max=ImGui::GetScrollMaxY();
                Nova::FloatingActionOptions fab;fab.Diameter=34;fab.Margin=8;fab.Tooltip="Add a list item";
                if(Nova::FloatingActionButton("add-asset",{},fab,t) && Assets.size()<64)
                    Assets.push_back("New asset "+std::to_string(++AddedAssets));
                ImGui::EndChild();
                ImGui::SameLine(0,gap);
                float next=offset;
                Nova::ScrollbarOptions scroll;scroll.Length=124;scroll.Thickness=12;
                if(Nova::Scrollbar("asset-scrollbar",&next,max+height,height,scroll,t)) ScrollRequest=next;
            }
            Nova::EndCard();
            Nova::EndColumns();
        }
    }
    else if(Selected==11)
    {
        const auto textTint=ImGui::ColorConvertFloat4ToU32(t.Text),darkTint=ImGui::ColorConvertFloat4ToU32(t.Window);
        auto glyph=[&](Nova::Icons::Painter painter){return Nova::Icons::Image(painter,textTint);};
        Nova::LayoutOptions columns;columns.MinColumnWidth=290;
        if(Nova::BeginColumns("icon-grid",2,columns,t))
        {
            if(Nova::BeginCard("Buttons",t))
            {
                const Nova::Icons::Painter icons[]={Nova::Icons::Settings,Nova::Icons::Search,Nova::Icons::Folder,Nova::Icons::Save,Nova::Icons::Trash,Nova::Icons::Plus};
                const char* names[]={"Settings","Search","Folder","Save","Delete","Add"};
                Nova::ButtonOptions tile;tile.Size={38,38};tile.ImageSize=19;
                for(int i=0;i<6;++i)
                {
                    if(i&&ImGui::GetItemRectMax().x+px(38)+ImGui::GetStyle().ItemSpacing.x<=ImGui::GetCursorScreenPos().x+ImGui::GetContentRegionAvail().x) ImGui::SameLine();
                    if(Nova::IconButton(names[i],glyph(icons[i]),tile,t,names[i])) IconAction=names[i];
                }
                Nova::ButtonOptions b;b.Size={-1,36};b.Image=glyph(Nova::Icons::Folder);
                if(Nova::Button("Open folder",b,t)) IconAction="Open folder";
                b.Image=glyph(Nova::Icons::ArrowRight);b.ImagePosition=Nova::IconPosition::Right;
                if(Nova::Button("Continue",b,t)) IconAction="Continue";
                b.Accent=true;b.ImagePosition=Nova::IconPosition::Left;b.Image=Nova::Icons::Image(Nova::Icons::Download,darkTint);
                if(Nova::Button("Download",b,t)) IconAction="Download";
                b.Accent=false;b.Image=PreviewImage();b.ImageSize=23;
                if(Nova::Button("Custom image",b,t)) IconAction="Custom image";
            }
            Nova::EndCard();
            Nova::NextColumn();
            if(Nova::BeginCard("Toggles",t))
            {
                Nova::ToggleOptions o;o.AlignRight=true;o.Width=58;o.Height=30;o.ImageSize=19;o.Image=glyph(Nova::Icons::Volume);
                Nova::Toggle("Sound enabled",&IconSound,o,t);
                o.Image=glyph(Nova::Icons::Moon);o.OnImage=Nova::Icons::Image(Nova::Icons::Moon,darkTint);
                o.OffImage=Nova::Icons::Image(Nova::Icons::Sun,darkTint);o.ThumbImageSize=14;
                Nova::Toggle("Dark mode",&IconDark,o,t);
                o.Image=glyph(Nova::Icons::Eye);o.ImagePosition=Nova::IconPosition::Right;
                o.OnImage=Nova::Icons::Image(Nova::Icons::Check,darkTint);o.OffImage=Nova::Icons::Image(Nova::Icons::Cross,darkTint);
                Nova::Toggle("Show preview",&IconPreview,o,t);
                o.Image=PreviewImage();o.ImagePosition=Nova::IconPosition::Left;
                o.OnImage=PreviewImage();o.OffImage=Nova::Icons::Image(Nova::Icons::Cross,darkTint);
                Nova::Toggle("Texture toggle",&IconTextureToggle,o,t);
                ImGui::Spacing();
                o.AlignRight=false;o.LabelOnRight=true;o.Image=glyph(Nova::Icons::Bolt);o.OnImage={};o.OffImage={};
                Nova::Toggle("Label on right",&Automatic,o,t);
            }
            Nova::EndCard();
            Nova::EndColumns();
        }
        if(Nova::BeginColumns("image-library",2,columns,t))
        {
            if(Nova::BeginCard("Custom images",t))
            {
                const float unit=std::max(64.f,std::min(118.f,(ImGui::GetContentRegionAvail().x/t.Scale-24.f)/3.f));
                Nova::ImageOptions preview;preview.Size={unit,74};preview.Border=true;preview.Tooltip="Original raster texture";
                ImGui::BeginGroup();
                Nova::Image(PreviewImage(),preview,t);ImGui::TextUnformatted("Image");
                ImGui::EndGroup();ImGui::SameLine();
                ImGui::BeginGroup();
                Nova::ButtonOptions img;img.Size={unit,74};img.HorizontalPadding=8;img.Selected=ImageSelected;
                if(Nova::ImageButton("custom-image-button",PreviewImage(),img,t,"Select image")) {ImageSelected=!ImageSelected;IconAction=ImageSelected?"Image selected":"Image deselected";}
                ImGui::TextUnformatted("Image button");ImGui::EndGroup();ImGui::SameLine();
                ImGui::BeginGroup();
                Nova::ImageOptions vectorPreview;vectorPreview.Size={unit,74};vectorPreview.Border=true;
                Nova::Image(glyph(Nova::Icons::Picture),vectorPreview,t);ImGui::TextUnformatted("Painter");
                ImGui::EndGroup();
            }
            Nova::EndCard();
            Nova::NextColumn();
            if(Nova::BeginCard("Built-in icons",t))
            {
                const Nova::Icons::Painter icons[]={Nova::Icons::Search,Nova::Icons::Check,Nova::Icons::Plus,Nova::Icons::Minus,
                    Nova::Icons::Cross,Nova::Icons::Play,Nova::Icons::Pause,Nova::Icons::Pulse,Nova::Icons::Home,Nova::Icons::Grid,
                    Nova::Icons::Sliders,Nova::Icons::Type,Nova::Icons::Settings,Nova::Icons::Folder,Nova::Icons::Save,Nova::Icons::Trash,
                    Nova::Icons::ArrowRight,Nova::Icons::ArrowLeft,Nova::Icons::Download,Nova::Icons::Volume,Nova::Icons::VolumeOff,
                    Nova::Icons::Moon,Nova::Icons::Sun,Nova::Icons::Eye,Nova::Icons::Lock,Nova::Icons::Picture,Nova::Icons::Heart,
                    Nova::Icons::Star,Nova::Icons::Refresh,Nova::Icons::Info,Nova::Icons::Bell,Nova::Icons::Bolt};
                const char* names[]={"Search","Check","Plus","Minus","Cross","Play","Pause","Pulse","Home","Grid","Sliders","Type",
                    "Settings","Folder","Save","Trash","Arrow right","Arrow left","Download","Volume","Volume off","Moon","Sun",
                    "Eye","Lock","Picture","Heart","Star","Refresh","Info","Bell","Bolt"};
                Nova::ButtonOptions b;b.Size={30,30};b.ImageSize=17;b.HorizontalPadding=5;
                const float gap=px(4),avail=ImGui::GetContentRegionAvail().x;
                const int perRow=std::max(1,int((avail+gap)/(px(30)+gap)));
                ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing,{gap,gap});
                for(int i=0;i<32;++i)
                {
                    if(i%perRow) ImGui::SameLine(0,gap);
                    if(Nova::IconButton(names[i],glyph(icons[i]),b,t,names[i])) IconAction=names[i];
                }
                ImGui::PopStyleVar();
            }
            Nova::EndCard();
            Nova::EndColumns();
        }
        Nova::StatusBar(IconAction.c_str(),"Images & icons",Nova::StatusTone::Neutral,t);
    }
    Nova::EndTabContent();
    // Orientation can change during this frame. End the child using the layout we began.
    if (options.Orientation==Nova::TabOrientation::Vertical)
        ImGui::EndChild();
    ImGui::EndChild();
    if(ImGui::GetIO().KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_K,false) && !ImGui::GetIO().WantTextInput)
        Palette.Open();
    const Nova::CommandItem commands[]={
        {"Open General","Navigation","home settings"},
        {"Open Appearance","Navigation","theme colors"},
        {"Open Structure","Navigation","tree table"},
        {"Open Studio","Navigation","charts drop"},
        {"Toggle navigation","Layout","sidebar horizontal vertical"},
        {"Toggle animations","Appearance","motion"},
        {"Clear dropped files","Studio","remove reset"},
        {"Open Forms","Navigation","date time tags radio"},
        {"Open Gallery","Navigation","assets pagination rating"},
        {"Open Icons","Navigation","image buttons toggles"},
    };
    const int command=Nova::CommandPalette("showcase-palette",commands,10,Palette,t);
    switch(command)
    {
        case 0: Selected=0; break;
        case 1: Selected=2; break;
        case 2: Selected=7; break;
        case 3: Selected=8; break;
        case 4: Orientation=Orientation==Nova::TabOrientation::Horizontal?Nova::TabOrientation::Vertical:Nova::TabOrientation::Horizontal; break;
        case 5: Smooth=!Smooth; t.Animations.Enabled=Smooth; break;
        case 6: DroppedFiles.clear(); break;
        case 7: Selected=9; break;
        case 8: Selected=10; break;
        case 9: Selected=11; break;
        default: break;
    }
    Drops.Clear(); // OS drops only belong to the frame in which they arrived.
    ImGui::End();
    Nova::DrawNotifications();
    return result;
}
