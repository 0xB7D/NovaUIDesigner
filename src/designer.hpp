#pragma once
#include <nova/extras.hpp>
#include "widgets_designer.hpp"
#include <unordered_map>
#include "editor_tools.hpp"
#include "editor_preferences.hpp"

struct Showcase
{
    Nova::Theme Theme = Nova::SlateTheme();
    Nova::TitleBarConfig Title;
    std::filesystem::path preferencesPath;
    bool SetEditorTheme(int preset);
    void LoadEditorPreferences(const std::filesystem::path& file);
    int EditorThemePicker();
    Nova::FileDropQueue Drops;
    bool Smooth=true, RequestThemeApply=false, RequestStartupReplay=false;
    // Compatibility with the standalone NovaUI platform hosts.
    int Selected=0;
    Nova::TabOrientation Orientation=Nova::TabOrientation::Horizontal;
    static constexpr int PageCount=3;
    Designer::Document Doc, PreviewDoc;
    Designer::Project project, previewProject;
    struct PreviewWindow
    {
        bool open=true,positioned=false;
        int width=0,height=0;
        std::unordered_map<int,Designer::LiveState> states;
    };
    int previewId=1, pendingDeleteWindow=0;
    std::unordered_map<int,PreviewWindow> previewWindows;
    std::unordered_map<int,Designer::EditHistory> windowHistories;
    Designer::Project ProjectSnapshot() const;
    void ResetProject(Designer::Project loaded);
    bool SwitchWindow(int id);
    int AddWindow(bool duplicate=false);
    bool DeleteWindow(int id);
    void WindowMenu();
    void StartPreview(bool all=false);
    void StashPreview();
    bool SwitchPreview(int id);
    void PreviewLauncher();
    void DrawFloatingPreviews();
    void LogWindowAction(const Designer::Document& doc,Nova::WindowAction action);
    void RecordEvents(const Designer::Document& doc,const Designer::Widget& w,unsigned mask,bool prefix);

    std::unordered_map<int,Designer::LiveState> previewStates;
    std::vector<std::string> previewEvents;
    void RecordEvents(const Designer::Widget& w,unsigned mask);
    void EventLog();
    std::array<char,128> filter{};
    bool grid=true;
    int editingPage=0,insertionPage=0,pendingDeletePage=0;
    std::unordered_map<int,int> activePages; // owner widget ID -> stable page ID
    int ActivePage(const Designer::Widget& owner) const;
    void RevealPage(int page);
    void FocusPage(int page);
    void Hierarchy(int page);
    void MoveSelectedTo(int widget,int page);
    int selection=0, mode=0, drag=0, palette=-1;
    std::vector<int> extraSelection;
    std::vector<Designer::Positioned> dragPositions;
    Designer::EditHistory history;
    Designer::WidgetClipboard clipboard;
    bool historySkip=false,marquee=false,panning=false;
    int marqueePage=0;
    ImVec2 marqueeStart{},marqueeOrigin{},pan{};
    float zoom=1.f;
    int previewWidth=0,previewHeight=0;
    bool previewResizing=false;
    ImVec2 previewResizeStart{};
    int previewStartWidth=0,previewStartHeight=0;
    int pasteOffset=16;
    std::vector<int> SelectionIds() const;
    bool IsSelected(int id) const;
    void Select(int id,bool toggle=false);
    void SelectAll();
    void DeleteSelection();
    void CopySelection(bool cut=false);
    void PasteSelection(bool duplicate=false);
    void LayerSelection(int direction);
    void AlignSelection(Designer::AlignEdit action);
    void HistoryStep(bool redo);
    void EditMenu();
    void Keyboard();
    int startX=0,startY=0,startW=0,startH=0;
    ImVec2 dragStart{};
    bool resize=false, snap=true;
    struct ProjectEntry {std::string name,fullPath;bool directory=false;};
    std::vector<ProjectEntry> projectEntries;
    std::array<char,4096> browserDirectory{},browserFile{};
    std::string browserError;
    bool OpenProject(const std::string& filename);
    bool ScanProjectFolder(const std::string& folder);
    void BeginProjectBrowser();
    void ProjectBrowser();
    std::array<char,4096> path{"design.novaui"};
    std::array<char,256> exportPath{"DesignedUI.hpp"};
    std::array<char,4096> mainPath{"main.cpp"};
    int sourcePart=0; // 0: UI header, 1: starter entry point
    std::string MainSource() const;
    bool ExportApplication(bool overwriteMain=false);

    std::string status="Ready";
    Showcase();
    void InitializeImagePreview(){}
    Nova::TitleBarResult Draw(ImVec2 clientSize,bool maximized);
    void Canvas();
    void Inspector();
    void Palette();
    void Toolbar();
};
