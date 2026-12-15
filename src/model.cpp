#include "model.hpp"
#include "widgets_designer.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <iomanip>
#include <sstream>
#include <cstring>
#include <unordered_set>
#include <functional>

namespace Designer
{
    const char* Name(Kind k){return k>=Kind::Label&&k<Kind::Count?Info(k).name:"Unknown";}
    bool ValidIdentifier(const std::string& value)
    {
        if(value.empty()||value.size()>63||value.find("__")!=std::string::npos)return false;
        auto alpha=[](char c){return (c>='a'&&c<='z')||(c>='A'&&c<='Z');};
        if(!alpha(value[0]))return false;
        for(char c:value)if(!alpha(c)&&!(c>='0'&&c<='9')&&c!='_')return false;
        static const std::unordered_set<std::string> reserved={
            "alignas","alignof","and","and_eq","asm","auto","bitand","bitor","bool","break","case","catch","char","char8_t","char16_t","char32_t","class","compl","concept","const","consteval","constexpr","constinit","const_cast","continue","co_await","co_return","co_yield","decltype","default","delete","do","double","dynamic_cast","else","enum","explicit","export","extern","false","float","for","friend","goto","if","inline","int","long","mutable","namespace","new","noexcept","not","not_eq","nullptr","operator","or","or_eq","private","protected","public","register","reinterpret_cast","requires","return","short","signed","sizeof","static","static_assert","static_cast","struct","switch","template","this","thread_local","throw","true","try","typedef","typeid","typename","union","unsigned","using","virtual","void","volatile","wchar_t","while","xor","xor_eq","import","module","final","override","min","max","interface","near","far","DesignedUIState","DesignedUIEvents"
        };
        return !reserved.count(value);
    }
    bool Document::ValidStateName(const Widget& w) const
    {
        std::string name=w.stateName.data();
        if(name.empty())return true;
        if(!ValidIdentifier(name)||name=="events"||name=="drops"||name=="windowAction"||name=="windowMaximized"||name=="windowMinimized"||name.rfind("widget_",0)==0)return false;
        for(const auto& other:widgets)if(other.id!=w.id&&name==other.stateName.data())return false;
        return true;
    }
    std::string Document::MemberName(const Widget& w) const
    {return *w.stateName.data()&&ValidStateName(w)?w.stateName.data():"widget_"+std::to_string(w.id);}
    void Document::MakeUniqueStateName(Widget& w) const
    {
        if(!*w.stateName.data()||ValidStateName(w))return;
        std::string base=w.stateName.data();if(base.size()>53)base.resize(53);
        if(!ValidIdentifier(base)||base=="events"||base=="drops"||base=="windowAction"||base=="windowMaximized"||base=="windowMinimized"||base.rfind("widget_",0)==0){w.stateName[0]=0;return;}
        for(int i=2;i<=1001;++i)
        {
            auto name=base+"_"+std::to_string(i);
            std::snprintf(w.stateName.data(),w.stateName.size(),"%s",name.c_str());
            if(ValidStateName(w))return;
        }
        w.stateName[0]=0;
    }
    std::string HandlerName(const Widget& w,int signal)
    {
        if(signal<0||signal>=4||!(EventCapabilities(w.kind)&(1u<<signal)))return {};
        std::string s=w.handlers[signal].data();return ValidIdentifier(s)?s:std::string{};
    }
    Document::Document(){std::snprintf(title.data(),title.size(),"My Application");}
    Widget& Document::Add(Kind kind,int x,int y,int parentPage)
    {
        Widget w;w.id=nextId++;w.kind=kind;w.x=x;w.y=y;w.parentPage=FindPage(parentPage)?parentPage:0;
        const auto& info=Info(kind);w.width=info.width;w.height=info.height;
        std::snprintf(w.text.data(),w.text.size(),"%s",info.name);
        if(kind==Kind::Label)std::snprintf(w.text.data(),128,"Your heading");
        if(kind==Kind::TextBox){std::snprintf(w.text.data(),128,"Enter text");w.showLabel=false;}
        if(kind==Kind::Slider)std::snprintf(w.text.data(),128,"Volume");
        if(kind==Kind::IconButton||kind==Kind::Image||kind==Kind::ImageButton||kind==Kind::FloatingAction)w.icon=kind==Kind::FloatingAction?3:12;
        if(kind==Kind::TreeNode||kind==Kind::Accordion||kind==Kind::Collapsible)w.checked=true;
        if(kind==Kind::TitleBar){w.checked=true;w.icon=8;}
        if(kind==Kind::Columns)w.count=3;
        if(kind==Kind::Tabs||kind==Kind::Split||kind==Kind::ColorPicker||kind==Kind::Skeleton||kind==Kind::Rating)w.option=true;
        if(kind==Kind::Card||kind==Kind::TreeNode||kind==Kind::Accordion||kind==Kind::Collapsible||kind==Kind::Split)std::snprintf(w.input.data(),128,"Content");
        if(kind==Kind::Confirm)std::snprintf(w.input.data(),128,"Continue?");
        if(kind==Kind::FileDrop)std::snprintf(w.input.data(),128,"Drop files here");
        if(kind==Kind::DataTable)std::snprintf(w.input.data(),128,"Value");
        if(kind==Kind::Chart||kind==Kind::MiniGraph)std::snprintf(w.items.data(),512,"12|38|28|58|42|75|60|82");
        if(SupportsPages(kind)){w.width=parentPage?320:480;w.height=parentPage?140:280;if(kind==Kind::Sidebar)w.navSize=140;}
        Clamp(w);widgets.push_back(w);
        if(SupportsPages(kind)){int id=w.id;AddPage(id,"General");AddPage(id,"Settings");}
        return widgets.back();
    }
    Widget* Document::Find(int id){for(auto& w:widgets)if(w.id==id)return &w;return nullptr;}
    const Widget* Document::Find(int id) const {for(const auto& w:widgets)if(w.id==id)return &w;return nullptr;}
    Page* Document::FindPage(int id){for(auto& p:pages)if(p.id==id)return &p;return nullptr;}
    const Page* Document::FindPage(int id) const{for(const auto& p:pages)if(p.id==id)return &p;return nullptr;}
    std::vector<const Page*> Document::PagesOf(int owner) const
    {std::vector<const Page*> result;for(const auto& p:pages)if(p.owner==owner)result.push_back(&p);return result;}
    PageLayout LayoutFor(const Widget& w)
    {
        auto r=NovaDesignedLayout::Split(w.width,w.height,w.kind==Kind::Sidebar||(w.kind==Kind::Tabs&&!w.option),w.navSize,w.pageGap);
        return {r.navigation,r.body};
    }
    Rect Document::Area(int pageId) const
    {
        auto* p=FindPage(pageId);auto* owner=p?Find(p->owner):nullptr;
        if(!owner)return {0,0,width,height};auto r=LayoutFor(*owner).body;return {0,0,r.width,r.height};
    }
    const NovaDesignedLayout::Settings& Document::LayoutSettings(int pageId) const
    {auto* p=FindPage(pageId);return p?p->layout:layout;}
    NovaDesignedLayout::Settings& Document::LayoutSettings(int pageId)
    {auto* p=FindPage(pageId);return p?p->layout:layout;}
    bool Document::Managed(const Widget& w) const
    {return LayoutSettings(w.parentPage).mode!=0||w.layout.dock!=0||w.layout.widthPolicy!=0||w.layout.heightPolicy!=0;}
    Document Document::Resolve(int actualWidth,int actualHeight) const
    {
        Document result=*this;result.width=std::clamp(actualWidth,1,32768);result.height=std::clamp(actualHeight,1,32768);
        std::function<void(int,int,int)> visit=[&](int page,int width,int height)
        {
            std::vector<NovaDesignedLayout::Item> specs;std::vector<size_t> indexes;
            for(size_t i=0;i<widgets.size();++i)if(widgets[i].parentPage==page)
            {
                const auto& w=widgets[i];const auto& info=Info(w.kind);
                specs.push_back({{w.x,w.y,w.width,w.height},w.layout,info.width,info.height});indexes.push_back(i);
            }
            auto nominal=Area(page);
            auto rects=NovaDesignedLayout::Solve(width,height,nominal.width,nominal.height,LayoutSettings(page),specs);
            for(size_t i=0;i<indexes.size();++i)
            {
                auto& w=result.widgets[indexes[i]];auto r=rects[i];w.x=r.x;w.y=r.y;w.width=r.width;w.height=r.height;
                auto body=LayoutFor(w).body;
                for(auto* p:PagesOf(w.id))visit(p->id,body.width,body.height);
            }
        };
        visit(0,result.width,result.height);return result;
    }
    int Document::AddPage(int owner,const char* title)
    {
        auto* w=Find(owner);if(!w||!SupportsPages(w->kind)||PagesOf(owner).size()>=16||pages.size()>=16000)return 0;
        int depth=0;for(int parent=w->parentPage;parent;){auto* p=FindPage(parent);if(!p||++depth>=16)return 0;auto* a=Find(p->owner);if(!a)return 0;parent=a->parentPage;}
        Page p;p.id=nextPageId++;p.owner=owner;std::snprintf(p.title.data(),p.title.size(),"%s",title&&*title?title:"Page");
        pages.push_back(p);return p.id;
    }
    bool Document::EnablePages(int owner)
    {
        auto* w=Find(owner);if(!w||!SupportsPages(w->kind)||!PagesOf(owner).empty())return false;
        auto labels=SplitItems(w->items.data());
        w->width=std::max(w->width,400);w->height=std::max(w->height,240);
        if(w->kind==Kind::Sidebar||(w->kind==Kind::Tabs&&!w->option))w->navSize=140;
        for(auto& label:labels)AddPage(owner,label.c_str());
        ClampTree();return !PagesOf(owner).empty();
    }
    bool Document::DeletePage(int pageId)
    {
        auto* p=FindPage(pageId);if(!p)return false;int owner=p->owner;
        auto before=PagesOf(owner);if(before.size()<=1)return false;
        auto* w=Find(owner);int selected=w?before[std::clamp(w->choice,0,int(before.size())-1)]->id:0;
        std::vector<int> children;for(auto& child:widgets)if(child.parentPage==pageId)children.push_back(child.id);
        for(int id:children)Remove(id);
        pages.erase(std::remove_if(pages.begin(),pages.end(),[&](const Page& a){return a.id==pageId;}),pages.end());
        auto after=PagesOf(owner);if((w=Find(owner))){w->choice=std::clamp(w->choice,0,int(after.size())-1);for(int i=0;i<int(after.size());++i)if(after[i]->id==selected)w->choice=i;}
        return true;
    }
    bool Document::ReorderPage(int pageId,int direction)
    {
        auto* p=FindPage(pageId);if(!p||direction==0)return false;int owner=p->owner;auto* w=Find(owner);
        auto before=PagesOf(owner);int selected=before[std::clamp(w->choice,0,int(before.size())-1)]->id;
        int pos=0;while(pos<int(before.size())&&before[pos]->id!=pageId)++pos;
        int target=pos+(direction<0?-1:1);if(target<0||target>=int(before.size()))return false;
        int other=before[target]->id;std::swap(*FindPage(pageId),*FindPage(other));
        auto after=PagesOf(owner);for(int i=0;i<int(after.size());++i)if(after[i]->id==selected)w->choice=i;
        return true;
    }
    void Document::Remove(int id)
    {
        std::unordered_set<int> removed{id};std::unordered_set<int> pageIds;
        bool changed=true;while(changed){changed=false;for(const auto& p:pages)if(removed.count(p.owner))changed|=pageIds.insert(p.id).second;
            for(const auto& w:widgets)if(pageIds.count(w.parentPage))changed|=removed.insert(w.id).second;}
        widgets.erase(std::remove_if(widgets.begin(),widgets.end(),[&](const Widget& w){return removed.count(w.id)!=0;}),widgets.end());
        pages.erase(std::remove_if(pages.begin(),pages.end(),[&](const Page& p){return pageIds.count(p.id)!=0;}),pages.end());
    }
    bool Document::CanMove(int widgetId,int pageId) const
    {
        auto* w=Find(widgetId);if(!w)return false;
        if(pageId&&!FindPage(pageId))return false;
        int depth=0;for(int p=pageId;p;){auto* page=FindPage(p);if(!page||page->owner==widgetId||++depth>16)return false;
            auto* owner=Find(page->owner);if(!owner)return false;p=owner->parentPage;}
        // Account for nesting below the moved widget.
        std::function<int(int)> subtree=[&](int owner){int d=0;for(const auto& p:pages)if(p.owner==owner){d=std::max(d,1);for(const auto& c:widgets)if(c.parentPage==p.id)d=std::max(d,1+subtree(c.id));}return d;};
        return depth+subtree(widgetId)<=16;
    }
    bool Document::Move(int widgetId,int pageId,int x,int y)
    {
        if(!CanMove(widgetId,pageId))return false;auto* w=Find(widgetId);w->parentPage=pageId;w->x=x;w->y=y;ClampTree();return true;
    }
    int Document::Duplicate(int id)
    {
        auto* src=Find(id);if(!src)return 0;
        Document original=*this;
        std::function<int(int,int,bool)> clone=[&](int old,int parent,bool offset)->int
        {
            if(widgets.size()>=1000)return 0;auto* source=original.Find(old);if(!source)return 0;
            Widget copy=*source;copy.id=nextId++;copy.parentPage=parent;if(offset){copy.x+=16;copy.y+=16;}
            int newId=copy.id;MakeUniqueStateName(copy);widgets.push_back(copy);
            for(const auto* p:original.PagesOf(old)){int newPage=AddPage(newId,p->title.data());if(!newPage)return 0;FindPage(newPage)->title=p->title;FindPage(newPage)->layout=p->layout;
                for(const auto& c:original.widgets)if(c.parentPage==p->id&&!clone(c.id,newPage,false))return 0;}
            return newId;
        };
        int result=clone(id,src->parentPage,true);if(!result){*this=std::move(original);return 0;}ClampTree();return result;
    }
    bool Document::ValidateTree() const
    {
        std::unordered_set<int> ids,pageIds;
        for(const auto& w:widgets)if(w.id<=0||!ids.insert(w.id).second)return false;
        for(const auto& p:pages){auto* owner=Find(p.owner);if(p.id<=0||!pageIds.insert(p.id).second||!owner||!SupportsPages(owner->kind)||PagesOf(p.owner).size()>16)return false;}
        for(const auto& w:widgets)
        {
            std::unordered_set<int> seen{w.id};int depth=0;
            for(int p=w.parentPage;p;){auto* page=FindPage(p);if(!page||!seen.insert(page->owner).second||++depth>16)return false;auto* owner=Find(page->owner);if(!owner)return false;p=owner->parentPage;}
        }
        return true;
    }
    void Document::ClampTree()
    {
        std::function<void(int,int)> visit=[&](int page,int depth){if(depth>16)return;for(auto& w:widgets)if(w.parentPage==page){Clamp(w);for(const auto* p:PagesOf(w.id))visit(p->id,depth+1);}};
        visit(0,0);
    }
    static float Safe(float v,float fallback,float min,float max){return std::isfinite(v)?std::clamp(v,min,max):fallback;}
    static void FixColor(RGBA& c){for(float& v:c)v=Safe(v,1,0,1);}
    static void FixStyle(Style& st){st.mask&=127;FixColor(st.accent);FixColor(st.surface);FixColor(st.text);FixColor(st.border);FixColor(st.background);FixColor(st.titlebar);st.rounding=Safe(st.rounding,6,0,40);}
    std::vector<std::string> SplitItems(const char* input)
    {
        std::vector<std::string> result; std::stringstream s(input);std::string item;
        while(result.size()<16&&std::getline(s,item,'|'))if(!item.empty())result.push_back(item);
        if(result.empty())result.push_back("Item");return result;
    }
    std::vector<float> ParseSamples(const char* input)
    {
        std::vector<float> result;std::stringstream s(input);s.imbue(std::locale::classic());std::string item;
        while(result.size()<64&&std::getline(s,item,'|')){std::istringstream v(item);v.imbue(std::locale::classic());float f;if(v>>f&&std::isfinite(f))result.push_back(std::clamp(f,-100000.f,100000.f));}
        if(result.empty())result.push_back(0);if(result.size()==1)result.push_back(result[0]);return result;
    }
    void Document::Clamp(Widget& w) const
    {
        const auto area=Area(w.parentPage);w.width=std::clamp(w.width,1,area.width);w.height=std::clamp(w.height,1,area.height);
        w.x=std::clamp(w.x,0,std::max(0,area.width-w.width));w.y=std::clamp(w.y,0,std::max(0,area.height-w.height));
        w.navSize=std::clamp(w.navSize,1,1200);w.pageGap=std::clamp(w.pageGap,0,64);
        w.minimum=Safe(w.minimum,0,-100000,100000);w.maximum=Safe(w.maximum,100,-100000,100000);
        if(w.maximum<w.minimum)w.maximum=w.minimum;
        bool range=Has(w.kind,P_range);
        float lo=range?w.minimum:0,hi=range?w.maximum:100;
        w.value=Safe(w.value,std::clamp(50.f,lo,hi),lo,hi);w.low=Safe(w.low,lo,lo,hi);w.high=Safe(w.high,hi,w.low,hi);
        w.step=Safe(w.step,1,0,100000);
        int maxVariant=w.kind==Kind::TextBox||w.kind==Kind::Status?3:w.kind==Kind::Loading?1:2;
        w.variant=std::clamp(w.variant,0,maxVariant);w.icon=std::clamp(w.icon,0,16);
        w.count=std::clamp(w.count,1,w.kind==Kind::Rating?10:w.kind==Kind::Columns?16:100);
        int choices=(w.kind==Kind::Pagination)?w.count-1:(w.kind==Kind::Rating)?w.count:int(SplitItems(w.items.data()).size())-1;
        auto owned=PagesOf(w.id);if(!owned.empty())choices=int(owned.size())-1;w.choice=std::clamp(w.choice,0,std::max(0,choices));
        w.year=std::clamp(w.year,1,9999);w.month=std::clamp(w.month,1,12);w.day=std::clamp(w.day,1,Nova::DaysInMonth(w.year,w.month));w.hour=std::clamp(w.hour,0,23);w.minute=std::clamp(w.minute,0,59);
        w.fontSize=Safe(w.fontSize,0,0,72);w.opacity=Safe(w.opacity,1,0.05f,1);FixColor(w.color);FixStyle(w.style);
    }
    int Document::Hit(int x,int y,int pageId) const
    {
        for(auto it=widgets.rbegin();it!=widgets.rend();++it)if(it->parentPage==pageId&&x>=it->x&&x<it->x+it->width&&y>=it->y&&y<it->y+it->height)return it->id;
        return 0;
    }
    static void WriteColor(std::ostream& o,const RGBA& c){for(float v:c)o<<' '<<v;}
    static bool ReadColor(std::istream& in,RGBA& c){for(float& v:c)if(!(in>>v)||!std::isfinite(v))return false;FixColor(c);return true;}
    static void WriteStyle(std::ostream& o,const Style& s)
    {o<<' '<<s.mask<<' '<<s.rounding;WriteColor(o,s.accent);WriteColor(o,s.surface);WriteColor(o,s.text);WriteColor(o,s.border);WriteColor(o,s.background);WriteColor(o,s.titlebar);}
    static bool ReadStyle(std::istream& in,Style& s)
    {if(!(in>>s.mask>>s.rounding)||!std::isfinite(s.rounding)||!ReadColor(in,s.accent)||!ReadColor(in,s.surface)||!ReadColor(in,s.text)||!ReadColor(in,s.border)||!ReadColor(in,s.background)||!ReadColor(in,s.titlebar))return false;FixStyle(s);return true;}
    bool Save(const Document& d,std::ostream& o)
    {
        o.imbue(std::locale::classic());o<<std::setprecision(9);
        o<<"NOVA-DESIGN 7\n"<<d.width<<' '<<d.height<<' '<<std::quoted(d.title.data())<<' '<<d.theme<<' '<<d.animations;WriteStyle(o,d.style);o<<'\n'<<d.widgets.size()<<'\n';
        for(const auto& w:d.widgets)
        {
            o<<w.id<<' '<<int(w.kind)<<' '<<w.x<<' '<<w.y<<' '<<w.width<<' '<<w.height<<' '<<w.checked<<' '<<w.accent<<' '<<w.value<<' '<<std::quoted(w.text.data())<<' '<<std::quoted(w.input.data())<<' '
              <<w.minimum<<' '<<w.maximum<<' '<<w.step<<' '<<w.low<<' '<<w.high<<' '<<w.enabled<<' '<<w.showLabel<<' '<<w.showValue<<' '<<w.option<<' '<<w.readOnly<<' '<<w.variant<<' '<<w.icon<<' '<<w.choice<<' '<<w.count<<' '<<w.year<<' '<<w.month<<' '<<w.day<<' '<<w.hour<<' '<<w.minute<<' '<<std::quoted(w.items.data());
            WriteColor(o,w.color);WriteStyle(o,w.style);o<<' '<<w.fontSize<<' '<<w.opacity<<' '<<std::quoted(w.tooltip.data())<<' '<<w.parentPage<<' '<<w.navSize<<' '<<w.pageGap<<'\n';
        }
        o<<d.pages.size()<<'\n';for(const auto& p:d.pages)o<<p.id<<' '<<p.owner<<' '<<std::quoted(p.title.data())<<'\n';
        auto writeSettings=[&](const NovaDesignedLayout::Settings& l){o<<l.mode<<' '<<l.padding<<' '<<l.gap<<' '<<l.columns<<'\n';};
        o<<d.responsive<<' ';writeSettings(d.layout);
        for(const auto& w:d.widgets)o<<w.layout.anchors<<' '<<w.layout.dock<<' '<<w.layout.widthPolicy<<' '<<w.layout.heightPolicy<<'\n';
        for(const auto& p:d.pages)writeSettings(p.layout);
        for(const auto& w:d.widgets)
        {
            o<<std::quoted(w.stateName.data());
            for(const auto& event:w.handlers)o<<' '<<std::quoted(event.data());
            o<<'\n';
        }
        const auto& c=d.chrome;
        o<<c.enabled<<' '<<c.showMinimize<<' '<<c.showMaximize<<' '<<c.showClose<<' '<<c.centerTitle<<' '<<c.showIcon<<' '<<c.showSymbols<<' '<<c.symbolsOnHover<<' '<<c.icon<<' '<<c.height<<' '<<c.buttonSize<<' '<<c.buttonSpacing<<' '<<c.padding<<' '<<c.iconSize;
        WriteColor(o,c.minimizeColor);WriteColor(o,c.maximizeColor);WriteColor(o,c.closeColor);o<<'\n'<<d.resizable<<'\n';
        return bool(o);
    }
    static bool LoadDocumentBody(Document& d,std::istream& in,int version)
    {
        Document tmp;std::string title;size_t count=0;
        if(version<1||version>7||!(in>>tmp.width>>tmp.height>>std::quoted(title))||tmp.width<160||tmp.width>1600||tmp.height<100||tmp.height>1200||title.size()>127)return false;
        if(version>=2){if(!(in>>tmp.theme>>tmp.animations)||tmp.theme<0||tmp.theme>6||!ReadStyle(in,tmp.style))return false;}
        if(!(in>>count)||count>1000)return false;std::snprintf(tmp.title.data(),128,"%s",title.c_str());
        for(size_t i=0;i<count;++i)
        {
            Widget w;int kind;std::string text,input,items;
            if(!(in>>w.id>>kind>>w.x>>w.y>>w.width>>w.height>>w.checked>>w.accent>>w.value>>std::quoted(text)>>std::quoted(input))||w.id<=0||w.id>1000000000||tmp.Find(w.id)||kind<0||kind>=(version==1?6:int(Kind::Count))||text.size()>127||input.size()>127||!std::isfinite(w.value))return false;
            w.kind=Kind(kind);if(w.kind==Kind::TextBox)w.showLabel=false;if(w.kind==Kind::Slider)w.step=0;
            if(version>=2)
            {
                if(!(in>>w.minimum>>w.maximum>>w.step>>w.low>>w.high>>w.enabled>>w.showLabel>>w.showValue>>w.option>>w.readOnly>>w.variant>>w.icon>>w.choice>>w.count>>w.year>>w.month>>w.day>>w.hour>>w.minute>>std::quoted(items))||items.size()>511||!ReadColor(in,w.color)||!ReadStyle(in,w.style))return false;
                std::string tooltip; if(!(in>>w.fontSize>>w.opacity>>std::quoted(tooltip))||tooltip.size()>127)return false;
                std::snprintf(w.tooltip.data(),128,"%s",tooltip.c_str());
                if(version>=3&&!(in>>w.parentPage>>w.navSize>>w.pageGap))return false;
                std::snprintf(w.items.data(),512,"%s",items.c_str());
            }
            std::snprintf(w.text.data(),128,"%s",text.c_str());std::snprintf(w.input.data(),128,"%s",input.c_str());tmp.nextId=std::max(tmp.nextId,w.id+1);tmp.widgets.push_back(w);
        }
        if(version>=3)
        {
            size_t pageCount=0;if(!(in>>pageCount)||pageCount>16000)return false;
            for(size_t i=0;i<pageCount;++i){Page p;std::string title;if(!(in>>p.id>>p.owner>>std::quoted(title))||p.id<=0||p.id>1000000000||title.size()>127)return false;
                std::snprintf(p.title.data(),128,"%s",title.c_str());tmp.nextPageId=std::max(tmp.nextPageId,p.id+1);tmp.pages.push_back(p);}
        }
        if(version>=4)
        {
            auto readSettings=[&](NovaDesignedLayout::Settings& l){return bool(in>>l.mode>>l.padding>>l.gap>>l.columns)&&l.mode>=0&&l.mode<=3&&l.padding>=0&&l.padding<=128&&l.gap>=0&&l.gap<=128&&l.columns>=1&&l.columns<=16;};
            if(!(in>>tmp.responsive)||!readSettings(tmp.layout))return false;
            for(auto& w:tmp.widgets){auto& l=w.layout;if(!(in>>l.anchors>>l.dock>>l.widthPolicy>>l.heightPolicy)||l.anchors<0||l.anchors>15||l.dock<0||l.dock>5||l.widthPolicy<0||l.widthPolicy>2||l.heightPolicy<0||l.heightPolicy>2)return false;}
            for(auto& p:tmp.pages)if(!readSettings(p.layout))return false;
        }
        if(version>=5)
        {
            for(auto& w:tmp.widgets)
            {
                std::string name;if(!(in>>std::quoted(name))||name.size()>=w.stateName.size())return false;
                std::snprintf(w.stateName.data(),w.stateName.size(),"%s",name.c_str());
                for(auto& event:w.handlers){if(!(in>>std::quoted(name))||name.size()>=event.size())return false;std::snprintf(event.data(),event.size(),"%s",name.c_str());}
            }
        }
        if(version>=6)
        {
            auto& c=tmp.chrome;
            if(!(in>>c.enabled>>c.showMinimize>>c.showMaximize>>c.showClose>>c.centerTitle>>c.showIcon>>c.showSymbols>>c.symbolsOnHover>>c.icon>>c.height>>c.buttonSize>>c.buttonSpacing>>c.padding>>c.iconSize)
              ||c.icon<0||c.icon>16||c.height<20||c.height>96||c.buttonSize<4||c.buttonSize>40||c.buttonSpacing<0||c.buttonSpacing>40||c.padding<0||c.padding>64||c.iconSize<4||c.iconSize>64
              ||!ReadColor(in,c.minimizeColor)||!ReadColor(in,c.maximizeColor)||!ReadColor(in,c.closeColor))return false;
        }
        if(version>=7&&!(in>>tmp.resizable))return false;
        if(!tmp.ValidateTree())return false;tmp.ClampTree();d=std::move(tmp);return true;
    }
    bool Load(Document& d,std::istream& in)
    {
        in.imbue(std::locale::classic());std::string magic;int version=0;
        return bool(in>>magic>>version)&&magic=="NOVA-DESIGN"&&LoadDocumentBody(d,in,version);
    }
    const ProjectWindow* Project::Find(int id) const
    {for(const auto& w:windows)if(w.id==id)return &w;return nullptr;}
    ProjectWindow* Project::Find(int id)
    {for(auto& w:windows)if(w.id==id)return &w;return nullptr;}
    int Project::Add(const Document* duplicate)
    {
        if(windows.size()>=Limit||nextId>=1000000000)return 0;
        ProjectWindow w;w.id=nextId++;
        if(duplicate)w.document=*duplicate;
        else std::snprintf(w.document.title.data(),w.document.title.size(),"Window %d",w.id);
        windows.push_back(std::move(w));return windows.back().id;
    }
    bool Project::Remove(int id)
    {
        if(windows.size()<=1||!Find(id))return false;
        windows.erase(std::remove_if(windows.begin(),windows.end(),[&](const auto& w){return w.id==id;}),windows.end());
        if(activeId==id)activeId=windows.front().id;return true;
    }
    bool Project::ValidName(const ProjectWindow& window) const
    {
        std::string name=window.codeName.data();
        if(name.empty())return true;
        if(!ValidIdentifier(name)||name=="ProjectState"||name.rfind("window_",0)==0||name.rfind("Window_",0)==0)return false;
        for(const auto& w:windows)if(w.id!=window.id&&name==w.codeName.data())return false;
        return true;
    }
    std::string Project::MemberName(const ProjectWindow& window) const
    {return *window.codeName.data()&&ValidName(window)?window.codeName.data():"window_"+std::to_string(window.id);}
    bool Project::Validate() const
    {
        if(windows.empty()||windows.size()>Limit||!Find(activeId)||nextId<2||nextId>1000000000)return false;
        std::unordered_set<int> ids;
        for(const auto& w:windows)if(w.id<1||w.id>=nextId||!ids.insert(w.id).second||!w.document.ValidateTree())return false;
        return true;
    }
    bool SaveProject(const Project& project,std::ostream& out)
    {
        if(!project.Validate())return false;
        out.imbue(std::locale::classic());
        out<<"NOVA-PROJECT 1\n"<<project.activeId<<' '<<project.nextId<<' '<<project.windows.size()<<'\n';
        for(const auto& w:project.windows)
        {
            out<<w.id<<' '<<w.initiallyOpen<<' '<<std::quoted(w.codeName.data())<<'\n';
            if(!Save(w.document,out))return false;
        }
        return bool(out);
    }
    bool LoadProject(Project& project,std::istream& in)
    {
        in.imbue(std::locale::classic());std::string magic;int version=0;
        if(!(in>>magic>>version))return false;
        Project tmp;
        if(magic=="NOVA-DESIGN")
        {
            if(!LoadDocumentBody(tmp.windows.front().document,in,version))return false;
        }
        else
        {
            if(magic!="NOVA-PROJECT"||version!=1)return false;
            size_t count=0;if(!(in>>tmp.activeId>>tmp.nextId>>count)||count<1||count>Project::Limit)return false;
            tmp.windows.clear();
            for(size_t i=0;i<count;++i)
            {
                ProjectWindow w;std::string name;
                if(!(in>>w.id>>w.initiallyOpen>>std::quoted(name))||name.size()>=w.codeName.size()||!Load(w.document,in))return false;
                std::snprintf(w.codeName.data(),w.codeName.size(),"%s",name.c_str());
                tmp.windows.push_back(std::move(w));
            }
        }
        if(!tmp.Validate())return false;
        in>>std::ws;if(!in.eof())return false;
        project=std::move(tmp);return true;
    }

}
