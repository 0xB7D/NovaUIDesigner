#pragma once
#include <nova/app.hpp>

namespace Nova::AppDetail
{
    // Platform-independent frame; also used by headless tests.
    TitleBarResult DrawFrame(AppContext& app, ImVec2 clientSize, bool maximized,
                             const AppDraw& draw, const AppDraw& drawWindows = {});
}
