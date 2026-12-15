#pragma once
#include "model.hpp"
#include <nova/nova.hpp>
#include <nova/icons.hpp>
#include <algorithm>
namespace Designer {
struct LiveState {
    unsigned eventMask=0;
    Nova::WindowAction action{};
    Nova::Icon image{};
    bool clicked{};
    bool checked{};
    float value{};
    float low{};
    float high{};
    int index{};
    int integer{};
    char input[128]{};
    std::vector<std::string> items{};
    bool multiple[16]{};
    Nova::DropdownState dropdown{};
    ImVec4 color{};
    std::vector<float> samples{};
    Nova::TagInputState tags{};
    Nova::CivilDate date{};
    Nova::DatePickerState calendar{};
    Nova::CivilTime time{};
    Nova::ListViewState list{};
    Nova::EditableListState editList{};
    std::vector<std::string> files{};
    Nova::Confirmation confirmation{};
    Nova::Decision decision = Nova::Decision::Pending;
    Nova::CommandPaletteState command{};
};
LiveState InitialState(const Widget& w);
Nova::Theme DesignTheme(const Document& doc,float scale);
Nova::TitleBarConfig WindowTitleConfig(const Document& doc);
void DrawWidget(const Widget& w,LiveState& st, ImVec2 origin,const Nova::Theme& theme,Nova::FileDropQueue& drops,bool design,float fontScale=1.f);
void DrawPageWidget(const Widget& w,LiveState& st, ImVec2 origin,const Nova::Theme& theme,Nova::FileDropQueue& drops,bool design,const std::vector<const Page*>& pages,const std::function<void(int,ImVec2,const Nova::Theme&)>& drawPage,float fontScale=1.f);
std::string StateCode(const Widget& w);
std::string WidgetCode(const Widget& w,const std::string& member);
std::string ThemeCode(const Document& doc);
}
