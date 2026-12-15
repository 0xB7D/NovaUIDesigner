#include "widgets_designer.hpp"
#include <sstream>
#include <iomanip>
#include <cstdio>
#include <cstring>
#include <locale>

namespace Designer
{
    static ImVec4 AsColor(const RGBA& c){return {c[0],c[1],c[2],c[3]};}
    static const char* IconNames[]={"None","Search","Check","Plus","Minus","Cross","Play","Pause","Home","Settings","Folder","Save","Picture","Trash","Lock","Heart","Star"};
    static Nova::Icon IconFor(int i)
    {
        using namespace Nova::Icons;
        const Painter icons[]={nullptr,Search,Check,Plus,Minus,Cross,Play,Pause,Home,Settings,Folder,Nova::Icons::Save,Picture,Trash,Lock,Heart,Star};
        return i>0&&i<17?Image(icons[i]):Nova::Icon{};
    }
    static std::string IconLiteral(int i){return i>0&&i<17?std::string("Nova::Icons::Image(Nova::Icons::")+IconNames[i]+")":"Nova::Icon{}";}
    static std::string I(int v){return std::to_string(v);}
    static std::string B(bool v){return v?"true":"false";}
    static std::string F(float v){std::ostringstream o;o.imbue(std::locale::classic());o<<std::showpoint<<std::setprecision(9)<<v<<"f";return o.str();}
    static std::string Literal(const char* text)
    {
        std::string out="\"";
        for(const unsigned char* p=(const unsigned char*)text;*p;++p)
        {
            if(*p=='"'||*p=='\\'){out+='\\';out+=char(*p);}
            else if(*p<32||*p>=127){char b[5];std::snprintf(b,sizeof b,"\\%03o",*p);out+=b;}
            else out+=char(*p);
        }
        return out+"\"";
    }
    // Each widget lives in its own ID scope. A hidden suffix supplies a
    // stable, nonempty ID even while the user is editing or clearing its caption.
    static std::string WidgetLabel(const Widget& w)
    {
        return std::string(w.text.data())+"###nova_widget";
    }
    static std::string ColorLiteral(const RGBA& c){return "ImVec4("+F(c[0])+","+F(c[1])+","+F(c[2])+","+F(c[3])+")";}
    static std::string ItemsLiteral(const char* text){std::string result="{";for(const auto& item:SplitItems(text)){if(result.size()>1)result+=", ";result+=Literal(item.c_str());}return result+"}";}
    static std::string SamplesLiteral(const char* text){std::string result="{";for(float sample:ParseSamples(text)){if(result.size()>1)result+=", ";result+=F(sample);}return result+"}";}
    static std::vector<const char*> DesignedLabels(const std::vector<std::string>& items)
    {std::vector<const char*> result;for(size_t i=0;i<items.size()&&i<16;i++)result.push_back(items[i].c_str());return result;}
    static void ApplyStyle(Nova::Theme& t,const Style& style)
    {
        if(style.mask&1)t.Accent=AsColor(style.accent);
        if(style.mask&2)t.Surface=AsColor(style.surface);
        if(style.mask&4)t.Text=AsColor(style.text);
        if(style.mask&8)t.Border=AsColor(style.border);
        if(style.mask&16)t.Rounding=style.rounding;
        if(style.mask&32)t.Window=AsColor(style.background);
        if(style.mask&64)t.TitleBar=AsColor(style.titlebar);
    }
    static std::string StyleCode(const Style& s,const char* t)
    {
        std::string r;
        auto field=[&](unsigned mask,const char* name,const RGBA& val){if(s.mask&mask)r+="    "+std::string(t)+"."+name+" = "+ColorLiteral(val)+";\n";};
        field(1,"Accent",s.accent);field(2,"Surface",s.surface);field(4,"Text",s.text);field(8,"Border",s.border);
        if(s.mask&16)r+="    "+std::string(t)+".Rounding = "+F(s.rounding)+";\n";
        field(32,"Window",s.background);field(64,"TitleBar",s.titlebar);
        return r;
    }
    Nova::Theme DesignTheme(const Document& doc,float scale)
    {
        auto t=Nova::ThemeForStyle(static_cast<Nova::VisualStyle>(doc.theme));t.Scale=scale;t.Animations.Enabled=doc.animations;ApplyStyle(t,doc.style);return t;
    }
    std::string ThemeCode(const Document& doc)
    {
        return "inline Nova::Theme MakeDesignedTheme(float scale = 1.0f)\n{\n    auto t = Nova::ThemeForStyle(static_cast<Nova::VisualStyle>("+I(doc.theme)+"));\n    t.Scale = scale;\n    t.Animations.Enabled = "+B(doc.animations)+";\n"+StyleCode(doc.style,"t")+"    return t;\n}\n\n";
    }
    Nova::TitleBarConfig WindowTitleConfig(const Document& doc)
    {
        const auto& c=doc.chrome;Nova::TitleBarConfig config;
        config.Title=doc.title.data();config.ShowMinimize=c.showMinimize;config.ShowMaximize=c.showMaximize;config.ShowClose=c.showClose;
        config.CenterTitle=c.centerTitle;config.ShowIcon=c.showIcon;config.ShowSymbols=c.showSymbols;config.ShowSymbolsOnHover=c.symbolsOnHover;
        config.ApplicationIcon=IconFor(c.icon);config.Height=float(c.height);config.ButtonDiameter=float(c.buttonSize);
        config.ButtonSpacing=float(c.buttonSpacing);config.Padding=float(c.padding);config.IconSize=float(c.iconSize);
        config.MinimizeColor=AsColor(c.minimizeColor);config.MaximizeColor=AsColor(c.maximizeColor);config.CloseColor=AsColor(c.closeColor);
        return config;
    }
    static std::string WindowTitleCode(const Document& doc)
    {
        const auto& c=doc.chrome;
        std::string r="inline Nova::TitleBarConfig MakeDesignedTitleBarConfig()\n{\n    Nova::TitleBarConfig c;\n    c.Title = "+Literal(doc.title.data())+";\n";
        auto field=[&](const char* name,const std::string& value){r+="    c."+std::string(name)+" = "+value+";\n";};
        field("ShowMinimize",B(c.showMinimize));field("ShowMaximize",B(c.showMaximize));field("ShowClose",B(c.showClose));
        field("CenterTitle",B(c.centerTitle));field("ShowIcon",B(c.showIcon));field("ShowSymbols",B(c.showSymbols));field("ShowSymbolsOnHover",B(c.symbolsOnHover));
        field("ApplicationIcon",IconLiteral(c.icon));field("Height",F(float(c.height)));field("ButtonDiameter",F(float(c.buttonSize)));
        field("ButtonSpacing",F(float(c.buttonSpacing)));field("Padding",F(float(c.padding)));field("IconSize",F(float(c.iconSize)));
        field("MinimizeColor",ColorLiteral(c.minimizeColor));field("MaximizeColor",ColorLiteral(c.maximizeColor));field("CloseColor",ColorLiteral(c.closeColor));
        return r+"    return c;\n}\n\ninline Nova::TitleBarResult DrawDesignedTitleBar(const Nova::Theme& theme = MakeDesignedTheme(), bool maximized = false, bool minimized = false)\n{\n    auto c = MakeDesignedTitleBarConfig();\n    c.Maximized = maximized; c.Minimized = minimized; c.TopRounding = ImGui::GetStyle().WindowRounding;\n    return Nova::TitleBar(\"DesignedTitleBar\", c, theme);\n}\n\n";
    }
    LiveState InitialState(const Widget& w)
    {
        LiveState s;s.value=w.value;s.low=w.low;s.high=w.high;s.checked=w.checked;s.index=w.choice;s.integer=int(w.value);
        if(w.kind==Kind::Radio||w.kind==Kind::Accordion)s.index=w.checked?(w.kind==Kind::Radio?1:0):-1;
        s.image=IconFor(w.icon);s.items=SplitItems(w.items.data());s.samples=ParseSamples(w.items.data());s.color=AsColor(w.color);
        std::snprintf(s.input,sizeof s.input,"%s",w.input.data());s.date={w.year,w.month,w.day};s.time={w.hour,w.minute};
        return s;
    }
#include "catalog_generated.inc"
    void DrawWidget(const Widget& w,LiveState& st, ImVec2 origin,const Nova::Theme& theme,Nova::FileDropQueue& drops,bool design,float fontScale)
    {
        st.eventMask=0;
        const float s=theme.Scale;auto t=theme;ApplyStyle(t,w.style);
        ImGui::PushID(w.id);
        ImGui::SetCursorScreenPos({origin.x+w.x*s,origin.y+w.y*s});
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding,{0,0});
        ImGui::PushStyleColor(ImGuiCol_Text,t.Text);
        ImGui::PushStyleColor(ImGuiCol_Border,t.Border);
        const auto flags=ImGuiWindowFlags_NoBackground|ImGuiWindowFlags_NoScrollbar|ImGuiWindowFlags_NoScrollWithMouse|(design?ImGuiWindowFlags_NoInputs:0);
        if(ImGui::BeginChild("widget",{w.width*s,w.height*s},ImGuiChildFlags_None,flags))
        {
            ImGui::PushStyleVar(ImGuiStyleVar_Alpha,ImGui::GetStyle().Alpha*w.opacity);
            if(w.fontSize>0)ImGui::PushFont(nullptr,w.fontSize*fontScale);
            ImGui::BeginDisabled(design||!w.enabled);
            st.eventMask=DrawCatalog(w,st,t,drops);if(design||!w.enabled)st.eventMask=0;
            ImGui::EndDisabled();
            if(!design&&*w.tooltip.data()&&ImGui::IsWindowHovered(ImGuiHoveredFlags_ChildWindows)&&ImGui::IsMouseHoveringRect(ImGui::GetWindowPos(),{ImGui::GetWindowPos().x+ImGui::GetWindowSize().x,ImGui::GetWindowPos().y+ImGui::GetWindowSize().y}))
                ImGui::SetTooltip("%s",w.tooltip.data());
            if(w.fontSize>0)ImGui::PopFont();
            ImGui::PopStyleVar();
        }
        ImGui::EndChild();
        ImGui::PopStyleColor(2);ImGui::PopStyleVar();ImGui::PopID();
    }
    void DrawPageWidget(const Widget& w,LiveState& st, ImVec2 origin,const Nova::Theme& theme,Nova::FileDropQueue& drops,bool design,const std::vector<const Page*>& pages,const std::function<void(int,ImVec2,const Nova::Theme&)>& drawPage,float fontScale)
    {
        if(pages.empty()){DrawWidget(w,st,origin,theme,drops,design,fontScale);return;}
        st.eventMask=0;
        float s=theme.Scale;auto t=theme;ApplyStyle(t,w.style);
        auto layout=LayoutFor(w);auto n=layout.navigation,b=layout.body;
        st.items.clear();for(const auto* p:pages)st.items.emplace_back(p->title.data());
        st.index=std::clamp(st.index,0,int(pages.size())-1);
        ImGui::PushID(w.id);ImGui::SetCursorScreenPos({origin.x+w.x*s,origin.y+w.y*s});
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding,{0,0});
        ImGui::PushStyleColor(ImGuiCol_Text,t.Text);ImGui::PushStyleColor(ImGuiCol_Border,t.Border);
        const auto flags=ImGuiWindowFlags_NoBackground|ImGuiWindowFlags_NoScrollbar|ImGuiWindowFlags_NoScrollWithMouse;
        if(ImGui::BeginChild("widget",{w.width*s,w.height*s},ImGuiChildFlags_None,flags))
        {
            const auto base=ImGui::GetCursorScreenPos();
            ImGui::PushStyleVar(ImGuiStyleVar_Alpha,ImGui::GetStyle().Alpha*w.opacity);
            if(w.fontSize>0)ImGui::PushFont(nullptr,w.fontSize*fontScale);
            ImGui::SetCursorScreenPos({base.x+n.x*s,base.y+n.y*s});
            bool vertical=w.kind==Kind::Sidebar||(w.kind==Kind::Tabs&&!w.option);
            auto navFlags=vertical?ImGuiWindowFlags_NoBackground:flags;
            if(ImGui::BeginChild("navigation",{n.width*s,n.height*s},ImGuiChildFlags_None,navFlags))
            {
                Widget nav=w;nav.width=n.width;nav.height=n.height;
                ImGui::BeginDisabled(!design&&!w.enabled);
                st.eventMask=DrawCatalog(nav,st,t,drops);if(design||!w.enabled)st.eventMask=0;
                ImGui::EndDisabled();
            }
            ImGui::EndChild();
            if(w.fontSize>0)ImGui::PopFont();
            st.index=std::clamp(st.index,0,int(pages.size())-1);
            ImGui::SetCursorScreenPos({base.x+b.x*s,base.y+b.y*s});
            if(ImGui::BeginChild("page",{b.width*s,b.height*s},ImGuiChildFlags_None,flags))
            {
                auto p=ImGui::GetCursorScreenPos();
                if(design)ImGui::GetWindowDrawList()->AddRect(p,{p.x+b.width*s,p.y+b.height*s},ImGui::GetColorU32(t.Border));
                ImGui::BeginDisabled(!design&&!w.enabled);
                drawPage(pages[st.index]->id,p,t);
                ImGui::EndDisabled();
            }
            ImGui::EndChild();ImGui::PopStyleVar();
        }
        ImGui::EndChild();ImGui::PopStyleColor(2);ImGui::PopStyleVar();ImGui::PopID();
    }
    static std::string PageState(const Widget& w,const std::vector<const Page*>& pages)
    {
        if(pages.empty())return StateCode(w);
        std::string labels="{";for(const auto* p:pages){if(labels.size()>1)labels+=", ";labels+=Literal(p->title.data());}
        return "std::vector<std::string> items = "+labels+"};\nint index = "+I(w.choice)+";\n";
    }
    static std::string EventCode(const Widget& w)
    {
        if(!w.enabled)return {};
        std::string r;
        for(int i=0;i<4;i++)if(auto name=HandlerName(w,i);!name.empty())
            r+="\n                if (parentEnabled && (eventMask & "+I(1<<i)+"u) && state.events."+name+") pendingEvents.push_back(&state.events."+name+");";
        return r;
    }
    static std::string PageWidgetCode(const Widget& w,const std::vector<const Page*>& pages,const std::string& member)
    {
        Widget nav=w;
        std::string r="    {\n        ImGui::PushID("+I(w.id)+");\n        auto& st = state."+member+";\n        auto t = theme;\n"+StyleCode(w.style,"t");
        r+="        const auto split = NovaDesignedLayout::Split(rect.width, rect.height, "+B(w.kind==Kind::Sidebar||(w.kind==Kind::Tabs&&!w.option))+", "+I(w.navSize)+", "+I(w.pageGap)+");\n        const auto n = split.navigation, b = split.body;\n";
        r+="        // Navigation and page-local coordinates\n        st.index = std::clamp(st.index, 0, "+I(int(pages.size())-1)+");\n";
        // Preserve the fixed page count even if the caller changes the labels vector.
        r+="        st.items.resize("+I(int(pages.size()))+");\n";
        r+="        ImGui::SetCursorScreenPos(ImVec2(origin.x + rect.x * s, origin.y + rect.y * s));\n";
        r+="        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0,0));\n        ImGui::PushStyleColor(ImGuiCol_Text, t.Text);\n        ImGui::PushStyleColor(ImGuiCol_Border, t.Border);\n        constexpr auto flags = ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse;\n";
        r+="        if (ImGui::BeginChild(\"widget\", ImVec2(rect.width*s, rect.height*s), ImGuiChildFlags_None, flags))\n        {\n            const ImVec2 base = ImGui::GetCursorScreenPos();\n            ImGui::PushStyleVar(ImGuiStyleVar_Alpha, ImGui::GetStyle().Alpha * "+F(w.opacity)+");\n";
        if(w.fontSize>0)r+="            ImGui::PushFont(nullptr, "+F(w.fontSize)+");\n";
        r+="            ImGui::SetCursorScreenPos(ImVec2(base.x + n.x*s, base.y + n.y*s));\n            if (ImGui::BeginChild(\"navigation\", ImVec2(n.width*s, n.height*s), ImGuiChildFlags_None, "+std::string(w.kind==Kind::Sidebar||(w.kind==Kind::Tabs&&!w.option)?"ImGuiWindowFlags_NoBackground":"flags")+"))\n            {\n                ImGui::BeginDisabled("+B(!w.enabled)+");\n                unsigned eventMask=0;\n                "+BodyCode(nav,"n")+EventCode(w)+"\n                ImGui::EndDisabled();\n            }\n            ImGui::EndChild();\n";
        if(w.fontSize>0)r+="            ImGui::PopFont();\n";
        r+="            ImGui::SetCursorScreenPos(ImVec2(base.x + b.x*s, base.y + b.y*s));\n            if (ImGui::BeginChild(\"page\", ImVec2(b.width*s, b.height*s), ImGuiChildFlags_None, flags))\n            {\n                ImGui::BeginDisabled("+B(!w.enabled)+");\n                const ImVec2 pageOrigin = ImGui::GetCursorScreenPos();\n                switch (st.index)\n                {\n";
        for(int i=0;i<int(pages.size());++i)r+="                case "+I(i)+": DrawDesignedPage_"+I(pages[i]->id)+"(state, pageOrigin, t, b.width, b.height, pendingEvents, parentEnabled && "+B(w.enabled)+"); break;\n";
        r+="                }\n                ImGui::EndDisabled();\n            }\n            ImGui::EndChild();\n            ImGui::PopStyleVar();\n        }\n        ImGui::EndChild();\n        ImGui::PopStyleColor(2);\n        ImGui::PopStyleVar();\n        ImGui::PopID();\n    }\n";return r;
    }
    std::string WidgetCode(const Widget& w,const std::string& member)
    {
        std::string r="    {\n        ImGui::PushID("+I(w.id)+");\n        auto& st = state."+member+";\n        Nova::Theme t = theme;\n"+StyleCode(w.style,"t");
        r+="        ImGui::SetCursorScreenPos(ImVec2(origin.x + rect.x * s, origin.y + rect.y * s));\n";
        r+="        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0,0));\n        ImGui::PushStyleColor(ImGuiCol_Text, t.Text);\n        ImGui::PushStyleColor(ImGuiCol_Border, t.Border);\n";
        r+="        if (ImGui::BeginChild(\"widget\", ImVec2(rect.width * s, rect.height * s), ImGuiChildFlags_None, ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse))\n        {\n";
        r+="            ImGui::PushStyleVar(ImGuiStyleVar_Alpha, ImGui::GetStyle().Alpha * "+F(w.opacity)+");\n";
        if(w.fontSize>0)r+="            ImGui::PushFont(nullptr, "+F(w.fontSize)+");\n";
        r+="            ImGui::BeginDisabled("+B(!w.enabled)+");\n            unsigned eventMask=0;\n            "+BodyCode(w,"rect")+EventCode(w)+"\n            ImGui::EndDisabled();\n";
        if(*w.tooltip.data())r+="            if (ImGui::IsWindowHovered(ImGuiHoveredFlags_ChildWindows) && ImGui::IsMouseHoveringRect(ImGui::GetWindowPos(), ImVec2(ImGui::GetWindowPos().x+ImGui::GetWindowSize().x, ImGui::GetWindowPos().y+ImGui::GetWindowSize().y))) ImGui::SetTooltip(\"%s\", "+Literal(w.tooltip.data())+");\n";
        if(w.fontSize>0)r+="            ImGui::PopFont();\n";
        r+="            ImGui::PopStyleVar();\n        }\n        ImGui::EndChild();\n        ImGui::PopStyleColor(2);\n        ImGui::PopStyleVar();\n        ImGui::PopID();\n    }\n";
        return r;
    }
    static constexpr const char* LayoutSource =
#include "layout_embedded.inc"
    ;
    static std::string AppOptionsCode(const Document& doc)
    {
        const int height=doc.height+(doc.chrome.enabled?doc.chrome.height:0);
        std::ostringstream o;
        o<<"#if __has_include(<nova/app.hpp>)\n"
          <<"// Native application host settings for NovaUI 1.26.0-rc.2 and newer.\n"
          <<"inline Nova::AppOptions MakeDesignedAppOptions()\n{\n    Nova::AppOptions options;\n"
          <<"    options.Title = "<<Literal(doc.title.data())<<";\n"
          <<"    options.Width = "<<doc.width<<";\n    options.Height = "<<height<<";\n"
          <<"    options.MinWidth = "<<std::min(240,doc.width)<<";\n    options.MinHeight = "<<std::min(160,height)<<";\n"
          <<"    options.Resizable = "<<B(doc.resizable)<<";\n    options.CustomTitleBar = "<<B(doc.chrome.enabled)<<";\n"
          <<"    options.ContentPadding = 0.0f;\n    options.Theme = MakeDesignedTheme();\n"
          <<"    options.TitleBar = MakeDesignedTitleBarConfig();\n    return options;\n}\n#endif\n\n";
        return o.str();
    }
    static void Header(std::ostringstream& o)
    {
        o<<"// Generated by NovaUI Designer 0.7.3\n#pragma once\n#include <nova/nova.hpp>\n#include <nova/icons.hpp>\n#if __has_include(<nova/app.hpp>)\n#include <nova/app.hpp>\n#endif\n#include <algorithm>\n#include <cmath>\n#include <functional>\n#include <string>\n\n"<<LayoutSource<<"\n";
    }
    static std::string GenerateDocument(const Document& doc,int projectId=0)
    {
        std::ostringstream o;
        if(!projectId)Header(o);
        const std::string title=projectId?std::string(doc.title.data())+"###NovaProjectWindow_"+std::to_string(projectId):(*doc.title.data()?doc.title.data():"###NovaDesignedWindow");
        o<<ThemeCode(doc)<<WindowTitleCode(doc)<<AppOptionsCode(doc)<<"struct DesignedUIEvents\n{\n";
        std::vector<std::string> eventNames;
        for(const auto& w:doc.widgets)for(int i=0;i<4;i++)if(auto name=HandlerName(w,i);!name.empty()&&std::find(eventNames.begin(),eventNames.end(),name)==eventNames.end())eventNames.push_back(name);
        std::sort(eventNames.begin(),eventNames.end());
        for(const auto& name:eventNames)o<<"    std::function<void()> "<<name<<";\n";
        o<<"};\n\nstruct DesignedUIState\n{\n    DesignedUIEvents events; // Bind application callbacks outside generated drawing code.\n    Nova::WindowAction windowAction = Nova::WindowAction::None; // Host handles native window actions.\n    bool windowMaximized = false, windowMinimized = false;\n    Nova::FileDropQueue drops; // Feed host file-drop events here, then clear unused events.\n";
        for(const auto& w:doc.widgets)
        {
            o<<"    struct { // "<<Name(w.kind)<<"\n";
            std::istringstream fields(PageState(w,doc.PagesOf(w.id)));std::string line;while(std::getline(fields,line))o<<"        "<<line<<"\n";
            o<<"    } "<<doc.MemberName(w)<<";\n";
        }
        o<<"};\n\ninline std::vector<const char*> DesignedLabels(const std::vector<std::string>& items)\n{\n    std::vector<const char*> result;\n    for (size_t i = 0; i < items.size() && i < 16; ++i) result.push_back(items[i].c_str());\n    return result;\n}\n\n";
        // A page is generated as an independent function. Nested navigation calls
        // only its selected function, but every widget's state remains allocated.
        for(const auto& p:doc.pages)o<<"inline void DrawDesignedPage_"<<p.id<<"(DesignedUIState& state, ImVec2 origin, const Nova::Theme& theme, int width, int height, std::vector<std::function<void()>*>& pendingEvents, bool parentEnabled);\n";
        o<<"\n";
        auto emitPage=[&](int pageId)
        {
            o<<"inline void DrawDesignedPage_"<<pageId<<"(DesignedUIState& state, ImVec2 origin, const Nova::Theme& theme, int width, int height, std::vector<std::function<void()>*>& pendingEvents, bool parentEnabled)\n{\n    const float s = theme.Scale;\n    auto& drops = state.drops;\n";
            auto nominal=doc.Area(pageId);auto l=doc.LayoutSettings(pageId);
            o<<"    const auto geometry = NovaDesignedLayout::Solve(width, height, "<<nominal.width<<", "<<nominal.height<<", {"<<l.mode<<","<<l.padding<<","<<l.gap<<","<<l.columns<<"}, {\n";
            for(const auto& w:doc.widgets)if(w.parentPage==pageId)
            {
                auto info=Info(w.kind);auto rule=w.layout;
                o<<"        {{"<<w.x<<","<<w.y<<","<<w.width<<","<<w.height<<"}, {"<<rule.anchors<<","<<rule.dock<<","<<rule.widthPolicy<<","<<rule.heightPolicy<<"}, "<<info.width<<","<<info.height<<"},\n";
            }
            o<<"    });\n";
            int index=0;
            for(const auto& w:doc.widgets)if(w.parentPage==pageId)
            {
                auto pages=doc.PagesOf(w.id);
                o<<"    if (const auto& rect = geometry["<<index++<<"]; rect.width > 0 && rect.height > 0)\n";
                o<<(pages.empty()?WidgetCode(w,doc.MemberName(w)):PageWidgetCode(w,pages,doc.MemberName(w)));
            }
            o<<"}\n\n";
        };
        for(const auto& p:doc.pages)emitPage(p.id);emitPage(0);
        o<<"// Call inside an existing ImGui window after applying your theme.\ninline void DrawDesignedUI(DesignedUIState& state, const Nova::Theme& theme = MakeDesignedTheme(), ImVec2 contentSize = ImVec2(0,0))\n{\n    ImGui::PushID(\"DesignedUI\");\n    const ImVec2 origin = ImGui::GetCursorScreenPos();\n    const float s = theme.Scale;\n    const ImVec2 available = ImGui::GetContentRegionAvail();\n    const int width = std::clamp(int(std::round((contentSize.x > 0 ? contentSize.x : "<<(doc.responsive?"available.x":I(doc.width)+" * s")<<") / std::max(s, 0.001f))), 1, 32768);\n    const int height = std::clamp(int(std::round((contentSize.y > 0 ? contentSize.y : "<<(doc.responsive?"available.y":I(doc.height)+" * s")<<") / std::max(s, 0.001f))), 1, 32768);\n    ImGui::Dummy(ImVec2(width * s, height * s));\n    const ImVec2 end = ImGui::GetCursorScreenPos();\n";
        for(const auto& w:doc.widgets)
        {
            if((EventCapabilities(w.kind)&1u)&&w.kind!=Kind::TitleBar)o<<"    state."<<doc.MemberName(w)<<".clicked = false;\n";
            if(w.kind==Kind::TitleBar)o<<"    state."<<doc.MemberName(w)<<".action = Nova::WindowAction::None;\n";
        }
        o<<"    std::vector<std::function<void()>*> pendingEvents;\n    DrawDesignedPage_0(state, origin, theme, width, height, pendingEvents, true);\n";
        o<<"    // Complete the reserved artboard without adding a second item-spacing gap.\n    ImGui::SetCursorScreenPos(ImVec2(end.x, origin.y + height * s));\n    ImGui::Dummy(ImVec2(0,0));\n    ImGui::PopID();\n    // Dispatch only after all widget stacks are restored.\n    for (auto* callback : pendingEvents) if (callback && *callback) (*callback)();\n}\n\n"
          <<"inline void DrawDesignedUI(const Nova::Theme& theme = MakeDesignedTheme())\n{\n    static DesignedUIState state;\n    DrawDesignedUI(state, theme);\n}\n\n"
          <<"// Optional standalone ImGui window wrapper.\ninline void DrawDesignedWindow(DesignedUIState& state, const Nova::Theme& theme = MakeDesignedTheme(), bool* open = nullptr)\n{\n    state.windowAction = Nova::WindowAction::None;\n";
        if(doc.chrome.enabled)
        {
            o<<"    ImGui::SetNextWindowSize(ImVec2("<<doc.width<<" * theme.Scale, "<<doc.height+doc.chrome.height<<" * theme.Scale), "<<(doc.resizable?"ImGuiCond_FirstUseEver":"ImGuiCond_Always")<<");\n"
              <<"    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0,0));\n    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);\n    ImGui::PushStyleColor(ImGuiCol_WindowBg, theme.Window);\n"
              <<"    if (ImGui::Begin("<<Literal(title.c_str())<<", open, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoCollapse"<<(doc.resizable?"":" | ImGuiWindowFlags_NoResize")<<"))\n    {\n"
              <<"        ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(ImGui::GetStyle().ItemSpacing.x,0));\n        state.windowAction = DrawDesignedTitleBar(theme, state.windowMaximized, state.windowMinimized).Action;\n        DrawDesignedUI(state, theme);\n        ImGui::PopStyleVar();\n    }\n    ImGui::End();\n    ImGui::PopStyleColor();\n    ImGui::PopStyleVar(2);\n";
        }
        else
        {
            o<<"    ImGui::SetNextWindowSize(ImVec2("<<doc.width<<" * theme.Scale + 2 * ImGui::GetStyle().WindowPadding.x, "<<doc.height<<" * theme.Scale + 2 * ImGui::GetStyle().WindowPadding.y + ImGui::GetFrameHeight()), "<<(doc.resizable?"ImGuiCond_FirstUseEver":"ImGuiCond_Always")<<");\n"
              <<"    ImGui::PushStyleColor(ImGuiCol_WindowBg, theme.Window);\n    ImGui::PushStyleColor(ImGuiCol_TitleBg, theme.TitleBar);\n    ImGui::PushStyleColor(ImGuiCol_TitleBgActive, theme.TitleBar);\n"
              <<"    if (ImGui::Begin("<<Literal(title.c_str())<<", open"<<(doc.resizable?"":", ImGuiWindowFlags_NoResize")<<")) DrawDesignedUI(state, theme);\n    ImGui::End();\n    if (open && !*open) state.windowAction = Nova::WindowAction::Close;\n    ImGui::PopStyleColor(3);\n";
        }
        o<<"}\n\ninline void DrawDesignedWindow(const Nova::Theme& theme = MakeDesignedTheme())\n{\n    static DesignedUIState state;\n    DrawDesignedWindow(state, theme);\n}\n";
        return o.str();
    }
    std::string Generate(const Document& doc){return GenerateDocument(doc);}
    std::string GenerateProject(const Project& project)
    {
        if(project.windows.size()==1)return Generate(project.windows.front().document);
        std::ostringstream o;Header(o);
        o<<"namespace NovaDesignedProject\n{\n";
        for(const auto& w:project.windows)
        {
            o<<"namespace Window_"<<w.id<<"\n{\n"<<GenerateDocument(w.document,w.id)<<"} // Window_"<<w.id<<"\n\n";
        }
        if(!project.windows.empty())
        {
            const auto& first=project.windows.front();
            int width=960,height=640,order=0;
            for(const auto& w:project.windows)
            {
                const int offset=40+(order++%8)*36;
                width=std::max(width,w.document.width+offset+48);
                height=std::max(height,w.document.height+(w.document.chrome.enabled?w.document.chrome.height:36)+offset+88);
            }
            std::string title=std::string(*first.document.title.data()?first.document.title.data():"Nova")+" - Project";
            o<<"#if __has_include(<nova/app.hpp>)\n// Outer host for all designed ImGui windows; each Window_N also exports its own options.\n"
              <<"inline Nova::AppOptions MakeDesignedAppOptions()\n{\n    Nova::AppOptions options;\n"
              <<"    options.Title = "<<Literal(title.c_str())<<";\n    options.Width = "<<width<<";\n    options.Height = "<<height<<";\n"
              <<"    options.Resizable = true;\n    options.CustomTitleBar = true;\n    options.ContentPadding = 0.0f;\n"
              <<"    options.Theme = Window_"<<first.id<<"::MakeDesignedTheme();\n    return options;\n}\n#endif\n\n";
        }
        o<<"struct ProjectState\n{\n";
        for(const auto& w:project.windows)
        {
            o<<"    struct { bool open = "<<B(w.initiallyOpen)<<"; Window_"<<w.id<<"::DesignedUIState ui; } "<<project.MemberName(w)<<";\n";
        }
        o<<"};\n\n// Call once per frame after ImGui::NewFrame(). Each window owns independent UI state.\n"
          <<"inline void DrawProject(ProjectState& state, float scale = 1.0f)\n{\n";
        int order=0;
        for(const auto& w:project.windows)
        {
            auto name=project.MemberName(w);
            int offset=40+(order++%8)*36;
            o<<"    {\n        auto& window = state."<<name<<";\n        window.ui.windowAction = Nova::WindowAction::None;\n"
              <<"        if (window.open)\n        {\n            auto theme = Window_"<<w.id<<"::MakeDesignedTheme(); theme.Scale = scale;\n"
              <<"            const auto base = ImGui::GetMainViewport()->WorkPos;\n            ImGui::SetNextWindowPos(ImVec2(base.x + "<<offset<<" * scale, base.y + "<<offset<<" * scale), ImGuiCond_FirstUseEver);\n"
              <<"            Window_"<<w.id<<"::DrawDesignedWindow(window.ui, theme, &window.open);\n"
              <<"            if (window.ui.windowAction == Nova::WindowAction::Close) window.open = false;\n"
              <<"        }\n    }\n";
        }
        o<<"}\n} // NovaDesignedProject\n";return o.str();
    }

    std::string GenerateMain(const Project& project,const std::string& headerName)
    {
        // Header-name preprocessing is not a C++ string literal; reject quote/newline injection.
        std::string header=headerName;
        if(header.empty()||header.find_first_of("\r\n\"")!=std::string::npos||header.find('\0')!=std::string::npos)header="DesignedUI.hpp";
        std::ostringstream o;
        o<<"// Generated starter by NovaUI Designer 0.7.3. Requires NovaUI 1.26.0-rc.2 or newer.\n"
          <<"#include <nova/app.hpp>\n#include \""<<header<<"\"\n\nint main()\n{\n";
        if(project.windows.size()<=1)
        {
            o<<"    auto options = MakeDesignedAppOptions();\n    DesignedUIState state;\n"
              <<"    // Bind your application callbacks on state.events here.\n"
              <<"    return Nova::RunApplication(options, [&](Nova::AppContext& app)\n    {\n"
              <<"        state.drops.Events.swap(app.Drops.Events);\n"
              <<"        DrawDesignedUI(state, app.Theme);\n"
              <<"        state.drops.Clear();\n    });\n";
        }
        else
        {
            o<<"    auto options = NovaDesignedProject::MakeDesignedAppOptions();\n"
              <<"    NovaDesignedProject::ProjectState state;\n"
              <<"    // Bind each window's application callbacks on its ui.events here.\n"
              <<"    return Nova::RunApplication(options, {}, [&](Nova::AppContext& app)\n    {\n"
              <<"        NovaDesignedProject::DrawProject(state, app.Theme.Scale);\n    });\n";
        }
        o<<"}\n";return o.str();
    }

}
