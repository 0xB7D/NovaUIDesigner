R"NOVA_LAYOUT(#include <algorithm>
#include <vector>

// The designer embeds this exact solver into generated C++.
namespace NovaDesignedLayout
{
    struct Rect { int x=0,y=0,width=0,height=0; };
    struct Settings
    {
        int mode=0,padding=0,gap=8,columns=2; // absolute, horizontal, vertical, grid
        bool operator==(const Settings&) const = default;
    };
    struct Rules
    {
        int anchors=5,dock=0,widthPolicy=0,heightPolicy=0; // left/right/top/bottom bitmask; fixed/auto/expand
        bool operator==(const Rules&) const = default;
    };
    struct Item { Rect rect; Rules rules; int preferredWidth=1,preferredHeight=1; };
    inline Rect Fit(Rect r,Rect a)
    {
        r.width=std::min(std::max(0,r.width),a.width);
        r.height=std::min(std::max(0,r.height),a.height);
        r.x=std::clamp(r.x,a.x,a.x+a.width-r.width);
        r.y=std::clamp(r.y,a.y,a.y+a.height-r.height);
        return r;
    }
    inline int Preferred(int original,int automatic,int policy)
    {return std::max(1,policy==1?automatic:original);}
    inline std::vector<Rect> Solve(int width,int height,int referenceWidth,int referenceHeight,Settings settings,const std::vector<Item>& items)
    {
        width=std::clamp(width,0,32768);height=std::clamp(height,0,32768);
        int px=std::clamp(settings.padding,0,width/2),py=std::clamp(settings.padding,0,height/2);
        Rect free{px,py,width-2*px,height-2*py};
        std::vector<Rect> result(items.size());std::vector<size_t> flow;
        int gap=std::max(0,settings.gap);
        // Docked items consume the available rectangle in hierarchy order.
        for(size_t i=0;i<items.size();++i)
        {
            const auto& item=items[i];int dock=item.rules.dock;
            if(!dock){flow.push_back(i);continue;}
            if(free.width<=0||free.height<=0)continue;
            Rect r=free;
            if(dock==1||dock==2)
            {
                r.width=std::min(free.width,Preferred(item.rect.width,item.preferredWidth,item.rules.widthPolicy));
                if(dock==2)r.x=free.x+free.width-r.width;
                int taken=std::min(free.width,r.width+gap);
                if(dock==1)free.x+=taken;
                free.width-=taken;
            }
            else if(dock==3||dock==4)
            {
                r.height=std::min(free.height,Preferred(item.rect.height,item.preferredHeight,item.rules.heightPolicy));
                if(dock==4)r.y=free.y+free.height-r.height;
                int taken=std::min(free.height,r.height+gap);
                if(dock==3)free.y+=taken;
                free.height-=taken;
            }
            else {free.width=free.height=0;}
            result[i]=r;
        }
        if(flow.empty()||free.width<=0||free.height<=0)return result;
        if(settings.mode==0)
        {
            for(size_t i:flow)
            {
                const auto& it=items[i];Rect r=it.rect;int dx=width-referenceWidth,dy=height-referenceHeight;
                const int a=it.rules.anchors;
                r.width=Preferred(r.width,it.preferredWidth,it.rules.widthPolicy);
                r.height=Preferred(r.height,it.preferredHeight,it.rules.heightPolicy);
                if((a&3)==3)r.width+=dx;else if(a&2)r.x+=dx;else if(!(a&1))r.x+=dx/2;
                if((a&12)==12)r.height+=dy;else if(a&8)r.y+=dy;else if(!(a&4))r.y+=dy/2;
                r.width=std::max(1,r.width);r.height=std::max(1,r.height);
                if(it.rules.widthPolicy==2&&((a&3)!=3))r.width=std::max(1,free.x+free.width-r.x);
                if(it.rules.heightPolicy==2&&((a&12)!=12))r.height=std::max(1,free.y+free.height-r.y);
                result[i]=Fit(r,free);
            }
            return result;
        }
        if(settings.mode==3)
        {
            int cols=std::clamp(settings.columns,1,int(flow.size()));
            int rows=(int(flow.size())+cols-1)/cols;
            int gx=cols>1?std::min(gap,free.width/(cols-1)):0,gy=rows>1?std::min(gap,free.height/(rows-1)):0;
            int usableW=std::max(0,free.width-gx*(cols-1)),usableH=std::max(0,free.height-gy*(rows-1));
            for(int j=0;j<int(flow.size());++j)
            {
                int col=j%cols,row=j/cols;
                Rect cell{free.x+col*gx+usableW*col/cols,free.y+row*gy+usableH*row/rows,
                    usableW*(col+1)/cols-usableW*col/cols,usableH*(row+1)/rows-usableH*row/rows};
                const auto& it=items[flow[j]];Rect r=cell;
                if(it.rules.widthPolicy!=2)r.width=std::min(cell.width,Preferred(it.rect.width,it.preferredWidth,it.rules.widthPolicy));
                if(it.rules.heightPolicy!=2)r.height=std::min(cell.height,Preferred(it.rect.height,it.preferredHeight,it.rules.heightPolicy));
                result[flow[j]]=r;
            }
            return result;
        }
        bool horizontal=settings.mode==1;
        int length=horizontal?free.width:free.height,n=int(flow.size());
        int g=n>1?std::min(gap,length/(n-1)):0;
        int available=std::max(0,length-g*(n-1)),fixed=0,expand=0;
        std::vector<int> sizes; sizes.reserve(n);
        for(size_t i:flow)
        {
            const auto& it=items[i];int policy=horizontal?it.rules.widthPolicy:it.rules.heightPolicy;
            int v=Preferred(horizontal?it.rect.width:it.rect.height,horizontal?it.preferredWidth:it.preferredHeight,policy);
            sizes.push_back(policy==2?-1:v);if(policy==2)++expand;else fixed+=v;
        }
        int remaining=std::max(0,available-fixed),usedFixed=0,usedExpanded=0,cursor=horizontal?free.x:free.y;
        for(int j=0;j<n;++j)
        {
            int extent=0;
            if(sizes[j]<0)
            {
                if(expand){extent=remaining*(usedExpanded+1)/expand-remaining*usedExpanded/expand;++usedExpanded;}
            }
            else if(fixed>available&&fixed>0)
            {
                extent=int(1LL*available*(usedFixed+sizes[j])/fixed-1LL*available*usedFixed/fixed);usedFixed+=sizes[j];
            }
            else extent=sizes[j];
            const auto& it=items[flow[j]];Rect r=free;
            if(horizontal){r.x=cursor;r.width=extent;if(it.rules.heightPolicy!=2)r.height=std::min(free.height,Preferred(it.rect.height,it.preferredHeight,it.rules.heightPolicy));}
            else {r.y=cursor;r.height=extent;if(it.rules.widthPolicy!=2)r.width=std::min(free.width,Preferred(it.rect.width,it.preferredWidth,it.rules.widthPolicy));}
            result[flow[j]]=r;cursor+=extent+g;
        }
        return result;
    }
    struct Navigation {Rect navigation,body;};
    inline Navigation Split(int width,int height,bool vertical,int extent,int spacing)
    {
        if(width<=0||height<=0)return {};
        int length=vertical?width:height;
        int nav=std::clamp(extent,1,std::max(1,length-24));
        int gap=std::clamp(spacing,0,std::max(0,length-nav-24));
        if(vertical)return {{0,0,nav,height},{nav+gap,0,std::max(1,width-nav-gap),height}};
        return {{0,0,width,nav},{0,nav+gap,width,std::max(1,height-nav-gap)}};
    }
}
)NOVA_LAYOUT"
