#pragma once
#include "pages.hpp"
#include <array>
#include <string>
#include <vector>
#include <iosfwd>

namespace Designer
{
    using RGBA=std::array<float,4>;
    struct Style
    {
        unsigned mask=0; // accent, surface, text, border, rounding, background, titlebar
        RGBA accent{.30f,.65f,.80f,1},surface{.12f,.14f,.15f,1},text{.92f,.93f,.95f,1},border{.25f,.28f,.30f,1};
        RGBA background{.08f,.09f,.10f,1},titlebar{.08f,.09f,.10f,1};
        float rounding=6;
        bool operator==(const Style&) const = default;
    };
    const char* Name(Kind kind);
    inline constexpr const char* SignalNames[]={"OnClick","OnChange","OnSubmit","OnTabChanged"};
    bool ValidIdentifier(const std::string& value);
    struct Widget
    {
        int id=0, parentPage=0; Kind kind=Kind::Button;
        int navSize=44, pageGap=8;
        NovaDesignedLayout::Rules layout;
        int x=20,y=20,width=160,height=34;
        std::array<char,128> text{},input{},tooltip{};
        std::array<char,64> stateName{};
        std::array<std::array<char,64>,4> handlers{};
        float fontSize=0, opacity=1;
        bool checked=false,accent=true;
        float value=50;
        float minimum=0,maximum=100,step=1,low=25,high=75;
        bool enabled=true,showLabel=true,showValue=true,option=false,readOnly=false;
        int variant=0,icon=0,choice=0,count=5;
        int year=2026,month=12,day=15,hour=12,minute=0;
        RGBA color{.30f,.65f,.80f,1};
        Style style;
        std::array<char,512> items{"First|Second|Third"};
        bool operator==(const Widget&) const = default;
    };
    struct WindowChrome
    {
        bool enabled=false,showMinimize=true,showMaximize=true,showClose=true;
        bool centerTitle=false,showIcon=false,showSymbols=true,symbolsOnHover=false;
        int icon=0,height=36,buttonSize=13,buttonSpacing=9,padding=12,iconSize=18;
        RGBA minimizeColor{1,.737f,.18f,1},maximizeColor{.157f,.784f,.251f,1},closeColor{1,.373f,.341f,1};
        bool operator==(const WindowChrome&) const = default;
    };
    struct Document
    {
        int width=640,height=420,nextId=1,theme=6,nextPageId=1;
        bool animations=true,responsive=false,resizable=true;
        NovaDesignedLayout::Settings layout;
        WindowChrome chrome;
        std::array<char,128> title{};
        Style style;
        std::vector<Widget> widgets;
        std::vector<Page> pages;
        Document();
        bool operator==(const Document&) const = default;
        Widget& Add(Kind kind,int x,int y,int parentPage=0);
        const Widget* Find(int id) const;
        const Page* FindPage(int id) const;
        Page* FindPage(int id);
        std::vector<const Page*> PagesOf(int owner) const;
        int AddPage(int owner,const char* title);
        bool EnablePages(int owner);
        bool DeletePage(int pageId);
        bool ReorderPage(int pageId,int direction);
        bool CanMove(int widgetId,int pageId) const;
        bool Move(int widgetId,int pageId,int x,int y);
        int Duplicate(int widgetId);
        Rect Area(int pageId) const;
        const NovaDesignedLayout::Settings& LayoutSettings(int pageId) const;
        NovaDesignedLayout::Settings& LayoutSettings(int pageId);
        bool Managed(const Widget& w) const;
        bool ValidStateName(const Widget& w) const;
        std::string MemberName(const Widget& w) const;
        void MakeUniqueStateName(Widget& w) const;
        Document Resolve(int actualWidth,int actualHeight) const;
        void ClampTree();
        bool ValidateTree() const;
        int Hit(int x,int y,int pageId) const;
        Widget* Find(int id);
        void Remove(int id);
        void Clamp(Widget& w) const;
        int Hit(int x,int y) const {return Hit(x,y,0);}
    };
    struct ProjectWindow
    {
        int id=1;
        bool initiallyOpen=true;
        std::array<char,64> codeName{};
        Document document;
        bool operator==(const ProjectWindow&) const = default;
    };
    struct Project
    {
        static constexpr size_t Limit=32;
        int activeId=1,nextId=2;
        std::vector<ProjectWindow> windows{ProjectWindow{}};
        ProjectWindow* Find(int id);
        const ProjectWindow* Find(int id) const;
        int Add(const Document* duplicate=nullptr);
        bool Remove(int id);
        bool ValidName(const ProjectWindow& window) const;
        std::string MemberName(const ProjectWindow& window) const;
        bool Validate() const;
    };
    bool SaveProject(const Project& project,std::ostream& out);
    bool LoadProject(Project& project,std::istream& in);
    std::string GenerateProject(const Project& project);
    std::string GenerateMain(const Project& project,const std::string& headerName="DesignedUI.hpp");
    std::string HandlerName(const Widget& w,int signal);
    PageLayout LayoutFor(const Widget& w);
    std::vector<std::string> SplitItems(const char* input);
    std::vector<float> ParseSamples(const char* input);
    std::string Generate(const Document& doc);
    bool Save(const Document& doc,std::ostream& out);
    bool Load(Document& doc,std::istream& in);
}
