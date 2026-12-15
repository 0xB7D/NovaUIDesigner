#include "nova/rounded_window.hpp"
#include <SDL.h>
#include <SDL_syswm.h>
#include <cstdio>
#if defined(SDL_VIDEO_DRIVER_X11)
#include <X11/extensions/shape.h>
#endif

void Nova::RoundedWindow::Update(SDL_Window* window, int radius)
{
    if (!window) return;
    if (window_ != window) { window_=window; width_=height_=radius_=-1; }
    int w=0,h=0;
    SDL_GetWindowSize(window,&w,&h);
    if (w<=0 || h<=0 || w>32767 || h>32767) return;
    if (w==width_ && h==height_ && radius==radius_) return;
    width_=w; height_=h; radius_=radius;
#if defined(SDL_VIDEO_DRIVER_X11)
    SDL_SysWMinfo info{};
    SDL_VERSION(&info.version);
    if (!SDL_GetWindowWMInfo(window,&info) || info.subsystem!=SDL_SYSWM_X11) return;
    int eventBase=0,errorBase=0;
    if (!XShapeQueryExtension(info.info.x11.display,&eventBase,&errorBase)) return;
    if (radius<=0)
    {
        XShapeCombineMask(info.info.x11.display,info.info.x11.window,ShapeBounding,0,0,0,ShapeSet);
    }
    else
    {
        std::vector<XRectangle> rectangles;
        for (const auto& span:RoundedSpans(w,h,radius))
            rectangles.push_back({static_cast<short>(span.x),static_cast<short>(span.y),static_cast<unsigned short>(span.width),static_cast<unsigned short>(span.height)});
        XShapeCombineRectangles(info.info.x11.display,info.info.x11.window,ShapeBounding,0,0,rectangles.data(),static_cast<int>(rectangles.size()),ShapeSet,YXBanded);
    }
    XFlush(info.info.x11.display);
#else
    (void)radius;
#endif
}
