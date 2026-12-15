#include "designer.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cctype>
#include <fstream>
#include <filesystem>
#include <system_error>
#include <stdexcept>
#include <imgui_internal.h>

using namespace Designer;
namespace
{
    ImVec2 Offset(ImVec2 p,float x,float y){return {p.x+x,p.y+y};}
    ImU32 Color(ImVec4 c){return ImGui::GetColorU32(c);}
    bool In(ImVec2 p,ImVec2 a,ImVec2 b){return p.x>=a.x&&p.x<b.x&&p.y>=a.y&&p.y<b.y;}
    bool Button(const char* label,const Nova::Theme& t,float w=0,bool accent=false,bool selected=false)
    {
        Nova::ButtonOptions o;o.Size={w,32};o.Accent=accent;o.Selected=selected;return Nova::Button(label,o,t);
    }
    void Heading(const char* t){ImGui::TextUnformatted(t);ImGui::Separator();}
    // Native ImGui fallback colors must also come from the designed window,
    // rather than the editor's independently selected theme.
    struct DesignPalette
    {
        int count=0;
        explicit DesignPalette(const Nova::Theme& t)
        {
            auto push=[&](ImGuiCol id,ImVec4 color){ImGui::PushStyleColor(id,color);++count;};
            push(ImGuiCol_Text,t.Text);push(ImGuiCol_TextDisabled,t.Muted);
            push(ImGuiCol_WindowBg,t.Window);push(ImGuiCol_ChildBg,{0,0,0,0});
            push(ImGuiCol_TitleBg,t.TitleBar);push(ImGuiCol_TitleBgActive,t.TitleBar);
            push(ImGuiCol_TitleBgCollapsed,t.TitleBar);push(ImGuiCol_PopupBg,t.TitleBar);
            push(ImGuiCol_Border,t.Border);push(ImGuiCol_Separator,t.Border);
            push(ImGuiCol_FrameBg,t.Surface);push(ImGuiCol_FrameBgHovered,t.Hover);push(ImGuiCol_FrameBgActive,t.Pressed);
            push(ImGuiCol_Button,t.Surface);push(ImGuiCol_ButtonHovered,t.Hover);push(ImGuiCol_ButtonActive,t.Pressed);
            push(ImGuiCol_Header,t.TabSelected);push(ImGuiCol_HeaderHovered,t.Hover);push(ImGuiCol_HeaderActive,t.Pressed);
            push(ImGuiCol_CheckMark,t.Accent);push(ImGuiCol_SliderGrab,t.Handle);push(ImGuiCol_SliderGrabActive,t.Handle);
            push(ImGuiCol_NavCursor,t.Accent);push(ImGuiCol_TextSelectedBg,{t.Accent.x,t.Accent.y,t.Accent.z,.5f});
            push(ImGuiCol_Tab,t.Surface);push(ImGuiCol_TabHovered,t.Hover);push(ImGuiCol_TabSelected,t.TabSelected);
            const float rounding=t.Rounding*t.Scale;
            ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding,rounding);
            ImGui::PushStyleVar(ImGuiStyleVar_PopupRounding,rounding);
            ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding,rounding);
            ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding,rounding);
            ImGui::PushStyleVar(ImGuiStyleVar_TabRounding,rounding);
            ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize,t.BorderSize*t.Scale);
            ImGui::PushStyleVar(ImGuiStyleVar_ChildBorderSize,t.BorderSize*t.Scale);
            ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize,t.BorderSize*t.Scale);
            ImGui::PushStyleVar(ImGuiStyleVar_PopupBorderSize,t.BorderSize*t.Scale);
            const bool compact=t.Visual==Nova::VisualStyle::Vanguard||t.Visual==Nova::VisualStyle::Mono||
                t.Visual==Nova::VisualStyle::Ember||t.Visual==Nova::VisualStyle::Slate;
            ImGui::PushStyleVar(ImGuiStyleVar_GrabRounding,(compact?2.f:8.f)*t.Scale);
            ImGui::PushStyleVar(ImGuiStyleVar_ScrollbarRounding,(compact?2.f:8.f)*t.Scale);
        }
        ~DesignPalette(){ImGui::PopStyleVar(11);ImGui::PopStyleColor(count);}
        DesignPalette(const DesignPalette&)=delete;
        DesignPalette& operator=(const DesignPalette&)=delete;
    };


}
Showcase::Showcase()
{
    Title.Title="NovaUI Designer";Title.CenterTitle=true;Title.ShowIcon=true;
    Theme.Animations.Enabled=false;
    Doc.Add(Kind::Label,24,24);
    Doc.Add(Kind::TextBox,24,76);
    Doc.Add(Kind::Checkbox,24,132).checked=true;
    Doc.Add(Kind::Slider,24,180);
    Doc.Add(Kind::Button,24,272);
    std::snprintf(Doc.widgets.back().text.data(),128,"Save changes");
}
bool Showcase::SetEditorTheme(int preset)
{
    if(!ValidEditorTheme(preset)) return false;
    auto next=Nova::ThemeForStyle(static_cast<Nova::VisualStyle>(preset));
    // Keep the editor's compact workspace geometry across visual presets.
    const auto compact=Nova::SlateTheme();
    next.WindowPadding=compact.WindowPadding;
    next.FramePadding=compact.FramePadding;
    next.ItemSpacing=compact.ItemSpacing;
    next.InnerSpacing=compact.InnerSpacing;
    next.ScrollbarWidth=compact.ScrollbarWidth;
    next.Scale=Theme.Scale;
    next.Animations.Enabled=Theme.Animations.Enabled;
    Theme=next;
    RequestThemeApply=true;
    return true;
}
void Showcase::LoadEditorPreferences(const std::filesystem::path& file)
{
    preferencesPath=file;
    const int value=ReadEditorTheme(file);
    if(ValidEditorTheme(value))SetEditorTheme(value);
}
int Showcase::EditorThemePicker()
{
    int selected=-1;
    ImGui::TextDisabled("Editor theme");
    ImGui::SetNextItemWidth(-1);
    const int current=static_cast<int>(Theme.Visual);
    if(ImGui::BeginCombo("##editorTheme", EditorThemeNames[current]))
    {
        for(int i=0;i<EditorThemeCount;++i)
        {
            if(ImGui::Selectable(EditorThemeNames[i],i==current)&&i!=current)selected=i;
            if(i==current)ImGui::SetItemDefaultFocus();
        }
        ImGui::EndCombo();
    }
    if(ImGui::IsItemHovered())ImGui::SetTooltip("Changes the editor only, not the designed UI.");
    ImGui::Spacing();
    return selected;
}
Project Showcase::ProjectSnapshot() const
{
    auto result=project;if(auto* w=result.Find(result.activeId))w->document=Doc;return result;
}
void Showcase::ResetProject(Project loaded)
{
    project=std::move(loaded);Doc=project.Find(project.activeId)->document;
    Select(0);history.Clear();windowHistories.clear();clipboard=WidgetClipboard{};historySkip=true;
    drag=0;palette=-1;marquee=false;panning=false;previewResizing=false;
    zoom=1;pan={};mode=0;editingPage=0;insertionPage=0;activePages.clear();
    previewStates.clear();previewEvents.clear();previewWindows.clear();pendingDeleteWindow=0;
    previewProject=Project{};previewId=project.activeId;
}
bool Showcase::SwitchWindow(int id)
{
    if(!project.Find(id))return false;
    if(id==project.activeId)return true;
    history.Finish(Doc);windowHistories[project.activeId]=std::move(history);
    project.Find(project.activeId)->document=Doc;
    project.activeId=id;Doc=project.Find(id)->document;history=std::move(windowHistories[id]);
    Select(0);historySkip=true;drag=0;palette=-1;marquee=false;panning=false;
    editingPage=0;insertionPage=0;activePages.clear();zoom=1;pan={};
    status="Editing "+std::string(Doc.title.data());return true;
}
int Showcase::AddWindow(bool duplicate)
{
    int id=project.Add(duplicate?&Doc:nullptr);if(!id){status="Window limit reached";return 0;}
    if(duplicate)
    {
        auto& title=project.Find(id)->document.title;
        std::string name=title.data();name.resize(std::min<size_t>(name.size(),title.size()-6));name+=" copy";
        std::snprintf(title.data(),title.size(),"%s",name.c_str());
    }
    SwitchWindow(id);mode=0;return id;
}
bool Showcase::DeleteWindow(int id)
{
    if(project.windows.size()<=1||!project.Find(id))return false;
    if(id==project.activeId)
    {
        for(const auto& w:project.windows)if(w.id!=id){SwitchWindow(w.id);break;}
    }
    windowHistories.erase(id);project.Remove(id);status="Window deleted";return true;
}
void Showcase::StashPreview()
{
    auto it=previewWindows.find(previewId);if(it==previewWindows.end())return;
    it->second.states=std::move(previewStates);it->second.width=previewWidth;it->second.height=previewHeight;
}
bool Showcase::SwitchPreview(int id)
{
    const auto* w=previewProject.Find(id);if(!w)return false;
    if(id==previewId&&!previewStates.empty()&&mode==1)return true;
    if(mode==1)StashPreview();
    previewId=id;PreviewDoc=w->document;
    auto& slot=previewWindows[id];previewStates=std::move(slot.states);
    previewWidth=slot.width;previewHeight=slot.height;previewResizing=false;return true;
}
void Showcase::StartPreview(bool all)
{
    if(mode!=1&&mode!=3)
    {
        previewProject=ProjectSnapshot();previewWindows.clear();previewStates.clear();previewEvents.clear();
        previewId=previewProject.activeId;
        for(const auto& w:previewProject.windows)
        {
            PreviewWindow slot;slot.open=w.initiallyOpen;slot.width=w.document.width;slot.height=w.document.height;
            for(const auto& widget:w.document.widgets)slot.states.emplace(widget.id,InitialState(widget));
            previewWindows.emplace(w.id,std::move(slot));
        }
        // Start from the chosen design window, even if it is hidden at startup.
        SwitchPreview(previewId);
        if(all)StashPreview();
    }
    else if(mode==1&&all)StashPreview();
    else if(mode==3&&!all)SwitchPreview(previewId);
    mode=all?3:1;drag=0;marquee=false;panning=false;previewResizing=false;
}
void Showcase::WindowMenu()
{
    std::string label="Windows ("+std::to_string(project.windows.size())+")###projectWindows";
    if(Button(label.c_str(),Theme))ImGui::OpenPopup("##windows");
    if(ImGui::BeginPopup("##windows"))
    {
        ImGui::TextDisabled("Project windows");
        for(const auto& w:project.windows)
        {
            std::string name=(w.id==project.activeId?Doc.title.data():w.document.title.data());
            if(name.empty())name="(Untitled)";
            name+="###window_"+std::to_string(w.id);
            bool preview=mode==1||mode==3;
            if(ImGui::Selectable(name.c_str(),w.id==(preview?previewId:project.activeId)))
            {
                if(mode==1)SwitchPreview(w.id);
                else if(mode==3){previewId=w.id;previewWindows[w.id].open=true;}
                else SwitchWindow(w.id);
            }
        }
        if(mode!=1&&mode!=3)
        {
            ImGui::Separator();
            ImGui::BeginDisabled(project.windows.size()>=Project::Limit);
            if(ImGui::MenuItem("New window"))AddWindow();
            if(ImGui::MenuItem("Duplicate window"))AddWindow(true);
            ImGui::EndDisabled();
            ImGui::BeginDisabled(project.windows.size()<=1);
            if(ImGui::MenuItem("Delete current window"))pendingDeleteWindow=project.activeId;
            ImGui::EndDisabled();
        }
        ImGui::EndPopup();
    }
    if(pendingDeleteWindow&&!ImGui::IsPopupOpen("Delete project window?"))ImGui::OpenPopup("Delete project window?");
    if(ImGui::BeginPopupModal("Delete project window?",nullptr,ImGuiWindowFlags_AlwaysAutoResize))
    {
        ImGui::TextUnformatted("Delete this window and its components?");
        if(Button("Delete window",Theme)){DeleteWindow(pendingDeleteWindow);pendingDeleteWindow=0;ImGui::CloseCurrentPopup();}
        ImGui::SameLine();if(Button("Cancel",Theme)){pendingDeleteWindow=0;ImGui::CloseCurrentPopup();}
        ImGui::EndPopup();
    }
}
std::vector<int> Showcase::SelectionIds() const
{
    std::vector<int> ids;
    if(const auto* primary=Doc.Find(selection))
    {
        ids.push_back(selection);
        for(int id:extraSelection)if(auto* w=Doc.Find(id);w&&id!=selection&&w->parentPage==primary->parentPage&&std::find(ids.begin(),ids.end(),id)==ids.end())ids.push_back(id);
    }
    return ids;
}
bool Showcase::IsSelected(int id) const
{
    auto ids=SelectionIds();return std::find(ids.begin(),ids.end(),id)!=ids.end();
}
void Showcase::Select(int id,bool toggle)
{
    auto* w=Doc.Find(id);auto* old=Doc.Find(selection);
    if(!toggle||!w||!old||w->parentPage!=old->parentPage){selection=w?id:0;extraSelection.clear();return;}
    if(id==selection)
    {
        if(extraSelection.empty())selection=0;
        else{selection=extraSelection.back();extraSelection.pop_back();}
    }
    else if(auto it=std::find(extraSelection.begin(),extraSelection.end(),id);it!=extraSelection.end())extraSelection.erase(it);
    else extraSelection.push_back(id);
}
void Showcase::SelectAll()
{
    int page=Doc.Find(selection)?Doc.Find(selection)->parentPage:insertionPage;
    if(page&&!Doc.FindPage(page))page=0;
    Select(0);for(auto& w:Doc.widgets)if(w.parentPage==page){if(!selection)Select(w.id);else extraSelection.push_back(w.id);}
    status=std::to_string(SelectionIds().size())+" selected";
}
void Showcase::DeleteSelection()
{
    auto ids=SelectionIds();if(ids.empty())return;
    for(int id:ids)Doc.Remove(id);
    Select(0);drag=0;
    if(!Doc.FindPage(editingPage))editingPage=0;
    if(!Doc.FindPage(insertionPage))insertionPage=editingPage;
    status="Selection deleted";
}
void Showcase::CopySelection(bool cut)
{
    auto ids=SelectionIds();if(ids.empty())return;
    int page=Doc.Find(ids.front())->parentPage;
    clipboard.Copy(Doc,ids);pasteOffset=16;
    if(cut){DeleteSelection();insertionPage=page;pasteOffset=0;}
    status=cut?"Selection cut":"Selection copied";
}
void Showcase::PasteSelection(bool duplicate)
{
    WidgetClipboard local;
    int page=Doc.Find(selection)?Doc.Find(selection)->parentPage:insertionPage;
    if(duplicate){auto ids=SelectionIds();if(ids.empty())return;page=Doc.Find(ids.front())->parentPage;local.Copy(Doc,ids);}
    if(page&&!Doc.FindPage(page))page=0;
    auto ids=(duplicate?local:clipboard).Paste(Doc,page,duplicate?16:pasteOffset);
    if(ids.empty()){status="Nothing pasted (empty clipboard or project limit)";return;}
    if(!duplicate)pasteOffset=std::min(pasteOffset+16,1600);
    Select(ids.front());for(size_t i=1;i<ids.size();++i)extraSelection.push_back(ids[i]);
    insertionPage=page;RevealPage(page);status=duplicate?"Selection duplicated":"Selection pasted";
}
void Showcase::LayerSelection(int direction)
{
    auto ids=SelectionIds();if(ids.empty())return;
    int page=Doc.Find(ids.front())->parentPage;
    auto selected=[&](int id){return std::find(ids.begin(),ids.end(),id)!=ids.end();};
    std::vector<size_t> positions;
    for(size_t i=0;i<Doc.widgets.size();i++)if(Doc.widgets[i].parentPage==page)positions.push_back(i);
    if(direction>0)
    {
        for(int i=int(positions.size())-2;i>=0;--i)if(selected(Doc.widgets[positions[i]].id)&&!selected(Doc.widgets[positions[i+1]].id))std::swap(Doc.widgets[positions[i]],Doc.widgets[positions[i+1]]);
    }
    else
    {
        for(size_t i=1;i<positions.size();++i)if(selected(Doc.widgets[positions[i]].id)&&!selected(Doc.widgets[positions[i-1]].id))std::swap(Doc.widgets[positions[i]],Doc.widgets[positions[i-1]]);
    }
    status=direction>0?"Moved forward":"Moved backward";
}
void Showcase::AlignSelection(AlignEdit action)
{
    for(int id:SelectionIds())if(auto* w=Doc.Find(id);w&&Doc.Managed(*w)){status="Use layout rules for automatically positioned widgets";return;}
    status=AlignWidgets(Doc,SelectionIds(),action)?"Selection aligned":"Select enough components with room to align";
}
void Showcase::HistoryStep(bool redo)
{
    if(!(redo?history.Redo(Doc):history.Undo(Doc)))return;
    historySkip=true;drag=0;marquee=false;Select(0);
    if(!Doc.FindPage(editingPage))editingPage=0;
    if(!Doc.FindPage(insertionPage))insertionPage=editingPage;
    activePages.clear();RevealPage(editingPage);
    status=redo?"Redo":"Undo";
}
void Showcase::EditMenu()
{
    if(!ImGui::BeginPopup("##editMenu"))return;
    auto ids=SelectionIds();bool selected=!ids.empty(),multiple=ids.size()>1;
    if(ImGui::MenuItem("Cut","Ctrl+X",false,selected))CopySelection(true);
    if(ImGui::MenuItem("Copy","Ctrl+C",false,selected))CopySelection();
    if(ImGui::MenuItem("Paste","Ctrl+V",false,!clipboard.Empty()))PasteSelection();
    if(ImGui::MenuItem("Duplicate","Ctrl+D",false,selected))PasteSelection(true);
    if(ImGui::MenuItem("Delete","Del",false,selected))DeleteSelection();
    if(ImGui::MenuItem("Select all on page","Ctrl+A"))SelectAll();
    ImGui::Separator();
    if(ImGui::BeginMenu("Align",multiple))
    {
        const char* names[]={"Left edges","Horizontal centers","Right edges","Top edges","Vertical centers","Bottom edges","Equal horizontal gaps","Equal vertical gaps","Match primary width","Match primary height"};
        for(int i=0;i<10;i++)if(ImGui::MenuItem(names[i],nullptr,false,(i!=6&&i!=7)||ids.size()>=3))AlignSelection(AlignEdit(i));
        ImGui::EndMenu();
    }
    if(ImGui::MenuItem("Bring forward",nullptr,false,selected))LayerSelection(1);
    if(ImGui::MenuItem("Send backward",nullptr,false,selected))LayerSelection(-1);
    ImGui::EndPopup();
}
void Showcase::Keyboard()
{
    auto& io=ImGui::GetIO();
    if(mode!=0||drag||marquee||panning||io.WantTextInput||ImGui::IsAnyItemActive()||ImGui::IsPopupOpen(nullptr,ImGuiPopupFlags_AnyPopupId))return;
    if(io.KeyCtrl)
    {
        if(ImGui::IsKeyPressed(ImGuiKey_Z,false))HistoryStep(io.KeyShift);
        else if(ImGui::IsKeyPressed(ImGuiKey_Y,false))HistoryStep(true);
        else if(ImGui::IsKeyPressed(ImGuiKey_C,false))CopySelection();
        else if(ImGui::IsKeyPressed(ImGuiKey_X,false))CopySelection(true);
        else if(ImGui::IsKeyPressed(ImGuiKey_V,false))PasteSelection();
        else if(ImGui::IsKeyPressed(ImGuiKey_D,false))PasteSelection(true);
        else if(ImGui::IsKeyPressed(ImGuiKey_A,false))SelectAll();
        return;
    }
    if(ImGui::IsKeyPressed(ImGuiKey_Delete,false))DeleteSelection();
    if(ImGui::IsKeyPressed(ImGuiKey_Escape,false)){Select(0);drag=0;marquee=false;}
    int step=io.KeyShift?8:1,dx=0,dy=0;
    if(ImGui::IsKeyPressed(ImGuiKey_LeftArrow))dx-=step;
    if(ImGui::IsKeyPressed(ImGuiKey_RightArrow))dx+=step;
    if(ImGui::IsKeyPressed(ImGuiKey_UpArrow))dy-=step;
    if(ImGui::IsKeyPressed(ImGuiKey_DownArrow))dy+=step;
    if(dx||dy){auto ids=SelectionIds();for(int id:ids)if(auto* w=Doc.Find(id);w&&Doc.Managed(*w))return;Translate(Doc,Positions(Doc,ids),dx,dy);}
}
namespace
{
    namespace fs=std::filesystem;
    fs::path PathFromText(const std::string& value)
    {return fs::path(std::u8string(value.begin(),value.end()));}
    std::string PathText(const fs::path& path)
    {
        auto s=path.u8string();return std::string(s.begin(),s.end());
    }
    template<size_t N> bool PathBuffer(std::array<char,N>& buffer,const std::string& value)
    {
        if(value.size()>=N)return false;
        std::snprintf(buffer.data(),buffer.size(),"%s",value.c_str());return true;
    }
}
bool Showcase::OpenProject(const std::string& filename)
try
{
    if(filename.empty()){browserError="Choose a project file first.";return false;}
    std::error_code ec;
    auto full=fs::absolute(PathFromText(filename),ec);
    if(ec||!fs::is_regular_file(full,ec)||ec)
    {browserError="File not found or inaccessible: "+filename;status=browserError;return false;}
    auto name=PathText(full.lexically_normal());
    if(name.size()>=path.size()){browserError="Project path is too long.";status=browserError;return false;}
    std::ifstream f(full);
    Project loaded;
    if(!f||!LoadProject(loaded,f)){browserError="Could not read the project. Check that it is a valid NovaUI project.";status=browserError;return false;}
    ResetProject(std::move(loaded));PathBuffer(path,name);
    status="Project opened: "+PathText(full.filename());browserError.clear();return true;
}
catch(const std::exception&){browserError="Invalid or inaccessible project path.";status=browserError;return false;}
bool Showcase::ScanProjectFolder(const std::string& folder)
try
{
    std::error_code ec;
    auto full=fs::absolute(PathFromText(folder.empty()?".":folder),ec);
    if(ec||!fs::is_directory(full,ec)||ec){browserError="Folder not found or inaccessible.";return false;}
    full=full.lexically_normal();auto text=PathText(full);
    if(text.size()>=browserDirectory.size()){browserError="Folder path is too long.";return false;}
    std::vector<ProjectEntry> entries;
    fs::directory_iterator it(full,fs::directory_options::skip_permission_denied,ec),end;
    if(ec){browserError="Could not list this folder.";return false;}
    for(;it!=end;it.increment(ec))
    {
        if(ec)break;
        std::error_code entryError;
        bool dir=it->is_directory(entryError);
        if(entryError)continue;
        if(!dir)
        {
            if(!it->is_regular_file(entryError)||entryError)continue;
            auto ext=PathText(it->path().extension());
            for(char& c:ext)c=char(std::tolower(static_cast<unsigned char>(c)));
            if(ext!=".novaui")continue;
        }
        auto absolute=PathText(it->path());
        if(absolute.size()>=browserFile.size())continue;
        entries.push_back({PathText(it->path().filename()),absolute,dir});
    }
    if(ec){browserError="Could not finish listing this folder.";return false;}
    std::sort(entries.begin(),entries.end(),[](const ProjectEntry& a,const ProjectEntry& b)
    {if(a.directory!=b.directory)return a.directory>b.directory;return a.name<b.name;});
    PathBuffer(browserDirectory,text);browserFile[0]=0;projectEntries=std::move(entries);browserError.clear();return true;
}
catch(const std::exception&){browserError="Invalid or inaccessible folder path.";return false;}
void Showcase::BeginProjectBrowser()
{
    browserError.clear();projectEntries.clear();browserDirectory[0]=0;browserFile[0]=0;
    std::error_code ec;
    try {auto start=fs::absolute(PathFromText(path.data()),ec);if(ec||!ScanProjectFolder(PathText(start.parent_path())))ScanProjectFolder(".");}
    catch(const std::exception&){ScanProjectFolder(".");}
    ImGui::OpenPopup("Open NovaUI project");
}
void Showcase::ProjectBrowser()
{
    ImGui::SetNextWindowSize({620*Theme.Scale,460*Theme.Scale},ImGuiCond_Appearing);
    if(!ImGui::BeginPopupModal("Open NovaUI project",nullptr,ImGuiWindowFlags_NoSavedSettings))return;
    if(Button("Up",Theme))
    {
        auto p=PathFromText(browserDirectory.data());auto parent=p.parent_path();
        if(!parent.empty())ScanProjectFolder(PathText(parent));
    }
    ImGui::SameLine();
    if(Button("Refresh",Theme))ScanProjectFolder(browserDirectory.data());
    ImGui::SameLine();
    if(Button("Project folder",Theme))ScanProjectFolder(".");
    ImGui::TextDisabled("Folder");
    ImGui::SetNextItemWidth(-1);
    if(ImGui::InputText("##browserDirectory",browserDirectory.data(),browserDirectory.size(),ImGuiInputTextFlags_EnterReturnsTrue))
        ScanProjectFolder(browserDirectory.data());
    // Defer changes until after the list is rendered, so iteration is safe.
    std::string navigate,open;
    ImGui::BeginChild("##projectFiles",{0,std::max(80.f,ImGui::GetContentRegionAvail().y-120*Theme.Scale)},ImGuiChildFlags_Borders);
    for(size_t i=0;i<projectEntries.size();++i)
    {
        auto& entry=projectEntries[i];ImGui::PushID(int(i));
        std::string label=(entry.directory?"[Folder]  ":"")+entry.name+"###entry";
        bool selected=!entry.directory&&entry.fullPath==browserFile.data();
        if(ImGui::Selectable(label.c_str(),selected,ImGuiSelectableFlags_AllowDoubleClick))
        {
            if(entry.directory)navigate=entry.fullPath;
            else {PathBuffer(browserFile,entry.fullPath);if(ImGui::IsMouseDoubleClicked(0))open=entry.fullPath;}
        }
        ImGui::PopID();
    }
    if(projectEntries.empty())ImGui::TextDisabled("No .novaui files or folders here.");
    ImGui::EndChild();
    if(!navigate.empty())ScanProjectFolder(navigate);
    ImGui::TextDisabled("Project file");
    ImGui::SetNextItemWidth(-1);
    if(ImGui::InputText("##browserFile",browserFile.data(),browserFile.size(),ImGuiInputTextFlags_EnterReturnsTrue))open=browserFile.data();
    if(!browserError.empty())ImGui::TextWrapped("%s",browserError.c_str());
    if(Button("Open project",Theme,130,true)){open=browserFile.data();if(open.empty())browserError="Choose a project file first.";}
    ImGui::SameLine();if(Button("Cancel",Theme)){ImGui::CloseCurrentPopup();}
    if(!open.empty())
    {
        try {auto candidate=PathFromText(open);if(candidate.is_relative())candidate=PathFromText(browserDirectory.data())/candidate;if(OpenProject(PathText(candidate)))ImGui::CloseCurrentPopup();}
        catch(const std::exception&){browserError="Invalid project path.";}
    }
    ImGui::EndPopup();
}
std::string Showcase::MainSource() const
{
    auto header=fs::absolute(PathFromText(exportPath.data())).lexically_normal();
    auto main=fs::absolute(PathFromText(mainPath.data())).lexically_normal();
    auto relative=header.lexically_relative(main.parent_path());
    if(relative.empty())relative=header;
    auto utf8=relative.generic_u8string();
    auto include=std::string(utf8.begin(),utf8.end());
    if(include.empty()||include.find_first_of("\r\n\"")!=std::string::npos)throw std::runtime_error("Invalid C++ header path");
    return GenerateMain(ProjectSnapshot(),include);
}
bool Showcase::ExportApplication(bool overwriteMain)
try
{
    if(!*exportPath.data()||!*mainPath.data()){status="Enter header and main.cpp paths first";return false;}
    auto header=fs::absolute(PathFromText(exportPath.data())).lexically_normal();
    auto main=fs::absolute(PathFromText(mainPath.data())).lexically_normal();
    bool mainExists=fs::exists(main),headerExists=fs::exists(header);
    if(header==main||(mainExists&&headerExists&&fs::equivalent(header,main))){status="Header and main.cpp must be different files";return false;}
    if((mainExists&&!fs::is_regular_file(main))||(headerExists&&!fs::is_regular_file(header))){status="Export paths must be regular files";return false;}
    if(mainExists&&!overwriteMain){status="main.cpp already exists; confirm replacement first";return false;}
    // Compute both sources before writing either file.
    auto mainCode=MainSource();auto headerCode=GenerateProject(ProjectSnapshot());
    std::ofstream headerFile(header,std::ios::binary);
    if(!headerFile){status="Could not open export header";return false;}
    headerFile<<headerCode;headerFile.close();
    if(!headerFile){status="Could not write export header";return false;}
    std::ofstream mainFile(main,std::ios::binary);
    if(!mainFile){status="Header exported, but could not open main.cpp";return false;}
    mainFile<<mainCode;mainFile.close();
    if(!mainFile){status="Header exported, but could not write main.cpp";return false;}
    status="C++ header and main.cpp exported";return true;
}
catch(const std::exception&){status="Could not export application: invalid or inaccessible path";return false;}
void Showcase::Toolbar()
{
    auto& t=Theme;
    if(Button("New",t)){ResetProject(Project{});PathBuffer(path,"design.novaui");status="New project";}
    ImGui::SameLine();
    if(Button("Save",t)){std::ofstream f(PathFromText(path.data()));status=f&&SaveProject(ProjectSnapshot(),f)&&bool(f.flush())?"Project saved":"Could not save project";}
    ImGui::SameLine();
    if(Button("Open",t))BeginProjectBrowser();
    ProjectBrowser();
    ImGui::SameLine();
    if(Button("Design",t,0,false,mode==0)){mode=0;drag=0;marquee=false;panning=false;}
    ImGui::SameLine();
    if(Button("Preview",t,0,false,mode==1||mode==3))StartPreview(false);
    ImGui::SameLine();
    if(Button("C++ Source",t,0,false,mode==2)){mode=2;drag=0;marquee=false;panning=false;}
    ImGui::SameLine();
    if(Button("Copy C++",t,0,true)){auto code=GenerateProject(ProjectSnapshot());ImGui::SetClipboardText(code.c_str());status="C++ copied";}
    ImGui::SameLine();
    if(Button("Export",t)){std::ofstream f(exportPath.data());if(f)f<<GenerateProject(ProjectSnapshot());status=f&&bool(f.flush())?"C++ header exported":"Could not export";}
    ImGui::SameLine();ImGui::BeginDisabled(mode!=0||(history.undo.empty()&&!history.pending));
    if(Button("Undo",t))HistoryStep(false);ImGui::EndDisabled();
    ImGui::SameLine();ImGui::BeginDisabled(mode!=0||history.redo.empty());
    if(Button("Redo",t))HistoryStep(true);ImGui::EndDisabled();
    ImGui::SameLine();ImGui::BeginDisabled(mode!=0);
    if(Button("Edit",t))ImGui::OpenPopup("##editMenu");
    ImGui::EndDisabled();EditMenu();
    ImGui::SameLine();WindowMenu();
}
namespace
{
    void Field(const char* label){ImGui::TextDisabled("%s",label);ImGui::SetNextItemWidth(-1);}
    bool EditBool(const char* label,bool& value,const Nova::Theme& t){return Nova::Checkbox(label,&value,t);}
    bool Combo(const char* label,int& v,const char* const* names,int count){Field(label);ImGui::PushID(label);bool changed=ImGui::Combo("##value",&v,names,count);ImGui::PopID();return changed;}
    void EditStyle(Style& st,const Nova::Theme& theme,bool window)
    {
        const char* labels[]={"Accent","Surface","Text","Border","Rounding","Background","Title bar"};
        RGBA* colors[]={&st.accent,&st.surface,&st.text,&st.border,nullptr,&st.background,&st.titlebar};
        const ImVec4 defaults[]={theme.Accent,theme.Surface,theme.Text,theme.Border,{},theme.Window,theme.TitleBar};
        for(int i=0;i<(window?7:5);++i)
        {
            ImGui::PushID(i);
            bool enabled=(st.mask&(1u<<i))!=0;
            if(ImGui::Checkbox(labels[i],&enabled))
            {
                if(enabled){st.mask|=1u<<i;if(i==4)st.rounding=theme.Rounding;else{auto c=defaults[i];*colors[i]={c.x,c.y,c.z,c.w};}}
                else st.mask&=~(1u<<i);
            }
            if(enabled)
            {
                ImGui::SetNextItemWidth(-1);
                if(i==4)ImGui::SliderFloat("##round",&st.rounding,0,40,"%.1f");
                else ImGui::ColorEdit4("##color",colors[i]->data(),ImGuiColorEditFlags_AlphaBar|ImGuiColorEditFlags_DisplayHex);
            }
            ImGui::PopID();
        }
    }
    void EditInt(const char* label,int& v,int min,int max){Field(label);ImGui::PushID(label);ImGui::DragInt("##value",&v,1,min,max);ImGui::PopID();}
    void EditFloat(const char* label,float& v,float min,float max){Field(label);ImGui::PushID(label);ImGui::DragFloat("##value",&v,.1f,min,max,"%.2f");ImGui::PopID();}
    bool LayoutControls(NovaDesignedLayout::Settings& l)
    {
        auto before=l;
        const char* modes[]={"Absolute","Horizontal","Vertical","Grid"};
        Combo("Layout mode",l.mode,modes,4);
        EditInt("Padding",l.padding,0,128);
        EditInt("Spacing",l.gap,0,128);
        if(l.mode==3)EditInt("Grid columns",l.columns,1,16);
        l.padding=std::clamp(l.padding,0,128);l.gap=std::clamp(l.gap,0,128);l.columns=std::clamp(l.columns,1,16);
        if(l.mode)ImGui::TextDisabled("Order follows hierarchy.");
        return before!=l;
    }
    bool RuleControls(Widget& w,bool absolute)
    {
        auto before=w.layout;auto& l=w.layout;
        const char* docks[]={"None","Left","Right","Top","Bottom","Fill"};
        const char* policies[]={"Fixed","Auto (widget default)","Expand"};
        Combo("Dock",l.dock,docks,6);
        Combo("Width policy",l.widthPolicy,policies,3);Combo("Height policy",l.heightPolicy,policies,3);
        if(absolute&&l.dock==0)
        {
            ImGui::TextDisabled("Anchors");
            const char* labels[]={"Left","Right","Top","Bottom"};
            for(int i=0;i<4;i++){bool checked=(l.anchors&(1<<i))!=0;if(ImGui::Checkbox(labels[i],&checked)){if(checked)l.anchors|=1<<i;else l.anchors&=~(1<<i);}if(i==0||i==2)ImGui::SameLine();}
            ImGui::TextDisabled("Opposite edges stretch; neither centers.");
        }
        return before!=l;
    }
    std::string Lower(std::string s){for(char& c:s)c=char(std::tolower(static_cast<unsigned char>(c)));return s;}
}
void Showcase::Palette()
{
    if(project.windows.size()>1&&mode==0)
    {
        Heading("WINDOWS");
        float height=std::min(112.f,float(project.windows.size())*24.f)*Theme.Scale;
        ImGui::BeginChild("##windowList",{0,height});
        for(const auto& w:project.windows)
        {
            std::string name=w.id==project.activeId?Doc.title.data():w.document.title.data();
            if(name.empty())name="(Untitled)";
            name+="###projectWindow_"+std::to_string(w.id);
            if(ImGui::Selectable(name.c_str(),project.activeId==w.id))SwitchWindow(w.id);
        }
        ImGui::EndChild();
    }
    Heading("COMPONENTS");
    ImGui::SetNextItemWidth(-1);ImGui::InputTextWithHint("##filter","Search widgets",filter.data(),filter.size());
    const float h=std::max(120.f,ImGui::GetContentRegionAvail().y*.59f);
    ImGui::BeginChild("##widgetPalette",{0,h});
    const char* categories[]={"Basic","Inputs","Navigation","Display","Structure","Data","Dialogs"};
    const std::string query=Lower(filter.data());
    for(const char* category:categories)
    {
        bool any=false;
        for(int k=0;k<int(Kind::Count);++k)if(std::string(Info(Kind(k)).category)==category&&(query.empty()||Lower(Name(Kind(k))).find(query)!=std::string::npos)){any=true;break;}
        if(!any)continue;
        ImGui::SetNextItemOpen(!query.empty()||std::string(category)=="Basic"||std::string(category)=="Inputs",query.empty()?ImGuiCond_Once:ImGuiCond_Always);
        if(!ImGui::CollapsingHeader(category))continue;
        for(int k=0;k<int(Kind::Count);++k)
        {
            if(std::string(Info(Kind(k)).category)!=category||(!query.empty()&&Lower(Name(Kind(k))).find(query)==std::string::npos))continue;
            ImGui::PushID(k);
            if(Button(Name(Kind(k)),Theme,-1))
            {
                if(palette<0&&Doc.widgets.size()<1000){int pos=24+int(Doc.widgets.size()%7)*20;Select(Doc.Add(Kind(k),pos,pos,Doc.FindPage(insertionPage)?insertionPage:0).id);mode=0;}
            }
            if(ImGui::IsItemActive()&&ImGui::IsMouseDragging(0,5)){palette=k;mode=0;}
            ImGui::PopID();
        }
    }
    ImGui::EndChild();
    Heading("HIERARCHY");
    if(ImGui::Selectable("Window",editingPage==0&&selection==0)){FocusPage(0);}
    if(ImGui::BeginDragDropTarget()){if(auto* payload=ImGui::AcceptDragDropPayload("NOVA_DESIGN_WIDGET")){int id=*static_cast<const int*>(payload->Data);MoveSelectedTo(id,0);}ImGui::EndDragDropTarget();}
    Hierarchy(0);
}
int Showcase::ActivePage(const Widget& owner) const
{
    auto pages=Doc.PagesOf(owner.id);if(pages.empty())return 0;
    auto it=activePages.find(owner.id);if(it!=activePages.end())for(const auto* p:pages)if(p->id==it->second)return p->id;
    return pages[std::clamp(owner.choice,0,int(pages.size())-1)]->id;
}
void Showcase::RevealPage(int page)
{
    while(page){auto* p=Doc.FindPage(page);if(!p)break;activePages[p->owner]=p->id;auto* owner=Doc.Find(p->owner);if(!owner)break;page=owner->parentPage;}
}
void Showcase::FocusPage(int page)
{
    editingPage=Doc.FindPage(page)?page:0;insertionPage=editingPage;Select(0);drag=0;mode=0;RevealPage(editingPage);
}
void Showcase::MoveSelectedTo(int widget,int page)
{
    auto* w=Doc.Find(widget);if(!w)return;
    if(Doc.Move(widget,page,w->x,w->y)){editingPage=page;insertionPage=page;Select(widget);RevealPage(page);mode=0;status="Component moved";}
    else status="Cannot move a component into its own page or exceed nesting limit";
}
void Showcase::Hierarchy(int parent)
{
    for(const auto& w:Doc.widgets)if(w.parentPage==parent)
    {
        ImGui::PushID(w.id);
        auto pages=Doc.PagesOf(w.id);
        std::string label=std::string(*w.text.data()?w.text.data():Name(w.kind))+" / "+std::to_string(w.id);
        bool open=false;
        if(!pages.empty())
        {
            ImGui::SetNextItemOpen(true,ImGuiCond_Once);
            open=ImGui::TreeNodeEx("##owner",ImGuiTreeNodeFlags_OpenOnArrow|ImGuiTreeNodeFlags_SpanAvailWidth|(IsSelected(w.id)?ImGuiTreeNodeFlags_Selected:0),"%s",label.c_str());
            if(ImGui::IsItemClicked()&&!ImGui::IsItemToggledOpen()){editingPage=parent;insertionPage=ActivePage(w);Select(w.id,ImGui::GetIO().KeyCtrl||ImGui::GetIO().KeyShift);mode=0;RevealPage(parent);}
        }
        else if(ImGui::Selectable(label.c_str(),IsSelected(w.id))){editingPage=parent;insertionPage=parent;Select(w.id,ImGui::GetIO().KeyCtrl||ImGui::GetIO().KeyShift);mode=0;RevealPage(parent);}
        if(ImGui::BeginDragDropSource())
        {
            int id=w.id;ImGui::SetDragDropPayload("NOVA_DESIGN_WIDGET",&id,sizeof id);ImGui::TextUnformatted(w.text.data());ImGui::EndDragDropSource();
        }
        if(open)
        {
            for(const auto* p:pages)
            {
                ImGui::PushID(p->id);
                ImGui::SetNextItemOpen(true,ImGuiCond_Once);
                bool pageOpen=ImGui::TreeNodeEx("##page",ImGuiTreeNodeFlags_OpenOnArrow|ImGuiTreeNodeFlags_SpanAvailWidth|(editingPage==p->id&&selection==0?ImGuiTreeNodeFlags_Selected:0),"%s",*p->title.data()?p->title.data():"(Unnamed page)");
                if(ImGui::IsItemClicked()&&!ImGui::IsItemToggledOpen())FocusPage(p->id);
                if(ImGui::BeginDragDropTarget()){if(auto* payload=ImGui::AcceptDragDropPayload("NOVA_DESIGN_WIDGET"))MoveSelectedTo(*static_cast<const int*>(payload->Data),p->id);ImGui::EndDragDropTarget();}
                if(pageOpen){Hierarchy(p->id);ImGui::TreePop();}
                ImGui::PopID();
            }
            ImGui::TreePop();
        }
        ImGui::PopID();
    }
}
void Showcase::Inspector()
{
    auto& t=Theme;
    Heading("PROPERTIES");
    auto* w=Doc.Find(selection);
    auto ids=SelectionIds();
    if(ids.size()>1)
    {
        ImGui::Text("%zu components selected",ids.size());
        const char* names[]={"Left edges","Horizontal centers","Right edges","Top edges","Vertical centers","Bottom edges","Equal horizontal gaps","Equal vertical gaps","Match primary width","Match primary height"};
        Heading("ALIGN & DISTRIBUTE");
        for(int i=0;i<10;i++)
        {
            ImGui::BeginDisabled((i==6||i==7)&&ids.size()<3);
            if(Button(names[i],t,-1))AlignSelection(AlignEdit(i));
            ImGui::EndDisabled();
        }
        if(Button("Duplicate",t,-1))PasteSelection(true);
        if(Button("Bring forward",t,-1))LayerSelection(1);
        if(Button("Send backward",t,-1))LayerSelection(-1);
        if(Button("Delete selection",t,-1))DeleteSelection();
    }
    else if(w)
    {
        ImGui::Text("%s / widget_%d",Name(w->kind),w->id);
        ImGui::PushID(w->id);
        if(ImGui::CollapsingHeader("Layout & content",ImGuiTreeNodeFlags_DefaultOpen))
        {
            Field("Display label");ImGui::InputText("##label",w->text.data(),w->text.size());
            auto area=Doc.Area(w->parentPage);
            const bool ordered=Doc.LayoutSettings(w->parentPage).mode!=0||w->layout.dock!=0;
            ImGui::BeginDisabled(ordered);
            EditInt("X position",w->x,0,area.width);EditInt("Y position",w->y,0,area.height);
            ImGui::EndDisabled();
            EditInt(Doc.Managed(*w)?"Preferred width":"Width",w->width,1,area.width);
            EditInt(Doc.Managed(*w)?"Preferred height":"Height",w->height,1,area.height);
            EditBool("Enabled",w->enabled,t);
        }
        if(ImGui::CollapsingHeader("Events & binding"))
        {
            Field("State variable");std::string fallback="widget_"+std::to_string(w->id);
            ImGui::InputTextWithHint("##stateName",fallback.c_str(),w->stateName.data(),w->stateName.size());
            if(!Doc.ValidStateName(*w))ImGui::TextColored({1,.65f,.35f,1},"Invalid or duplicate name; using %s",fallback.c_str());
            else ImGui::TextDisabled("ui.%s",Doc.MemberName(*w).c_str());
            unsigned mask=EventCapabilities(w->kind);
            for(int i=0;i<4;i++)if(mask&(1u<<i))
            {
                ImGui::PushID(i);Field(SignalNames[i]);
                ImGui::InputTextWithHint("##handler","No callback",w->handlers[i].data(),w->handlers[i].size());
                if(*w->handlers[i].data()&&HandlerName(*w,i).empty())ImGui::TextColored({1,.65f,.35f,1},"Use a valid C++ identifier.");
                ImGui::PopID();
            }
            if(!mask)ImGui::TextDisabled("This widget exposes state only.");
        }
        if(ImGui::CollapsingHeader("Responsive layout"))
        {
            if(RuleControls(*w,Doc.LayoutSettings(w->parentPage).mode==0))Doc.responsive=true;
            if(Doc.Managed(*w))
            {
                ImGui::TextDisabled("Position / extent controlled by layout.");
                if(Button("Move earlier",t,-1)) {LayerSelection(-1);ImGui::PopID();return;}
                if(Button("Move later",t,-1)) {LayerSelection(1);ImGui::PopID();return;}
            }
        }
        if(ImGui::CollapsingHeader("Widget settings",ImGuiTreeNodeFlags_DefaultOpen))
        {
            const auto k=w->kind;
            auto has=[&](Property p){return Has(k,p);};
            if(has(P_initial)){Field(k==Kind::TextBox?"Initial text":"Content / detail");ImGui::InputText("##initial",w->input.data(),w->input.size());}
            if((has(P_items)&&Doc.PagesOf(w->id).empty())||has(P_samples)){Field(has(P_samples)?"Samples (| separated)":"Items (| separated)");ImGui::InputTextMultiline("##items",w->items.data(),w->items.size(),{-1,60*t.Scale});}
            if(has(P_checked))EditBool("Initially checked/open",w->checked,t);
            if(has(P_accent))EditBool("Accent button",w->accent,t);
            if(has(P_label))EditBool("Show label",w->showLabel,t);
            if(has(P_showvalue))EditBool("Show value / legend",w->showValue,t);
            if(has(P_readonly))EditBool("Read only",w->readOnly,t);
            if(has(P_range)){EditFloat("Minimum",w->minimum,-100000,100000);EditFloat("Maximum",w->maximum,-100000,100000);}
            if(has(P_value))EditFloat("Initial value",w->value,has(P_range)?w->minimum:0,has(P_range)?w->maximum:100);
            if(has(P_lowhigh)){EditFloat("Low",w->low,w->minimum,w->maximum);EditFloat("High",w->high,w->minimum,w->maximum);}
            if(has(P_step))EditFloat("Step",w->step,0,100000);
            if(has(P_choice)&&Doc.PagesOf(w->id).empty())EditInt("Initial selection (index)",w->choice,0,has(P_count)?w->count:int(SplitItems(w->items.data()).size())-1);
            if(has(P_count))EditInt("Count",w->count,1,k==Kind::Rating?10:k==Kind::Columns?16:100);
            if(has(P_color)){Field("Value color");ImGui::ColorEdit4("##color",w->color.data());}
            if(has(P_icon)){const char* names[]={"None","Search","Check","Plus","Minus","Cross","Play","Pause","Home","Settings","Folder","Save","Picture","Trash","Lock","Heart","Star"};Combo("Icon",w->icon,names,17);}
            if(has(P_align)){const char* names[]={"Start","Center","End"};Combo("Alignment",w->variant,names,3);}
            if(has(P_textmode)){const char* names[]={"Single line","Multiline","Password","Numeric"};Combo("Input mode",w->variant,names,4);}
            if(has(P_sliderstyle)){const char* names[]={"Theme default","Classic","Integrated"};Combo("Slider style",w->variant,names,3);}
            if(has(P_indicator)){const char* names[]={"Spinner","Dots"};Combo("Indicator",w->variant,names,2);}
            if(has(P_chartstyle)){const char* names[]={"Line","Area","Bars"};Combo("Chart style",w->variant,names,3);}
            if(has(P_status)){const char* names[]={"Neutral","Success","Warning","Error"};Combo("Tone",w->variant,names,4);}
            if(has(P_horizontal))EditBool("Horizontal",w->option,t);
            if(has(P_clear))EditBool(k==Kind::Rating?"Allow clear":"Clear button",w->option,t);
            if(has(P_alpha))EditBool("Alpha channel",w->option,t);
            if(has(P_animate))EditBool("Animate",w->option,t);
            if(has(P_border))EditBool("Image border",w->option,t);
            if(has(P_date)){EditInt("Year",w->year,1,9999);EditInt("Month",w->month,1,12);EditInt("Day",w->day,1,31);}
            if(has(P_time)){EditInt("Hour",w->hour,0,23);EditInt("Minute",w->minute,0,59);}
            if(has(P_titlebar)){EditBool("Center title",w->option,t);EditBool("Show symbols",w->showLabel,t);EditBool("Show icon",w->checked,t);EditBool("Show minimize",w->accent,t);EditBool("Show maximize",w->showValue,t);EditBool("Hide close",w->readOnly,t);}
        }
        if(SupportsPages(w->kind)&&ImGui::CollapsingHeader("Pages",ImGuiTreeNodeFlags_DefaultOpen))
        {
            auto pages=Doc.PagesOf(w->id);
            if(pages.empty())
            {
                ImGui::TextDisabled("Navigation only (legacy project).");
                if(Button("Enable pages",t,-1)){Doc.EnablePages(w->id);insertionPage=ActivePage(*w);}
            }
            else
            {
                EditInt("Navigation extent",w->navSize,1,1200);EditInt("Page gap",w->pageGap,0,64);
                EditInt("Initial page index",w->choice,0,int(pages.size())-1);
                int reorderId=0,reorderDir=0,editId=0;
                for(int i=0;i<int(pages.size());++i)
                {
                    int id=pages[i]->id;auto* p=Doc.FindPage(id);ImGui::PushID(id);
                    Field("Page name");ImGui::InputText("##name",p->title.data(),p->title.size());
                    if(Button("Edit page",t,0,false,ActivePage(*w)==id))editId=id;
                    ImGui::SameLine();
                    if(Button("Up",t,0)){reorderId=id;reorderDir=-1;}
                    ImGui::SameLine();
                    if(Button("Down",t,0)){reorderId=id;reorderDir=1;}
                    if(pages.size()>1&&Button("Delete page",t,-1)){pendingDeletePage=id;ImGui::OpenPopup("Delete page?");}
                    if(ImGui::BeginPopupModal("Delete page?",nullptr,ImGuiWindowFlags_AlwaysAutoResize))
                    {
                        ImGui::TextUnformatted("Delete this page and all its components?");
                        if(ImGui::Button("Delete")){int target=pendingDeletePage;pendingDeletePage=0;ImGui::CloseCurrentPopup();editId=-target;}
                        ImGui::SameLine();if(ImGui::Button("Cancel")){pendingDeletePage=0;ImGui::CloseCurrentPopup();}
                        ImGui::EndPopup();
                    }
                    ImGui::PopID();
                }
                if(reorderId)Doc.ReorderPage(reorderId,reorderDir);
                if(editId<0){int ownerId=w->id;Doc.DeletePage(-editId);w=Doc.Find(ownerId);if(!Doc.FindPage(insertionPage)&&w)insertionPage=ActivePage(*w);}
                if(editId>0)FocusPage(editId);
                if(Doc.PagesOf(w->id).size()<16&&Button("Add page",t,-1)){int page=Doc.AddPage(w->id,("Page "+std::to_string(Doc.PagesOf(w->id).size()+1)).c_str());if(page)FocusPage(page);}
            }
        }
        if(selection!=0&&ImGui::CollapsingHeader("Move to page"))
        {
            std::string current=w->parentPage&&Doc.FindPage(w->parentPage)?Doc.FindPage(w->parentPage)->title.data():"Window";
            if(ImGui::BeginCombo("##move",current.c_str()))
            {
                if(ImGui::Selectable("Window",w->parentPage==0)){MoveSelectedTo(w->id,0);}
                for(const auto& p:Doc.pages)if(Doc.CanMove(w->id,p.id))
                {
                    ImGui::PushID(p.id);std::string label=std::string(Doc.Find(p.owner)->text.data())+" / "+p.title.data();
                    if(ImGui::Selectable(label.c_str(),w->parentPage==p.id))MoveSelectedTo(w->id,p.id);ImGui::PopID();
                }
                ImGui::EndCombo();
            }
        }
        if(ImGui::CollapsingHeader("Appearance"))
        {
            EditFloat("Font size (0 = default)",w->fontSize,0,72);EditFloat("Opacity",w->opacity,.05f,1);
            Field("Tooltip");ImGui::InputText("##tooltip",w->tooltip.data(),w->tooltip.size());
            EditStyle(w->style,DesignTheme(Doc,t.Scale),false);
        }
        Doc.ClampTree();
        if(selection==0){ImGui::PopID();return;}
        if(Button("Duplicate",t,-1))PasteSelection(true);
        if(Button("Bring to front",t,-1)){auto it=std::find_if(Doc.widgets.begin(),Doc.widgets.end(),[&](const Widget& a){return a.id==selection;});if(it!=Doc.widgets.end())std::rotate(it,it+1,Doc.widgets.end());}
        if(Button("Send to back",t,-1)){auto it=std::find_if(Doc.widgets.begin(),Doc.widgets.end(),[&](const Widget& a){return a.id==selection;});if(it!=Doc.widgets.end())std::rotate(Doc.widgets.begin(),it,it+1);}
        if(Button("Delete component",t,-1))DeleteSelection();
        ImGui::PopID();
    }
    else if(auto* p=Doc.FindPage(editingPage))
    {
        ImGui::TextUnformatted("Page properties");Field("Page name");ImGui::InputText("##pageTitle",p->title.data(),p->title.size());
        auto r=Doc.Area(p->id);ImGui::Text("Canvas: %d x %d",r.width,r.height);
        if(ImGui::CollapsingHeader("Page layout",ImGuiTreeNodeFlags_DefaultOpen)&&LayoutControls(p->layout))Doc.responsive=true;
        if(Button("Select owner",t,-1)){int owner=p->owner;auto* w=Doc.Find(owner);if(w){editingPage=w->parentPage;insertionPage=p->id;Select(owner);}}
        if(Button("Return to window",t,-1))FocusPage(0);
    }
    else
    {
        Field("Window title");ImGui::InputText("##title",Doc.title.data(),Doc.title.size());
        EditInt("Artboard width",Doc.width,160,1600);EditInt("Artboard height",Doc.height,100,1200);
        Doc.width=std::clamp(Doc.width,160,1600);Doc.height=std::clamp(Doc.height,100,1200);
        Doc.ClampTree();
        if(project.windows.size()>1&&ImGui::CollapsingHeader("Project window",ImGuiTreeNodeFlags_DefaultOpen))
        {
            auto* entry=project.Find(project.activeId);
            if(entry)
            {
                Field("C++ window name");ImGui::InputText("##windowCodeName",entry->codeName.data(),entry->codeName.size());
                if(!project.ValidName(*entry))ImGui::TextWrapped("Use a unique C++ identifier. Fallback: %s",project.MemberName(*entry).c_str());
                else ImGui::TextDisabled("State: %s",project.MemberName(*entry).c_str());
                EditBool("Visible on startup",entry->initiallyOpen,t);
            }
        }
        if(ImGui::CollapsingHeader("Window controls",ImGuiTreeNodeFlags_DefaultOpen))
        {
            auto& c=Doc.chrome;
            EditBool("Resizable",Doc.resizable,t);
            if(ImGui::IsItemHovered())ImGui::SetTooltip("Allow the designed window to be resized at runtime.");
            EditBool("Custom Nova title bar",c.enabled,t);
            if(c.enabled)
            {
                EditBool("Show minimize",c.showMinimize,t);
                EditBool("Show maximize / restore",c.showMaximize,t);
                EditBool("Show close",c.showClose,t);
                EditBool("Center title",c.centerTitle,t);
                EditBool("Show icon",c.showIcon,t);
                if(c.showIcon)
                {
                    const char* icons[]={"Nova diamond","Search","Check","Plus","Minus","Cross","Play","Pause","Home","Settings","Folder","Save","Picture","Trash","Lock","Heart","Star"};
                    Combo("Window icon",c.icon,icons,17);
                }
                EditBool("Show control symbols",c.showSymbols,t);
                if(!c.showSymbols)EditBool("Symbols on hover",c.symbolsOnHover,t);
                if(ImGui::TreeNode("Title bar sizing & colors"))
                {
                    EditInt("Title bar height",c.height,20,96);c.height=std::clamp(c.height,20,96);
                    EditInt("Control size",c.buttonSize,4,40);c.buttonSize=std::clamp(c.buttonSize,4,40);
                    EditInt("Control spacing",c.buttonSpacing,0,40);c.buttonSpacing=std::clamp(c.buttonSpacing,0,40);
                    EditInt("Title bar padding",c.padding,0,64);c.padding=std::clamp(c.padding,0,64);
                    EditInt("Icon size",c.iconSize,4,64);c.iconSize=std::clamp(c.iconSize,4,64);
                    Field("Minimize color");ImGui::ColorEdit4("##mincolor",c.minimizeColor.data());
                    Field("Maximize color");ImGui::ColorEdit4("##maxcolor",c.maximizeColor.data());
                    Field("Close color");ImGui::ColorEdit4("##closecolor",c.closeColor.data());
                    ImGui::TreePop();
                }
            }
        }
        if(ImGui::CollapsingHeader("Responsive layout",ImGuiTreeNodeFlags_DefaultOpen))
        {
            if(LayoutControls(Doc.layout))Doc.responsive=true;
            EditBool("Resize with host window",Doc.responsive,t);
        }
        const char* names[]={"Classic","Eclipse Orbit","Nebula","Vanguard","Mono","Ember","Slate"};
        Combo("Theme",Doc.theme,names,7);EditBool("Animations",Doc.animations,t);
        if(ImGui::CollapsingHeader("Custom theme"))EditStyle(Doc.style,DesignTheme(Doc,t.Scale),true);
    }
    ImGui::Spacing();Heading("PROJECT");
    EditBool("8 px snap",snap,t);EditBool("Show grid",grid,t);
    Field("Project file");ImGui::InputText("##path",path.data(),path.size());
    Field("Export header");ImGui::InputText("##export",exportPath.data(),exportPath.size());
    Field("Export main.cpp");ImGui::InputText("##mainExport",mainPath.data(),mainPath.size());
}
void Showcase::RecordEvents(const Widget& w,unsigned mask)
{RecordEvents(PreviewDoc,w,mask,previewProject.windows.size()>1);}
void Showcase::RecordEvents(const Document& doc,const Widget& w,unsigned mask,bool prefix)
{
    if(!mask||!w.enabled)return;
    for(int p=w.parentPage;p;)
    {
        auto* page=doc.FindPage(p);auto* owner=page?doc.Find(page->owner):nullptr;
        if(!owner||!owner->enabled)return;
        p=owner->parentPage;
    }
    for(int i=0;i<4;i++)if(mask&(1u<<i))
    {
        auto handler=HandlerName(w,i);
        std::string message=(prefix?std::string(doc.title.data())+" / ":"")+doc.MemberName(w)+"  /  "+SignalNames[i];
        if(!handler.empty())message+="  ->  "+handler;
        else message+="  (unbound)";
        if(previewEvents.size()>=128)previewEvents.erase(previewEvents.begin());
        previewEvents.push_back(std::move(message));
    }
}
void Showcase::EventLog()
{
    Heading("EVENT LOG");
    if(Button("Clear log",Theme,-1))previewEvents.clear();
    ImGui::TextDisabled("Interact with the preview to test signals.");
    ImGui::BeginChild("##eventLog",{0,0});
    if(previewEvents.empty())ImGui::TextDisabled("No events yet");
    for(auto it=previewEvents.rbegin();it!=previewEvents.rend();++it){ImGui::TextWrapped("%s",it->c_str());ImGui::Separator();}
    ImGui::EndChild();
}
void Showcase::LogWindowAction(const Document& doc,Nova::WindowAction action)
{
    if(action==Nova::WindowAction::None)return;
    std::string prefix=previewProject.windows.size()>1?std::string(doc.title.data())+" / ":"";
    if(previewEvents.size()>=128)previewEvents.erase(previewEvents.begin());
    previewEvents.push_back(prefix+(action==Nova::WindowAction::Close?"Window / Close":action==Nova::WindowAction::Minimize?"Window / Minimize":"Window / Maximize / restore"));
}
void Showcase::PreviewLauncher()
{
    Heading("PROJECT PREVIEW");
    if(Button("Single preview",Theme)){StartPreview(false);return;}
    ImGui::SameLine();if(Button("Show all",Theme))for(auto& [id,slot]:previewWindows)slot.open=true;
    ImGui::SameLine();if(Button("Hide all",Theme))for(auto& [id,slot]:previewWindows)slot.open=false;
    ImGui::TextWrapped("Open, move and interact with the designed windows. Reopen hidden windows here.");
    for(const auto& w:previewProject.windows)
    {
        ImGui::PushID(w.id);
        auto& slot=previewWindows[w.id];
        const std::string label=std::string(*w.document.title.data()?w.document.title.data():"(Untitled)")+"###previewOpen";
        EditBool(label.c_str(),slot.open,Theme);
        ImGui::SameLine();ImGui::TextDisabled("%s",previewProject.MemberName(w).c_str());
        ImGui::PopID();
    }
}
void Showcase::DrawFloatingPreviews()
{
    int order=0;
    for(const auto& w:previewProject.windows)
    {
        auto& slot=previewWindows[w.id];++order;
        if(!slot.open)continue;
        const auto& doc=w.document;
        auto theme=DesignTheme(doc,Theme.Scale);const float s=theme.Scale;
        DesignPalette previewPalette(theme);
        float offset=float((order-1)%8)*38*s;
        if(!slot.positioned)ImGui::SetNextWindowPos({220*s+offset,100*s+offset},ImGuiCond_Always);
        const auto pad=ImGui::GetStyle().WindowPadding;
        if(!slot.positioned||!doc.resizable)ImGui::SetNextWindowSize({doc.width*s+(doc.chrome.enabled?0.f:2*pad.x),
            doc.height*s+(doc.chrome.enabled?doc.chrome.height*s:2*pad.y+ImGui::GetFrameHeight())},ImGuiCond_Always);
        slot.positioned=true;
        if(doc.chrome.enabled)
        {
            ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding,ImVec2(0,0));
            ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize,0.f);
            ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing,{ImGui::GetStyle().ItemSpacing.x,0});
        }
        ImGui::PushStyleColor(ImGuiCol_WindowBg,theme.Window);
        ImGui::PushStyleColor(ImGuiCol_TitleBg,theme.TitleBar);
        ImGui::PushStyleColor(ImGuiCol_TitleBgActive,theme.TitleBar);
        const std::string label=std::string(doc.title.data())+"###NovaPreview_"+std::to_string(w.id);
        bool shown=ImGui::Begin(label.c_str(),&slot.open,ImGuiWindowFlags_NoSavedSettings|(doc.chrome.enabled?(ImGuiWindowFlags_NoTitleBar|ImGuiWindowFlags_NoCollapse):0)|(doc.resizable?0:ImGuiWindowFlags_NoResize));
        Nova::WindowAction action=Nova::WindowAction::None;
        if(shown)
        {
            if(doc.chrome.enabled)action=Nova::TitleBar("DesignedTitleBar",WindowTitleConfig(doc),theme).Action;
            auto origin=ImGui::GetCursorScreenPos();auto available=ImGui::GetContentRegionAvail();
            int width=doc.responsive?std::max(1,int(std::round(available.x/s))):doc.width;
            int height=doc.responsive?std::max(1,int(std::round(available.y/s))):doc.height;
            slot.width=width;slot.height=height;
            auto resolved=doc.Resolve(width,height);
            ImGui::Dummy({width*s,height*s});auto end=ImGui::GetCursorScreenPos();
            for(auto& [id,state]:slot.states){state.clicked=false;state.action=Nova::WindowAction::None;state.eventMask=0;}
            std::function<void(int,ImVec2,const Nova::Theme&)> render=[&](int page,ImVec2 p,const Nova::Theme& t)
            {
                for(const auto& widget:resolved.widgets)if(widget.parentPage==page&&widget.width>0&&widget.height>0)
                {
                    auto it=slot.states.find(widget.id);if(it==slot.states.end())it=slot.states.emplace(widget.id,InitialState(widget)).first;
                    auto pages=doc.PagesOf(widget.id);
                    if(pages.empty())DrawWidget(widget,it->second,p,t,Drops,false);
                    else DrawPageWidget(widget,it->second,p,t,Drops,false,pages,render);
                    RecordEvents(doc,widget,it->second.eventMask,true);
                }
            };
            render(0,origin,theme);ImGui::SetCursorScreenPos(end);ImGui::Dummy({0,0});
        }
        ImGui::End();ImGui::PopStyleColor(3);if(doc.chrome.enabled)ImGui::PopStyleVar(3);
        if(!slot.open)action=Nova::WindowAction::Close;
        if(action==Nova::WindowAction::Close)slot.open=false;
        LogWindowAction(doc,action);
    }
}
void Showcase::Canvas()
{
    if(mode==3){PreviewLauncher();return;}
    if(mode==2)
    {
        ImGui::TextUnformatted("Generated native C++");
        if(Button("UI header",Theme,0,false,sourcePart==0))sourcePart=0;
        ImGui::SameLine();if(Button("main.cpp",Theme,0,false,sourcePart==1))sourcePart=1;
        ImGui::SameLine();if(Button("Copy main.cpp",Theme))
        {
            try {auto code=MainSource();ImGui::SetClipboardText(code.c_str());status="main.cpp copied";}
            catch(const std::exception&){status="Invalid export paths";}
        }
        ImGui::SameLine();if(Button("Export app files",Theme,0,true))
        {
            try
            {
                if(*mainPath.data()&&fs::exists(PathFromText(mainPath.data())))ImGui::OpenPopup("Replace existing main.cpp?");
                else ExportApplication(false);
            }
            catch(const std::exception&){status="Invalid export paths";}
        }
        if(ImGui::BeginPopupModal("Replace existing main.cpp?",nullptr,ImGuiWindowFlags_AlwaysAutoResize))
        {
            ImGui::TextUnformatted("The existing main.cpp may contain your application logic.");
            ImGui::TextWrapped("Export the header and replace: %s",mainPath.data());
            if(Button("Replace and export",Theme,0,true)){ExportApplication(true);ImGui::CloseCurrentPopup();}
            ImGui::SameLine();if(Button("Cancel",Theme)){ImGui::CloseCurrentPopup();}
            ImGui::EndPopup();
        }
        ImGui::TextDisabled(sourcePart==1?"Starter for NovaUI 1.26.0-rc.2 and newer.":"Includes MakeDesignedAppOptions() when <nova/app.hpp> is available.");
        std::string code;
        try {code=sourcePart==1?MainSource():GenerateProject(ProjectSnapshot());}
        catch(const std::exception&){code="// Invalid export paths. Check the Project properties.";}
        ImGui::PushID(sourcePart);ImGui::InputTextMultiline("##source",code.data(),code.size()+1,ImVec2(-1,-1),ImGuiInputTextFlags_ReadOnly);ImGui::PopID();
        return;
    }
    auto& doc=mode==1?PreviewDoc:Doc;
    if(editingPage&&!Doc.FindPage(editingPage))FocusPage(0);
    const int rootPage=mode==1?0:editingPage;
    if(mode==1)
    {
        if(previewWidth<=0||!doc.resizable)previewWidth=doc.width;
        if(previewHeight<=0||!doc.resizable)previewHeight=doc.height;
        if(doc.resizable&&previewResizing&&ImGui::IsMouseDown(0))
        {
            const auto m=ImGui::GetIO().MousePos;
            previewWidth=std::clamp(previewStartWidth+int(std::round((m.x-previewResizeStart.x)/Theme.Scale)),80,2048);
            previewHeight=std::clamp(previewStartHeight+int(std::round((m.y-previewResizeStart.y)/Theme.Scale)),60,1600);
        }
        else previewResizing=false;
    }
    auto resolved=doc.Resolve(mode==1?previewWidth:doc.width,mode==1?previewHeight:doc.height);
    const auto area=resolved.Area(rootPage);
    const auto mouse=ImGui::GetIO().MousePos;
    const auto* focus=doc.FindPage(rootPage);
    ImGui::Text("%s: %s   %d x %d",mode==1?"PREVIEW":"DESIGN",focus?focus->title.data():doc.title.data(),area.width,area.height);
    if(mode==0&&rootPage){ImGui::SameLine();if(Button("Parent",Theme,0)){auto* owner=Doc.Find(focus->owner);FocusPage(owner?owner->parentPage:0);return;}ImGui::SameLine();if(Button("Window",Theme,0)){FocusPage(0);return;}}
    if(mode==0)
    {
        ImGui::SameLine();char caption[32];std::snprintf(caption,sizeof caption,"%d%%###zoom",int(std::round(zoom*100)));
        if(Button(caption,Theme))ImGui::OpenPopup("##zoomMenu");
        if(ImGui::BeginPopup("##zoomMenu"))
        {
            for(float z:{.5f,.75f,1.f,1.25f,1.5f,2.f})
            {
                char label[32];std::snprintf(label,sizeof label,"%d%%",int(z*100));
                if(ImGui::Selectable(label,zoom==z)){zoom=z;pan={};}
            }
            if(ImGui::MenuItem("Reset view")){zoom=1;pan={};}
            ImGui::EndPopup();
        }
        if(ImGui::IsItemHovered())ImGui::SetTooltip("Canvas zoom | middle mouse drag to pan");
    }
    else if(mode==1)
    {
        if(previewProject.windows.size()>1){ImGui::SameLine();if(Button("Preview all",Theme)){StartPreview(true);return;}}
        ImGui::SameLine();
        if(doc.resizable){if(Button("Preview size",Theme))ImGui::OpenPopup("##resizePreview");}
        else ImGui::TextDisabled("Fixed size");
        if(ImGui::BeginPopup("##resizePreview"))
        {
            EditInt("Width",previewWidth,80,2048);EditInt("Height",previewHeight,60,1600);
            previewWidth=std::clamp(previewWidth,80,2048);previewHeight=std::clamp(previewHeight,60,1600);
            if(Button("Reset to design",Theme,-1)){previewWidth=doc.width;previewHeight=doc.height;}
            ImGui::EndPopup();
        }
    }
    const float s=Theme.Scale*(mode==0?zoom:1.f);
    auto designTheme=DesignTheme(doc,s);if(mode==0)designTheme.Animations.Enabled=false;
    ImGui::BeginChild("##artscroll",ImVec2(0,0),ImGuiChildFlags_Borders,ImGuiWindowFlags_HorizontalScrollbar);
    if(mode==0)
    {
        bool hovered=ImGui::IsWindowHovered(ImGuiHoveredFlags_ChildWindows|ImGuiHoveredFlags_AllowWhenBlockedByActiveItem);
        if(hovered&&ImGui::IsMouseClicked(2))panning=true;
        if(!ImGui::IsMouseDown(2))panning=false;
        if(panning){auto delta=ImGui::GetIO().MouseDelta;pan.x+=delta.x;pan.y+=delta.y;}
    }
    ImVec2 base=ImGui::GetCursorScreenPos();
    const bool custom= rootPage==0 && doc.chrome.enabled;
    const float titleHeight=custom?float(doc.chrome.height):36.f;
    ImVec2 a=Offset(base,16*s+(mode==0?pan.x:0),16*s+(mode==0?pan.y:0)),origin=Offset(a,0,titleHeight*s);
    ImVec2 b=Offset(origin,area.width*s,area.height*s);
    auto* dl=ImGui::GetWindowDrawList();
    dl->AddRectFilled(a,b,Color(designTheme.Window),6*s);
    if(custom)
    {
        ImGui::SetCursorScreenPos(a);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding,ImVec2(0,0));
        ImGui::PushStyleVar(ImGuiStyleVar_ChildBorderSize,0.f);
        auto flags=ImGuiWindowFlags_NoBackground|ImGuiWindowFlags_NoScrollbar|ImGuiWindowFlags_NoScrollWithMouse|(mode==0?ImGuiWindowFlags_NoInputs:0);
        if(ImGui::BeginChild("##windowChrome",ImVec2(area.width*s,titleHeight*s),ImGuiChildFlags_None,flags))
        {
            auto config=WindowTitleConfig(doc);config.TopRounding=6*s;
            if(mode==0&&zoom!=1.f)ImGui::PushFont(nullptr,ImGui::GetFontSize()*zoom);
            auto result=Nova::TitleBar("DesignedTitleBar",config,designTheme);
            if(mode==0&&zoom!=1.f)ImGui::PopFont();
            if(mode==1)LogWindowAction(doc,result.Action);
        }
        ImGui::EndChild();ImGui::PopStyleVar(2);
    }
    else
    {
        dl->AddRectFilled(a,Offset(origin,area.width*s,0),Color(designTheme.TitleBar),6*s,ImDrawFlags_RoundCornersTop);
        dl->AddText(ImGui::GetFont(),ImGui::GetFontSize()*(mode==0?zoom:1.f),Offset(a,12*s,9*s),Color(designTheme.Text),focus?focus->title.data():doc.title.data());
    }
    dl->AddRect(a,b,Color(designTheme.Border),6*s);
    const bool over=ImGui::IsWindowHovered(ImGuiHoveredFlags_ChildWindows|ImGuiHoveredFlags_AllowWhenBlockedByActiveItem)&&In(mouse,origin,b);
    auto coord=[&](float v){int x=int(std::round(v/s));return snap?int(std::round(x/8.f))*8:x;};
    struct Hit {int page=0,widget=0;ImVec2 pageOrigin{};};
    std::function<Hit(int,ImVec2)> hit=[&](int page,ImVec2 p)->Hit
    {
        int id=resolved.Hit(int((mouse.x-p.x)/s),int((mouse.y-p.y)/s),page);
        auto* w=resolved.Find(id);
        if(w&&ActivePage(*w))
        {
            auto r=LayoutFor(*w).body;auto body=Offset(p,(w->x+r.x)*s,(w->y+r.y)*s);
            if(In(mouse,body,Offset(body,r.width*s,r.height*s)))return hit(ActivePage(*w),body);
        }
        return {page,id,p};
    };
    std::function<bool(int,ImVec2,int,ImVec2&)> locate=[&](int page,ImVec2 p,int id,ImVec2& out)->bool
    {
        for(const auto& w:resolved.widgets)if(w.parentPage==page)
        {
            if(w.id==id){out=Offset(p,w.x*s,w.y*s);return true;}
            if(int active=ActivePage(w)){auto r=LayoutFor(w).body;if(locate(active,Offset(p,(w.x+r.x)*s,(w.y+r.y)*s),id,out))return true;}
        }
        return false;
    };
    if(mode==0)
    {
        dl->PushClipRect(origin,b,true);
        if(grid)for(int x=0;x<area.width;x+=16)for(int y=0;y<area.height;y+=16)
            dl->AddCircleFilled(Offset(origin,x*s,y*s),1.f,IM_COL32(85,92,105,95),5);
        dl->PopClipRect();
        if(palette>=0&&ImGui::IsMouseReleased(0)&&over&&doc.widgets.size()<1000)
        {
            auto h=hit(rootPage,origin);Select(Doc.Add(Kind(palette),coord(mouse.x-h.pageOrigin.x),coord(mouse.y-h.pageOrigin.y),h.page).id);insertionPage=h.page;palette=-1;
        }
        if(over&&ImGui::IsMouseClicked(0)&&palette<0&&!panning)
        {
            auto* old=Doc.Find(selection);ImVec2 pos{};
            bool modifier=ImGui::GetIO().KeyCtrl||ImGui::GetIO().KeyShift;
            resize=!modifier&&SelectionIds().size()==1&&old&&!Doc.Managed(*old)&&locate(rootPage,origin,old->id,pos)&&In(mouse,Offset(pos,old->width*s-10*s,old->height*s-10*s),Offset(pos,old->width*s+1,old->height*s+1));
            if(!resize)
            {
                auto h=hit(rootPage,origin);insertionPage=h.page;
                if(!h.widget)
                {
                    if(!modifier)Select(0);
                    if(auto* w=Doc.Find(selection);w&&w->parentPage!=h.page)Select(0);
                    marquee=true;marqueePage=h.page;marqueeStart=mouse;marqueeOrigin=h.pageOrigin;drag=0;
                }
                else
                {
                    if(modifier)Select(h.widget,true);
                    else if(!IsSelected(h.widget))Select(h.widget);
                    if(auto* w=Doc.Find(h.widget);w&&ActivePage(*w))insertionPage=ActivePage(*w);
                    if(!modifier){auto ids=SelectionIds();bool managed=false;for(int id:ids)if(auto* widget=Doc.Find(id);widget&&Doc.Managed(*widget))managed=true;if(!managed){drag=h.widget;dragStart=mouse;dragPositions=Positions(Doc,ids);}}
                }
            }
            if(resize&&old){drag=old->id;dragStart=mouse;startX=old->x;startY=old->y;startW=old->width;startH=old->height;}
        }
        if(drag&&ImGui::IsMouseDown(0))
        {
            if(auto* w=Doc.Find(drag);w&&ImGui::IsMouseDragging(0,2))
            {
                float dx=mouse.x-dragStart.x,dy=mouse.y-dragStart.y;
                if(resize){w->width=coord(startW*s+dx);w->height=coord(startH*s+dy);Doc.ClampTree();}
                else if(!dragPositions.empty())
                {
                    const auto anchor=dragPositions.front();
                    Translate(Doc,dragPositions,coord(anchor.x*s+dx)-anchor.x,coord(anchor.y*s+dy)-anchor.y);
                }
            }
        }
        else drag=0;
        if(marquee&&ImGui::IsMouseReleased(0))
        {
            float l=std::min(mouse.x,marqueeStart.x),r=std::max(mouse.x,marqueeStart.x);
            float top=std::min(mouse.y,marqueeStart.y),bot=std::max(mouse.y,marqueeStart.y);
            if(r-l>3||bot-top>3)for(const auto& w:resolved.widgets)if(w.parentPage==marqueePage&&w.width>0&&w.height>0)
            {
                auto p=Offset(marqueeOrigin,w.x*s,w.y*s);auto q=Offset(p,w.width*s,w.height*s);
                if(p.x<r&&q.x>l&&p.y<bot&&q.y>top&&!IsSelected(w.id))
                {if(!selection)Select(w.id);else extraSelection.push_back(w.id);}
            }
            marquee=false;
        }
    }
    if(mode==0)resolved=doc.Resolve(doc.width,doc.height);
    if(mode==1&&doc.resizable&&ImGui::IsMouseClicked(0)&&In(mouse,Offset(b,-9*s,-9*s),Offset(b,3*s,3*s)))
    {previewResizing=true;previewResizeStart=mouse;previewStartWidth=previewWidth;previewStartHeight=previewHeight;}
    ImGui::SetCursorScreenPos(base);
    ImGui::Dummy(ImVec2(std::max(1.f,b.x-base.x),std::max(1.f,b.y-base.y)));ImVec2 end=ImGui::GetCursorScreenPos();
    if(mode==0)ImGui::PushStyleVar(ImGuiStyleVar_DisabledAlpha,1.0f);
    Nova::FileDropQueue emptyDrops;
    if(mode==1)for(auto& pair:previewStates){pair.second.clicked=false;pair.second.action=Nova::WindowAction::None;pair.second.eventMask=0;}
    std::function<void(int,ImVec2,const Nova::Theme&)> render=[&](int page,ImVec2 p,const Nova::Theme& t)
    {
        for(const auto& w:resolved.widgets)if(w.parentPage==page&&w.width>0&&w.height>0)
        {
            auto pages=doc.PagesOf(w.id);
            if(mode==0)
            {
                auto st=InitialState(w);
                if(pages.empty())DrawWidget(w,st,p,t,emptyDrops,true,zoom);
                else
                {
                    int old=ActivePage(w);for(int i=0;i<int(pages.size());++i)if(pages[i]->id==old)st.index=i;
                    DrawPageWidget(w,st,p,t,emptyDrops,true,pages,render,zoom);
                    int active=pages[std::clamp(st.index,0,int(pages.size())-1)]->id;
                    if(active!=old){activePages[w.id]=active;insertionPage=active;Select(w.id);drag=0;}
                }
            }
            else
            {
                auto it=previewStates.find(w.id);if(it==previewStates.end())it=previewStates.emplace(w.id,InitialState(w)).first;
                auto& st=it->second;
                if(pages.empty())DrawWidget(w,st,p,t,Drops,false);
                else DrawPageWidget(w,st,p,t,Drops,false,pages,render);
                RecordEvents(w,st.eventMask);
            }
        }
    };
    if(mode==0&&zoom!=1.f)ImGui::PushFont(nullptr,ImGui::GetFontSize()*zoom);
    { DesignPalette previewPalette(designTheme); render(rootPage,origin,designTheme); }
    if(mode==0&&zoom!=1.f)ImGui::PopFont();
    if(mode==0)
    {
        ImGui::PopStyleVar();
        auto* overlay=ImGui::GetForegroundDrawList();
        auto clip=ImGui::GetCurrentWindow()->ClipRect;overlay->PushClipRect(clip.Min,clip.Max,true);
        const auto ids=SelectionIds();
        for(int id:ids)
        {
            ImVec2 p{};auto* w=resolved.Find(id);
            if(w&&w->width>0&&w->height>0&&locate(rootPage,origin,id,p))
            {
                auto q=Offset(p,w->width*s,w->height*s);
                overlay->AddRect(p,q,IM_COL32(169,148,255,255),0,0,1.5f*Theme.Scale);
                if(ids.size()==1&&!Doc.Managed(*w))overlay->AddRectFilled(Offset(q,-8*s,-8*s),q,IM_COL32(169,148,255,255));
            }
        }
        if(marquee)
        {
            ImVec2 l{std::min(mouse.x,marqueeStart.x),std::min(mouse.y,marqueeStart.y)},r{std::max(mouse.x,marqueeStart.x),std::max(mouse.y,marqueeStart.y)};
            overlay->AddRectFilled(l,r,IM_COL32(99,160,235,40));overlay->AddRect(l,r,IM_COL32(99,160,235,230));
        }
        overlay->PopClipRect();
    }
    if(mode==1&&doc.resizable)
    {
        auto* overlay=ImGui::GetForegroundDrawList();auto clip=ImGui::GetCurrentWindow()->ClipRect;
        overlay->PushClipRect(clip.Min,clip.Max,true);overlay->AddRectFilled(Offset(b,-8*s,-8*s),b,IM_COL32(100,176,224,255));overlay->PopClipRect();
    }
    ImGui::SetCursorScreenPos(end);ImGui::Dummy(ImVec2(1,1));ImGui::EndChild();
}

Nova::TitleBarResult Showcase::Draw(ImVec2 clientSize,bool maximized)
{
    const Document frameBefore=Doc;historySkip=false;
    auto& t=Theme; float s=t.Scale;
    Title.Maximized=maximized;Title.Height=44;
    ImGui::SetNextWindowPos({0,0});ImGui::SetNextWindowSize(clientSize);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding,{0,0});
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding,0);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize,0);
    ImGui::Begin("##NovaHost",nullptr,ImGuiWindowFlags_NoDecoration|ImGuiWindowFlags_NoMove|ImGuiWindowFlags_NoSavedSettings|ImGuiWindowFlags_NoScrollbar);
    Keyboard();
    auto result=Nova::TitleBar("caption",Title,t);
    ImGui::SetCursorPosX(12*s);
    Toolbar();
    ImGui::SetCursorPosX(10*s);
    float h=std::max(100.f,ImGui::GetContentRegionAvail().y-36*s);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding,{10*s,10*s});
    ImGui::BeginChild("##left",{198*s,h},ImGuiChildFlags_Borders|ImGuiChildFlags_AlwaysUseWindowPadding);
    ImGui::BeginDisabled(mode==3);Palette();ImGui::EndDisabled();ImGui::EndChild();ImGui::SameLine();
    float center=std::max(100.f,ImGui::GetContentRegionAvail().x-280*s);
    ImGui::BeginChild("##center",{center,h},ImGuiChildFlags_Borders|ImGuiChildFlags_AlwaysUseWindowPadding);
    Canvas();ImGui::EndChild();ImGui::SameLine();
    ImGui::BeginChild("##right",{0,h},ImGuiChildFlags_Borders|ImGuiChildFlags_AlwaysUseWindowPadding);
    const int newEditorTheme=EditorThemePicker();
    if(mode==1||mode==3)EventLog();else Inspector();ImGui::EndChild();ImGui::PopStyleVar();
    if(palette>=0&&ImGui::IsMouseDown(0))
    {
        ImGui::BeginTooltip();ImGui::Text("Place %s",Name(Kind(palette)));ImGui::EndTooltip();
    }
    if(ImGui::IsMouseReleased(0))palette=-1;
    if(!historySkip)history.Observe(frameBefore,Doc,ImGui::IsMouseDown(0)||ImGui::IsAnyItemActive()||ImGui::GetIO().WantTextInput);
    ImGui::SetCursorPosX(12*s);
    ImGui::TextDisabled("%s  |  %zu components",status.c_str(),Doc.widgets.size());
    ImGui::End();ImGui::PopStyleVar(3);if(mode==3)DrawFloatingPreviews();Drops.Clear();
    if(newEditorTheme>=0&&SetEditorTheme(newEditorTheme))
    {
        status=std::string("Editor theme: ")+EditorThemeNames[newEditorTheme];
        if(!WriteEditorTheme(preferencesPath,newEditorTheme))status+=" (could not save preference)";
    }
    return result;
}
