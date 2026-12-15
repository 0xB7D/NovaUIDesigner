#pragma once
#include "model.hpp"
#include <algorithm>
#include <optional>
#include <functional>
#include <cmath>

namespace Designer
{
    // Bounded document snapshots, one per completed edit gesture.
    struct EditHistory
    {
        std::vector<Document> undo,redo;
        std::optional<Document> pending;
        static constexpr size_t Limit=64;
        static void Push(std::vector<Document>& stack,const Document& doc)
        {
            if(stack.size()>=Limit)stack.erase(stack.begin());
            stack.push_back(doc);
        }
        void Clear(){undo.clear();redo.clear();pending.reset();}
        void Finish(const Document& current)
        {
            if(pending&&*pending!=current){Push(undo,*pending);redo.clear();}
            pending.reset();
        }
        void Observe(const Document& before,const Document& after,bool ongoing)
        {
            if(before!=after&&!pending)pending=before;
            if(!ongoing)Finish(after);
        }
        bool Undo(Document& doc)
        {
            Finish(doc);if(undo.empty())return false;
            Push(redo,doc);doc=std::move(undo.back());undo.pop_back();return true;
        }
        bool Redo(Document& doc)
        {
            Finish(doc);if(redo.empty())return false;
            Push(undo,doc);doc=std::move(redo.back());redo.pop_back();return true;
        }
    };
    struct Positioned {int id,x,y,width,height;};
    inline std::vector<Positioned> Positions(const Document& d,const std::vector<int>& ids)
    {
        std::vector<Positioned> r;
        for(int id:ids)if(auto* w=d.Find(id))r.push_back({id,w->x,w->y,w->width,w->height});
        return r;
    }
    inline Rect Bounds(const std::vector<Positioned>& p)
    {
        if(p.empty())return {};
        int l=p[0].x,t=p[0].y,r=l+p[0].width,b=t+p[0].height;
        for(auto& w:p){l=std::min(l,w.x);t=std::min(t,w.y);r=std::max(r,w.x+w.width);b=std::max(b,w.y+w.height);}
        return {l,t,r-l,b-t};
    }
    inline void Translate(Document& d,const std::vector<Positioned>& source,int dx,int dy)
    {
        if(source.empty())return;
        auto* first=d.Find(source.front().id);if(!first)return;
        auto box=Bounds(source);auto area=d.Area(first->parentPage);
        dx=std::clamp(dx,-box.x,std::max(-box.x,area.width-box.x-box.width));
        dy=std::clamp(dy,-box.y,std::max(-box.y,area.height-box.y-box.height));
        for(auto& p:source)if(auto* w=d.Find(p.id);w&&w->parentPage==first->parentPage){w->x=p.x+dx;w->y=p.y+dy;}
        d.ClampTree();
    }
    enum class AlignEdit { Left,Center,Right,Top,Middle,Bottom,DistributeX,DistributeY,SameWidth,SameHeight };
    inline bool AlignWidgets(Document& d,const std::vector<int>& ids,AlignEdit action)
    {
        auto p=Positions(d,ids);if(p.size()<2)return false;
        auto* first=d.Find(p.front().id);
        for(auto& r:p)if(d.Find(r.id)->parentPage!=first->parentPage)return false;
        auto bounds=Bounds(p);bool horizontal=action==AlignEdit::DistributeX;
        if(horizontal||action==AlignEdit::DistributeY)
        {
            if(p.size()<3)return false;
            std::stable_sort(p.begin(),p.end(),[&](auto& a,auto& b){return horizontal?a.x<b.x:a.y<b.y;});
            int total=0;for(auto& r:p)total+=horizontal?r.width:r.height;
            int space=(horizontal?bounds.width:bounds.height)-total;
            if(space<0)return false; // no room to make non-overlapping equal gaps
            int cursor=horizontal?bounds.x:bounds.y;
            for(size_t i=0;i<p.size();++i)
            {
                auto* w=d.Find(p[i].id);int pos=cursor+int(std::lround(double(space)*i/(p.size()-1)));
                if(horizontal)w->x=pos;else w->y=pos;
                cursor+=horizontal?p[i].width:p[i].height;
            }
        }
        else for(auto& r:p)
        {
            auto* w=d.Find(r.id);
            switch(action)
            {
                case AlignEdit::Left:w->x=bounds.x;break;
                case AlignEdit::Center:w->x=bounds.x+(bounds.width-w->width)/2;break;
                case AlignEdit::Right:w->x=bounds.x+bounds.width-w->width;break;
                case AlignEdit::Top:w->y=bounds.y;break;
                case AlignEdit::Middle:w->y=bounds.y+(bounds.height-w->height)/2;break;
                case AlignEdit::Bottom:w->y=bounds.y+bounds.height-w->height;break;
                case AlignEdit::SameWidth:w->width=p.front().width;break;
                case AlignEdit::SameHeight:w->height=p.front().height;break;
                default:break;
            }
        }
        d.ClampTree();return true;
    }
    // Clipboard stores a detached copy of the selected roots and their complete
    // page trees. Pasting is atomic and allocates new widget and page IDs.
    struct WidgetClipboard
    {
        Document source;
        std::vector<int> roots;
        bool Empty()const{return roots.empty();}
        void Copy(const Document& d,const std::vector<int>& ids)
        {
            roots.clear();for(const auto& w:d.widgets)if(std::find(ids.begin(),ids.end(),w.id)!=ids.end())roots.push_back(w.id);
            if(!roots.empty())source=d;
        }
        std::vector<int> Paste(Document& target,int page,int offset=16)const
        {
            if(Empty()||(page&&!target.FindPage(page)))return {};
            Document copy=target;
            std::function<int(int,int,bool)> clone=[&](int id,int parent,bool root)->int
            {
                const auto* old=source.Find(id);
                if(!old||copy.widgets.size()>=1000)return 0;
                Widget w=*old;w.id=copy.nextId++;w.parentPage=parent;
                if(root){w.x+=offset;w.y+=offset;}
                copy.MakeUniqueStateName(w);copy.widgets.push_back(w);
                for(const auto* p:source.PagesOf(id))
                {
                    int np=copy.AddPage(w.id,p->title.data());if(!np)return 0;
                    copy.FindPage(np)->title=p->title;copy.FindPage(np)->layout=p->layout;
                    for(const auto& child:source.widgets)if(child.parentPage==p->id&&!clone(child.id,np,false))return 0;
                }
                return w.id;
            };
            std::vector<int> result;
            for(int id:roots){int n=clone(id,page,true);if(!n)return {};result.push_back(n);}
            if(!copy.ValidateTree())return {};
            // If the group fits, clamp the whole group rather than stacking
            // individual controls against the edge of the destination page.
            auto positions=Positions(copy,result);auto box=Bounds(positions);auto area=copy.Area(page);
            if(box.width<=area.width&&box.height<=area.height)
            {
                int dx=std::clamp(box.x,0,area.width-box.width)-box.x;
                int dy=std::clamp(box.y,0,area.height-box.height)-box.y;
                for(auto& pos:positions){auto* w=copy.Find(pos.id);w->x+=dx;w->y+=dy;}
            }
            copy.ClampTree();
            target=std::move(copy);return result;
        }
    };
}
