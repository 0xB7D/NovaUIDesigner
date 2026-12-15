#pragma once
#include "catalog.hpp"
#include "layout_runtime.hpp"
#include <array>
namespace Designer
{
    // Page IDs live in their own namespace; 0 represents the root artboard.
    struct Page
    {
        int id=0, owner=0;
        std::array<char,128> title{};
        NovaDesignedLayout::Settings layout;
        bool operator==(const Page&) const = default;
    };
    using Rect = NovaDesignedLayout::Rect;
    struct PageLayout { Rect navigation,body; };
    inline bool SupportsPages(Kind k)
    {return k==Kind::Tabs || k==Kind::AnimatedTabs || k==Kind::Sidebar || k==Kind::Segmented;}
}
