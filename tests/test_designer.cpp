#include "designer.hpp"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <fstream>
#include <sstream>
#include <iostream>
#include <imgui_internal.h>
#include <cstring>
#include <filesystem>
#include <chrono>

int main()
{
    Designer::Document old;
    std::istringstream legacy("NOVA-DESIGN 1\n368 112 \"Nova Login\"\n3\n9 1 16 64 160 34 0 1 50 \"Login\" \"\"\n10 1 192 64 160 34 0 1 50 \"Register\" \"\"\n11 2 16 16 336 34 0 1 50 \"Username\" \"\"\n");
    assert(Designer::Load(old,legacy));assert(old.width==368&&old.height==112);
    assert(old.widgets.size()==3&&old.widgets[2].id==11&&old.widgets[2].width==336&&!old.widgets[2].showLabel);
    const auto loginCode=Designer::Generate(old);assert(loginCode.find("widget_11")!=std::string::npos&&loginCode.find("widget_9.clicked")!=std::string::npos);
    std::ofstream login("generated_login.hpp");login<<loginCode;login.close();

    Designer::Document d;d.width=1600;d.height=1200;d.theme=3;d.style.mask=17;d.style.rounding=4.5f;
    int x=4,y=4,colWidth=0;
    for(int k=0;k<int(Designer::Kind::Count);++k)
    {
        const auto info=Designer::Info(Designer::Kind(k));
        if(y+info.height>1190){x+=colWidth+4;y=4;colWidth=0;}
        auto& w=d.Add(Designer::Kind(k),x,y);y+=w.height+4;colWidth=std::max(colWidth,w.width);
        assert(w.id==k+1);
    }
    assert(d.Hit(10,10)==1);
    auto& button=d.widgets[1];
    std::snprintf(button.text.data(),button.text.size(),"Quote: \" \\ test");
    button.fontSize=18;button.opacity=.9f;std::snprintf(button.tooltip.data(),128,"A test tooltip");button.style.mask=5;button.style.accent={.7f,.2f,.4f,1};
    std::stringstream serialized;assert(Designer::Save(d,serialized));
    Designer::Document reloaded;assert(Designer::Load(reloaded,serialized));
    assert(Designer::Generate(d)==Designer::Generate(reloaded));
    std::istringstream bad("NOVA-DESIGN 2\n-1 0 \"bad\"\n0");
    assert(!Designer::Load(reloaded,bad));assert(reloaded.widgets.size()==size_t(Designer::Kind::Count));
    reloaded.Remove(3);assert(!reloaded.Find(3));assert(reloaded.Add(Designer::Kind::Button,0,0).id==int(Designer::Kind::Count)+1);
    std::ofstream out("generated_test.hpp");out<<Designer::Generate(d);out.close();

    Designer::Document blank=d;
    blank.title[0]='\0';
    for(auto& widget:blank.widgets)widget.text[0]='\0';
    for(auto& page:blank.pages)page.title[0]='\0';
    const auto blankCode=Designer::Generate(blank);
    assert(blankCode.find("Nova::Button(\"###nova_widget\"")!=std::string::npos);
    assert(blankCode.find("ImGui::Begin(\"###NovaDesignedWindow\"")!=std::string::npos);
    assert(blankCode.find("o.Placeholder=\"\"")!=std::string::npos);
    std::ofstream blankHeader("generated_blank.hpp");blankHeader<<blankCode;blankHeader.close();
    auto blankLogin=old;blankLogin.widgets[0].text[0]='\0';blankLogin.widgets[1].text[0]='\0';
    std::ofstream blankLoginHeader("generated_blank_login.hpp");blankLoginHeader<<Designer::Generate(blankLogin);blankLoginHeader.close();
    std::stringstream blankSaved;assert(Designer::Save(blank,blankSaved));
    Designer::Document blankRestored;assert(Designer::Load(blankRestored,blankSaved));
    assert(Designer::Generate(blankRestored)==blankCode);

    using namespace Designer;
    Document tabs;tabs.width=640;tabs.height=420;std::snprintf(tabs.title.data(),128,"Tabbed application");
    int owner=tabs.Add(Kind::Tabs,16,16).id;
    auto pages=tabs.PagesOf(owner);assert(pages.size()==2);int general=pages[0]->id,settings=pages[1]->id;
    int input=tabs.Add(Kind::TextBox,16,16,general).id;
    std::snprintf(tabs.Find(input)->text.data(),128,"Username");
    int go=tabs.Add(Kind::Button,16,64,general).id;std::snprintf(tabs.Find(go)->text.data(),128,"Login");
    int toggle=tabs.Add(Kind::Checkbox,16,16,settings).id;
    int save=tabs.Add(Kind::Button,16,64,settings).id;std::snprintf(tabs.Find(save)->text.data(),128,"Save");
    int nested=tabs.Add(Kind::Tabs,16,110,settings).id;tabs.Find(nested)->width=300;tabs.Find(nested)->height=112;tabs.Find(nested)->x=16;tabs.Find(nested)->y=110;tabs.ClampTree();
    auto children=tabs.PagesOf(nested);int nestedFirst=children[0]->id,nestedSecond=children[1]->id;
    int child1=tabs.Add(Kind::Label,8,8,nestedFirst).id;std::snprintf(tabs.Find(child1)->text.data(),128,"Nested One");
    int child2=tabs.Add(Kind::Label,8,8,nestedSecond).id;std::snprintf(tabs.Find(child2)->text.data(),128,"Nested Two");
    // Actual legacy v2 shape: navigation-only controls retain their original
    // geometry and can be upgraded explicitly rather than moving old designs.
    Document navOnly;int legacyOwner=navOnly.Add(Kind::Tabs,16,16).id;
    navOnly.pages.clear();navOnly.Find(legacyOwner)->width=330;navOnly.Find(legacyOwner)->height=48;
    std::stringstream v3;assert(Save(navOnly,v3));std::string line,legacy2;
    std::getline(v3,line);legacy2="NOVA-DESIGN 2\n";
    std::getline(v3,line);legacy2+=line+"\n";std::getline(v3,line);legacy2+=line+"\n";
    std::getline(v3,line);for(int i=0;i<3;i++)line.resize(line.rfind(' '));legacy2+=line+"\n";
    std::istringstream v2(legacy2);Document migrated;assert(Load(migrated,v2));
    std::stringstream v4old;assert(Save(navOnly,v4old));
    std::string v3compat="NOVA-DESIGN 3\n";
    std::getline(v4old,line);
    for(int i=0;i<4;i++){std::getline(v4old,line);v3compat+=line+"\n";}
    std::istringstream legacy3(v3compat);Document migrated3;assert(Load(migrated3,legacy3)&&!migrated3.responsive&&migrated3.layout.mode==0);

    assert(migrated.PagesOf(legacyOwner).empty()&&migrated.Find(legacyOwner)->height==48);
    assert(migrated.EnablePages(legacyOwner)&&migrated.PagesOf(legacyOwner).size()==3);
    std::cout<<"PASS: v2 navigation-only migration with optional Enable pages\n";
    assert(tabs.ValidateTree()&&!tabs.CanMove(owner,nestedFirst)&&!tabs.Move(owner,nestedFirst,0,0));
    assert(tabs.Hit(20,20,general)==input&&tabs.Hit(20,20,settings)==toggle);
    std::stringstream roundtrip;assert(Save(tabs,roundtrip));Document restored;assert(Load(restored,roundtrip));
    assert(Generate(tabs)==Generate(restored));assert(restored.Find(child1)->parentPage==nestedFirst);
    // Page reordering preserves initial selection; names and widget ownership are stable.
    assert(restored.ReorderPage(general,1));assert(restored.PagesOf(owner)[restored.Find(owner)->choice]->id==general);
    assert(restored.Move(input,settings,100,20));assert(restored.Find(input)->parentPage==settings);
    int duplicate=restored.Duplicate(owner);assert(duplicate&&restored.ValidateTree()&&restored.PagesOf(duplicate).size()==2);
    int before=int(restored.widgets.size());restored.Remove(duplicate);assert(int(restored.widgets.size())<before&&restored.ValidateTree());
    assert(restored.DeletePage(settings)&&!restored.Find(input)&&!restored.Find(child1)&&!restored.Find(child2)&&restored.ValidateTree());
    assert(!restored.DeletePage(general)); // cannot delete the final page.
    Document invalid=tabs;invalid.Find(owner)->parentPage=nestedFirst;assert(!invalid.ValidateTree());
    std::stringstream malformed;assert(Save(invalid,malformed));assert(!Load(restored,malformed)&&restored.ValidateTree());
    std::ofstream tabHeader("generated_tabs.hpp");tabHeader<<Generate(tabs);tabHeader.close();
    std::ofstream tabProject("TabbedExample.novaui");Save(tabs,tabProject);tabProject.close();
    std::cout<<"PASS: nested page model, ownership, reorder, reparent, duplicate, delete, cyclic input rejection and v3 round trip\n";

    ImGui::CreateContext();
    auto& io=ImGui::GetIO();
    io.DisplaySize={1280,800};io.DeltaTime=1.f/60;io.IniFilename=nullptr;
    unsigned char* pixels=nullptr; int width=0,height=0;
    io.Fonts->GetTexDataAsRGBA32(&pixels,&width,&height);
    Showcase editor;Nova::ApplyTheme(editor.Theme);
    for(int mode=0;mode<3;++mode)
    {
        editor.mode=mode;editor.PreviewDoc=editor.Doc;
        for(int frame=0;frame<3;++frame)
        {
            io.DisplaySize={1280,800};io.DeltaTime=1.f/60;
            ImGui::NewFrame();
            editor.Draw(io.DisplaySize,false);
            ImGui::Render();
            assert(ImGui::GetDrawData()->TotalVtxCount>100);
        }
    }
    editor.mode=0;
    auto frame=[&](ImVec2 mouse,int button=-1)
    {
        io.AddMousePosEvent(mouse.x,mouse.y);
        if(button>=0)io.AddMouseButtonEvent(0,button!=0);
        ImGui::NewFrame();editor.Draw(io.DisplaySize,false);ImGui::Render();
    };
    frame({-100,-100});frame({-100,-100});
    ImGuiWindow* canvas=nullptr;
    for(auto* window:GImGui->Windows)
        if(std::strstr(window->Name,"##artscroll")&&std::strstr(window->ParentWindow?window->ParentWindow->Name:"","##center")&&!std::strstr(window->ParentWindow->Name,"##artscroll"))canvas=window;
    assert(canvas);
    ImVec2 origin=ImVec2(canvas->DC.CursorStartPos.x+16,canvas->DC.CursorStartPos.y+52);
    ImVec2 point=ImVec2(origin.x+35,origin.y+35);
    frame(point);frame(point,1);
    assert(editor.selection==1);
    frame(ImVec2(point.x+64,point.y+48));frame(ImVec2(point.x+64,point.y+48),0);
    assert(editor.Doc.widgets[0].x==88&&editor.Doc.widgets[0].y==72);
    for(int k=0;k<int(Designer::Kind::Count);++k)
    {
        editor.Doc=Designer::Document();editor.Doc.width=640;editor.Doc.height=420;
        editor.Doc.Add(Designer::Kind(k),16,16);editor.selection=0;
        for(int empty=0;empty<2;++empty)
        {
            if(empty)
            {
                editor.Doc.title[0]='\0';
                editor.Doc.widgets[0].text[0]='\0';
                for(auto& page:editor.Doc.pages)page.title[0]='\0';
                editor.selection=editor.Doc.widgets[0].id;
            }
            editor.PreviewDoc=editor.Doc;editor.previewStates.clear();
            for(int mode=0;mode<2;++mode)
            {
                editor.mode=mode;frame({-100,-100});frame({-100,-100});
                assert(ImGui::GetDrawData()->TotalVtxCount>100);
            }
        }
        std::cout<<"Widget: "<<Designer::Name(Designer::Kind(k))<<" OK (normal and blank labels)\n";
    }
    editor.Doc=tabs;editor.FocusPage(0);editor.activePages.clear();editor.selection=0;
    frame({-100,-100});frame({-100,-100});
    origin=ImVec2(canvas->DC.CursorStartPos.x+16,canvas->DC.CursorStartPos.y+52);
    ImVec2 second=ImVec2(origin.x+16+350,origin.y+16+20);
    frame(second);frame(second,1);frame(second,0);frame(second);
    assert(editor.ActivePage(*editor.Doc.Find(owner))==settings);
    // Drop a component on the visible page at a blank location using the palette drag state.
    int count=int(editor.Doc.widgets.size());ImVec2 drop={origin.x+16+320,origin.y+16+52+95};
    frame({30,110});frame({30,110},1);editor.palette=int(Kind::Button);frame(drop);frame(drop,0);frame(drop);
    assert(int(editor.Doc.widgets.size())==count+1&&editor.Doc.widgets.back().parentPage==settings);
    editor.FocusPage(general);frame({-100,-100});frame({-100,-100});assert(editor.editingPage==general);
    editor.FocusPage(0);editor.PreviewDoc=tabs;editor.previewStates.clear();editor.mode=1;
    frame({-100,-100});frame({-100,-100});
    origin=ImVec2(canvas->DC.CursorStartPos.x+16,canvas->DC.CursorStartPos.y+52);
    second=ImVec2(origin.x+16+350,origin.y+16+20);
    frame(second);frame(second,1);frame(second,0);frame(second);
    assert(editor.previewStates.at(owner).index==1);
    assert(editor.previewStates.count(toggle)&&editor.previewStates.count(save));
    std::cout<<"PASS: editor tab switching, page-local palette drop, focused page editing and preview navigation\n";
    // Model regressions: exact spacing, group bounds, subtree clipboard and
    // transaction coalescing for continuous mouse/property gestures.
    Document edits;edits.width=640;edits.height=420;
    int a=edits.Add(Kind::Button,16,16).id,b=edits.Add(Kind::Button,200,100).id,c=edits.Add(Kind::Button,420,150).id;
    edits.Find(a)->width=80;edits.Find(b)->width=100;edits.Find(c)->width=120;
    assert(AlignWidgets(edits,{a,b,c},AlignEdit::Top));
    assert(edits.Find(a)->y==edits.Find(c)->y);
    assert(AlignWidgets(edits,{a,b,c},AlignEdit::DistributeX));
    assert(std::abs((edits.Find(b)->x-edits.Find(a)->x-80)-(edits.Find(c)->x-edits.Find(b)->x-100))<=1);
    auto positions=Positions(edits,{a,b,c});int distance=edits.Find(c)->x-edits.Find(a)->x;
    Translate(edits,positions,10000,10000);assert(edits.Find(c)->x+120==edits.width&&edits.Find(c)->x-edits.Find(a)->x==distance);
    EditHistory journal;Document initial=edits;
    edits.Find(a)->text[0]='A';journal.Observe(initial,edits,true);
    auto previous=edits;edits.Find(a)->text[0]='X';journal.Observe(previous,edits,true);
    journal.Observe(edits,edits,false);assert(journal.undo.size()==1);
    auto finalEdit=edits;assert(journal.Undo(edits)&&edits==initial);
    assert(journal.Redo(edits)&&edits==finalEdit);
    assert(journal.Undo(edits));previous=edits;edits.Find(a)->text[0]='C';journal.Observe(previous,edits,false);assert(journal.redo.empty());
    WidgetClipboard clip;clip.Copy(tabs,{owner});
    Document destination;auto pasted=clip.Paste(destination,0);
    assert(pasted.size()==1&&destination.ValidateTree()&&destination.widgets.size()==tabs.widgets.size()&&destination.pages.size()==tabs.pages.size());
    auto repeated=clip.Paste(destination,0,32);assert(repeated.size()==1&&repeated[0]!=pasted[0]&&destination.ValidateTree());
    std::cout<<"PASS: group align/distribute, bounded movement, transactional history and recursive clipboard\n";
    // Actual canvas events, including modifier click, grouped drag, marquee,
    // undo/redo shortcuts and copy/paste keyboard paths.
    editor.Doc=Document();editor.FocusPage(0);editor.history.Clear();editor.mode=0;editor.zoom=1;editor.pan={};
    a=editor.Doc.Add(Kind::Button,24,24).id;b=editor.Doc.Add(Kind::Button,240,100).id;
    frame({-100,-100});frame({-100,-100});
    origin={canvas->DC.CursorStartPos.x+16,canvas->DC.CursorStartPos.y+52};
    ImVec2 p1={origin.x+40,origin.y+40},p2={origin.x+260,origin.y+116};
    frame(p1);frame(p1,1);frame(p1,0);assert(editor.selection==a);
    io.AddKeyEvent(ImGuiMod_Ctrl,true);frame(p2);frame(p2,1);frame(p2,0);
    io.AddKeyEvent(ImGuiMod_Ctrl,false);frame(p2);assert(editor.SelectionIds().size()==2);
    frame(p1);frame(p1,1);frame({p1.x+32,p1.y+16});frame({p1.x+48,p1.y+24});frame({p1.x+48,p1.y+24},0);frame({-100,-100});
    assert(editor.Doc.Find(a)->x==72&&editor.Doc.Find(b)->x==288&&editor.history.undo.size()==1);
    auto shortcut=[&](ImGuiKey key)
    {
        io.AddKeyEvent(ImGuiMod_Ctrl,true);io.AddKeyEvent(key,true);frame({-100,-100});
        io.AddKeyEvent(key,false);io.AddKeyEvent(ImGuiMod_Ctrl,false);frame({-100,-100});
    };
    shortcut(ImGuiKey_Z);assert(editor.Doc.Find(a)->x==24&&editor.Doc.Find(b)->x==240);
    shortcut(ImGuiKey_Y);assert(editor.Doc.Find(a)->x==72&&editor.Doc.Find(b)->x==288);
    ImVec2 corner={origin.x+8,origin.y+8},far={origin.x+470,origin.y+200};
    frame(corner);frame(corner,1);frame(far);frame(far,0);frame({-100,-100});assert(editor.SelectionIds().size()==2);
    shortcut(ImGuiKey_C);shortcut(ImGuiKey_V);assert(editor.Doc.widgets.size()==4&&editor.SelectionIds().size()==2);
    shortcut(ImGuiKey_Z);assert(editor.Doc.widgets.size()==2);
    shortcut(ImGuiKey_Y);assert(editor.Doc.widgets.size()==4);
    editor.zoom=.5f;frame({-100,-100});editor.zoom=2.f;frame({-100,-100});editor.zoom=1.f;frame({-100,-100});
    io.AddMousePosEvent(origin.x+10,origin.y+10);io.AddMouseButtonEvent(2,true);frame({origin.x+10,origin.y+10});
    frame({origin.x+50,origin.y+30});io.AddMouseButtonEvent(2,false);frame({origin.x+50,origin.y+30});
    assert(editor.pan.x>0&&editor.pan.y>0);
    std::cout<<"PASS: actual multi-selection, group drag, marquee, keyboard undo/redo and clipboard, zoom and pan\n";
    // Responsive project: anchored rectangles, dock consumption, flow, grid,
    // small sizes, page-local reflow and metadata migration.
    using namespace NovaDesignedLayout;
    auto anchors=Solve(600,300,400,200,{},{{{20,20,360,34},{7,0,0,0},100,34},{{300,150,80,30},{10,0,0,0},80,30},{{100,50,60,30},{0,0,0,0},60,30}});
    assert(anchors[0].x==20&&anchors[0].width==560&&anchors[1].x==500&&anchors[1].y==250&&anchors[2].x==200&&anchors[2].y==100);
    auto dock=Solve(400,200,400,200,{0,10,5,2},{{{0,0,60,20},{5,1,0,0},60,20},{{0,0,80,30},{5,3,0,0},80,30},{{0,0,80,30},{5,5,0,0},80,30}});
    assert(dock[0].x==10&&dock[0].width==60&&dock[1].x==75&&dock[1].height==30&&dock[2].x==75&&dock[2].y==45&&dock[2].width==315&&dock[2].height==145);
    auto horizontal=Solve(300,100,300,100,{1,10,10,2},{{{0,0,50,30},{5,0,0,0},80,30},{{0,0,20,30},{5,0,1,2},60,30},{{0,0,20,30},{5,0,2,2},30,30}});
    assert(horizontal[0].width==50&&horizontal[1].width==60&&horizontal[2].width==150&&horizontal[2].height==80&&horizontal[2].x==140);
    auto tiny=Solve(3,3,300,100,{1,0,10,2},{{{0,0,50,30},{5,0,0,0},80,30},{{0,0,20,30},{5,0,2,2},60,30}});
    for(auto r:tiny)assert(r.width>=0&&r.height>=0&&r.x+r.width<=3&&r.y+r.height<=3);
    Document responsive;responsive.width=400;responsive.height=240;responsive.responsive=true;responsive.layout={2,12,8,2};
    std::snprintf(responsive.title.data(),128,"Responsive example");
    int field=responsive.Add(Kind::TextBox,12,12).id;
    responsive.Find(field)->height=34;responsive.Find(field)->layout.widthPolicy=2;
    int tab=responsive.Add(Kind::Tabs,12,54).id;responsive.Find(tab)->layout.widthPolicy=2;responsive.Find(tab)->layout.heightPolicy=2;
    int page=responsive.PagesOf(tab)[0]->id;responsive.FindPage(page)->layout={3,8,8,2};
    int left=responsive.Add(Kind::Button,8,8,page).id,right=responsive.Add(Kind::Button,170,8,page).id;
    for(int id:{left,right}){auto* w=responsive.Find(id);w->layout.widthPolicy=2;w->layout.heightPolicy=2;}
    auto small=responsive.Resolve(400,240),large=responsive.Resolve(800,480);
    assert(small.Find(field)->width==376&&large.Find(field)->width==776);
    assert(small.Find(tab)->height==174&&large.Find(tab)->height==414);
    assert(small.Find(left)->width==176&&large.Find(left)->width==376);
    assert(large.Find(left)->height==346&&large.Find(right)->x==392);
    std::stringstream responsiveFile;assert(Save(responsive,responsiveFile));Document responsiveReloaded;assert(Load(responsiveReloaded,responsiveFile)&&Generate(responsive)==Generate(responsiveReloaded));
    WidgetClipboard layoutClipboard;layoutClipboard.Copy(responsive,{tab});Document layoutDest;auto pastedLayout=layoutClipboard.Paste(layoutDest,0);
    assert(pastedLayout.size()==1&&layoutDest.PagesOf(pastedLayout[0])[0]->layout.mode==3);
    std::ofstream responsiveHeader("generated_responsive.hpp");responsiveHeader<<Generate(responsive);responsiveHeader.close();
    std::ofstream responsiveProject("ResponsiveExample.novaui");Save(responsive,responsiveProject);responsiveProject.close();
    editor.Doc=responsive;editor.FocusPage(0);editor.PreviewDoc=responsive;editor.previewStates.clear();editor.mode=1;editor.previewWidth=400;editor.previewHeight=240;
    editor.pan={};frame({-100,-100});frame({-100,-100});
    origin={canvas->DC.CursorStartPos.x+16,canvas->DC.CursorStartPos.y+52};
    ImVec2 handle={origin.x+397,origin.y+237};
    frame(handle);frame(handle,1);frame({handle.x+96,handle.y+48});frame({handle.x+96,handle.y+48},0);frame({-100,-100});
    assert(editor.previewWidth==496&&editor.previewHeight==288&&editor.Doc.width==400&&editor.Doc.height==240);
    assert(editor.previewStates.count(left)&&editor.previewStates.count(right));
    // Fixed-size preview ignores the corner drag and simulated external size changes.
    editor.PreviewDoc.resizable=false;frame({-100,-100});frame({-100,-100});
    assert(editor.previewWidth==400&&editor.previewHeight==240&&!editor.previewResizing);
    origin={canvas->DC.CursorStartPos.x+16,canvas->DC.CursorStartPos.y+52};
    handle={origin.x+397,origin.y+237};
    frame(handle);frame(handle,1);frame({handle.x+96,handle.y+48});frame({handle.x+96,handle.y+48},0);frame({-100,-100});
    assert(editor.previewWidth==400&&editor.previewHeight==240&&!editor.previewResizing);
    std::cout<<"PASS: fixed-size single preview ignores resize drag\n";
    std::cout<<"PASS: anchors, docks, automatic sizes, row/column/grid layout, nested page reflow, v4 save/load and live preview resize\n";
    // Regression: the Open toolbar button must actually display a picker.
    editor.mode=0;editor.FocusPage(0);std::snprintf(editor.path.data(),editor.path.size(),"design.novaui");
    frame({-100,-100});frame({-100,-100});
    frame({150,68});frame({150,68},1);frame({150,68},0);frame({-100,-100});
    auto* picker=ImGui::FindWindowByName("Open NovaUI project");assert(picker&&picker->Active);
    ImGuiWindow* files=nullptr;
    for(auto* window:GImGui->Windows)if(window->ParentWindow==picker&&std::strstr(window->Name,"##projectFiles"))files=window;
    assert(files);
    auto entry=std::find_if(editor.projectEntries.begin(),editor.projectEntries.end(),[](auto& e){return e.name=="ResponsiveExample.novaui";});
    assert(entry!=editor.projectEntries.end());
    int index=int(entry-editor.projectEntries.begin());
    ImVec2 row={files->DC.CursorStartPos.x+30,files->DC.CursorStartPos.y+index*ImGui::GetTextLineHeightWithSpacing()+5};
    frame(row);frame(row,1);frame(row,0);frame(row,1);frame(row,0);frame({-100,-100});
    assert(editor.mode==0&&editor.Doc.responsive&&std::strcmp(editor.Doc.title.data(),"Responsive example")==0);
    assert(std::strstr(editor.path.data(),"ResponsiveExample.novaui")&&!GImGui->OpenPopupStack.Size);
    auto savedDoc=editor.Doc;
    assert(!editor.OpenProject("missing-project.novaui")&&editor.Doc==savedDoc&&!editor.browserError.empty());
    std::ofstream invalidProject("InvalidProject.novaui");invalidProject<<"not a project";invalidProject.close();
    assert(!editor.OpenProject("InvalidProject.novaui")&&editor.Doc==savedDoc&&!editor.browserError.empty());
    std::cout<<"PASS: Open toolbar displays browser, double-click loads project, invalid files preserve current project\n";
    // Event fixture: names and callbacks persist, duplicate names never
    // generate invalid members, shared handler names have one declaration.
    Document signals;signals.width=640;signals.height=420;
    auto bind=[&](int id,const char* name,int slot,const char* handler)
    {
        auto* w=signals.Find(id);std::snprintf(w->stateName.data(),w->stateName.size(),"%s",name);
        std::snprintf(w->handlers[slot].data(),w->handlers[slot].size(),"%s",handler);
    };
    int user=signals.Add(Kind::TextBox,16,16).id;bind(user,"username",1,"OnNameChanged");bind(user,"username",2,"OnSubmitted");
    int loginId=signals.Add(Kind::Button,16,64).id;bind(loginId,"login",0,"OnLoginClicked");
    int remember=signals.Add(Kind::Checkbox,16,110).id;bind(remember,"remember",1,"OnRememberChanged");
    int disabled=signals.Add(Kind::Button,300,64).id;signals.Find(disabled)->enabled=false;bind(disabled,"disabledButton",0,"OnDisabled");
    int nav=signals.Add(Kind::Tabs,16,162).id;signals.Find(nav)->height=240;signals.Find(nav)->y=162;signals.ClampTree();bind(nav,"tabs",3,"OnTabChanged");
    auto signalPages=signals.PagesOf(nav);
    int firstPage=signalPages[0]->id,secondPage=signalPages[1]->id;
    int firstButton=signals.Add(Kind::Button,16,16,firstPage).id;bind(firstButton,"firstButton",0,"OnPageButton");
    int secondButton=signals.Add(Kind::Button,16,16,secondPage).id;bind(secondButton,"secondButton",0,"OnPageButton");
    assert(signals.ValidStateName(*signals.Find(user))&&signals.MemberName(*signals.Find(user))=="username");
    Document invalidNames=signals;std::snprintf(invalidNames.Find(loginId)->stateName.data(),64,"username");
    assert(!invalidNames.ValidStateName(*invalidNames.Find(user))&&!invalidNames.ValidStateName(*invalidNames.Find(loginId)));
    assert(invalidNames.MemberName(*invalidNames.Find(loginId))=="widget_2");
    std::snprintf(invalidNames.Find(loginId)->handlers[0].data(),64,"bad();");
    assert(HandlerName(*invalidNames.Find(loginId),0).empty()&&Generate(invalidNames).find("bad();")==std::string::npos);
    assert(!ValidIdentifier("class")&&!ValidIdentifier("2bad")&&!ValidIdentifier("__bad")&&ValidIdentifier("OnLoginClicked"));
    auto duplicates=signals;int duplicateSignal=duplicates.Duplicate(loginId);
    assert(duplicates.MemberName(*duplicates.Find(duplicateSignal))=="login_2"&&HandlerName(*duplicates.Find(duplicateSignal),0)=="OnLoginClicked");
    std::stringstream signalSave;assert(Save(signals,signalSave));Document signalReloaded;
    assert(Load(signalReloaded,signalSave)&&Generate(signalReloaded)==Generate(signals));
    std::stringstream oldLayout;assert(Save(signals,oldLayout));std::vector<std::string> lines;
    while(std::getline(oldLayout,line))lines.push_back(line);
    lines.resize(lines.size()-signals.widgets.size()-2);lines[0]="NOVA-DESIGN 4";
    std::stringstream oldLayoutFile;for(auto& part:lines)oldLayoutFile<<part<<'\n';
    Document oldLayoutLoaded;assert(Load(oldLayoutLoaded,oldLayoutFile)&&oldLayoutLoaded.MemberName(*oldLayoutLoaded.Find(user))=="widget_1");
    auto code=Generate(signals);auto decl="std::function<void()> OnPageButton;";
    auto at=code.find(decl);assert(at!=std::string::npos&&code.find(decl,at+1)==std::string::npos);
    std::ofstream eventHeader("generated_events.hpp");eventHeader<<code;eventHeader.close();
    std::ofstream eventProject("EventsExample.novaui");Save(signals,eventProject);eventProject.close();
    // Preview fires the real events and records names, never the entered text.
    editor.Doc=signals;editor.PreviewDoc=signals;editor.previewStates.clear();editor.previewEvents.clear();editor.mode=1;editor.previewWidth=640;editor.previewHeight=420;
    frame({-100,-100});frame({-100,-100});
    origin={canvas->DC.CursorStartPos.x+16,canvas->DC.CursorStartPos.y+52};
    ImVec2 userPoint={origin.x+32,origin.y+31};
    frame(userPoint);frame(userPoint,1);frame(userPoint,0);io.AddInputCharactersUTF8("SecretValue");frame(userPoint);
    io.AddKeyEvent(ImGuiKey_Enter,true);frame(userPoint);io.AddKeyEvent(ImGuiKey_Enter,false);frame(userPoint);
    ImVec2 loginPoint={origin.x+50,origin.y+80};
    frame(loginPoint);frame(loginPoint,1);frame(loginPoint,0);frame({-100,-100});
    auto logged=[&](const char* name){return std::any_of(editor.previewEvents.begin(),editor.previewEvents.end(),[&](const std::string& msg){return msg.find(name)!=std::string::npos;});};
    assert(logged("OnNameChanged")&&logged("OnSubmitted")&&logged("OnLoginClicked")&&!logged("SecretValue"));
    std::cout<<"PASS: named members, unique/invalid names, v5 round trip, v4 migration and preview click/change/submit log\n";
    Document chrome;chrome.width=400;chrome.height=180;chrome.theme=0;chrome.resizable=false;
    std::snprintf(chrome.title.data(),chrome.title.size(),"Window Controls");
    chrome.chrome.enabled=true;chrome.chrome.centerTitle=true;chrome.chrome.showIcon=true;
    chrome.chrome.icon=9;chrome.chrome.showMaximize=false;chrome.chrome.height=48;
    chrome.chrome.buttonSize=16;chrome.chrome.buttonSpacing=10;
    auto config=WindowTitleConfig(chrome);
    assert(config.CenterTitle&&config.ShowIcon&&config.ShowClose&&config.ShowMinimize&&!config.ShowMaximize&&config.Height==48);
    std::stringstream chromeSave;assert(Save(chrome,chromeSave));Document chromeReloaded;assert(Load(chromeReloaded,chromeSave)&&chrome.chrome==chromeReloaded.chrome&&!chromeReloaded.resizable&&Generate(chrome)==Generate(chromeReloaded));
    std::stringstream v6;assert(Save(chrome,v6));std::vector<std::string> v6lines;
    while(std::getline(v6,line))v6lines.push_back(line);
    v6lines.pop_back();v6lines[0]="NOVA-DESIGN 6";
    std::stringstream v6file;for(const auto& part:v6lines)v6file<<part<<'\n';
    Document migrated6;assert(Load(migrated6,v6file)&&migrated6.resizable&&migrated6.chrome.enabled);
    std::stringstream oldMulti;oldMulti<<"NOVA-PROJECT 1\n1 2 1\n1 1 \"\"\n";for(const auto& part:v6lines)oldMulti<<part<<'\n';
    Project migratedMulti;assert(LoadProject(migratedMulti,oldMulti)&&migratedMulti.windows.front().document.resizable);
    std::stringstream v5;assert(Save(signals,v5));lines.clear();while(std::getline(v5,line))lines.push_back(line);lines.pop_back();lines.pop_back();lines[0]="NOVA-DESIGN 5";
    std::stringstream oldEvents;for(auto& part:lines)oldEvents<<part<<'\n';Document migrated5;assert(Load(migrated5,oldEvents)&&!migrated5.chrome.enabled&&migrated5.MemberName(*migrated5.Find(user))=="username");
    std::ofstream chromeHeader("generated_chrome.hpp");chromeHeader<<Generate(chrome);chromeHeader.close();
    Project standalone;standalone.windows.front().document=chrome;
    std::ofstream generatedMain("generated_main.cpp");generatedMain<<GenerateMain(standalone,"generated_chrome.hpp");generatedMain.close();
    assert(GenerateMain(standalone,"generated_chrome.hpp").find("auto options = MakeDesignedAppOptions()")!=std::string::npos);

    std::ofstream chromeProject("WindowChromeExample.novaui");Save(chrome,chromeProject);chromeProject.close();
    editor.Doc=chrome;editor.PreviewDoc=chrome;editor.mode=1;editor.previewWidth=400;editor.previewHeight=180;editor.previewEvents.clear();
    frame({-100,-100});frame({-100,-100});
    ImVec2 closePoint={canvas->DC.CursorStartPos.x+16+400-12-13,canvas->DC.CursorStartPos.y+16+24};
    frame(closePoint);frame(closePoint,1);frame(closePoint,0);frame({-100,-100});
    assert(logged("Window / Close")&&editor.mode==1);
    editor.mode=0;editor.FocusPage(0);editor.zoom=.75f;frame({-100,-100});editor.zoom=1.f;frame({-100,-100});
    std::cout<<"PASS: custom window title bar, v7 round trip, v5/v6 and older project migration, Preview close action and Design zoom\n";
    // Multi-window transactions, per-window history and v6 migration.
    editor.ResetProject(Project{});
    editor.Doc=chrome;editor.Doc.resizable=true;editor.Doc.widgets.clear();
    std::snprintf(editor.Doc.title.data(),128,"Login");
    auto& loginButton=editor.Doc.Add(Kind::Button,20,20);
    std::snprintf(loginButton.text.data(),128,"Open settings");
    std::snprintf(loginButton.stateName.data(),64,"openSettings");
    std::snprintf(loginButton.handlers[0].data(),64,"OnOpenSettings");
    int firstWidget=loginButton.id;
    auto& loginInput=editor.Doc.Add(Kind::TextBox,20,65);
    loginInput.showLabel=false;std::snprintf(loginInput.stateName.data(),64,"name");
    int inputId=loginInput.id;
    std::snprintf(editor.project.Find(1)->codeName.data(),64,"login");
    auto beforeWindowEdit=editor.Doc;editor.Doc.width=420;editor.history.Observe(beforeWindowEdit,editor.Doc,false);
    int settingsId=editor.AddWindow();assert(settingsId==2&&editor.Doc.widgets.empty()&&editor.project.windows.size()==2);
    editor.Doc.width=340;editor.Doc.height=180;editor.Doc.theme=5;editor.Doc.resizable=false;
    std::snprintf(editor.Doc.title.data(),128,"Settings");
    auto& settingsBox=editor.Doc.Add(Kind::Checkbox,20,20);
    std::snprintf(settingsBox.stateName.data(),64,"remember");int checkId=settingsBox.id;
    std::snprintf(editor.project.Find(settingsId)->codeName.data(),64,"settings");
    editor.project.Find(settingsId)->initiallyOpen=false;
    assert(editor.SwitchWindow(1)&&editor.Doc.width==420&&editor.Doc.Find(firstWidget));
    editor.HistoryStep(false);assert(editor.Doc.width==400);
    editor.HistoryStep(true);assert(editor.Doc.width==420);
    assert(editor.SwitchWindow(settingsId)&&editor.Doc.width==340&&editor.Doc.Find(checkId));
    int copyId=editor.AddWindow(true);assert(copyId==3&&editor.Doc.widgets.size()==1&&editor.Doc.Find(checkId));
    editor.Doc.Find(checkId)->checked=true;assert(editor.SwitchWindow(settingsId)&&!editor.Doc.Find(checkId)->checked);
    assert(editor.DeleteWindow(copyId)&&editor.project.windows.size()==2);
    auto snapshot=editor.ProjectSnapshot();assert(snapshot.Validate()&&snapshot.nextId==4);
    std::stringstream projectFile;assert(SaveProject(snapshot,projectFile));Project projectRestored;
    assert(LoadProject(projectRestored,projectFile)&&projectRestored.activeId==settingsId&&projectRestored.windows.size()==2&&projectRestored.nextId==4);
    assert(GenerateProject(snapshot)==GenerateProject(projectRestored));
    std::stringstream oldProject;assert(Save(chrome,oldProject));Project legacyProject;
    assert(LoadProject(legacyProject,oldProject)&&legacyProject.windows.size()==1&&legacyProject.windows.front().document.chrome.enabled);
    auto malformedMulti=snapshot;malformedMulti.windows.back().id=1;assert(!malformedMulti.Validate());
    std::stringstream invalidMultiProject("NOVA-PROJECT 1\n1 2 0\n");assert(!LoadProject(projectRestored,invalidMultiProject)&&projectRestored.windows.size()==2);
    auto invalidWindowName=snapshot;std::snprintf(invalidWindowName.windows[1].codeName.data(),64,"login");
    assert(invalidWindowName.MemberName(invalidWindowName.windows[0])=="window_1"&&invalidWindowName.MemberName(invalidWindowName.windows[1])=="window_2");
    std::ofstream multiHeader("generated_project.hpp");multiHeader<<GenerateProject(snapshot);multiHeader.close();
    std::ofstream multiMain("generated_project_main.cpp");multiMain<<GenerateMain(snapshot,"generated_project.hpp");multiMain.close();
    assert(GenerateMain(snapshot,"generated_project.hpp").find("NovaDesignedProject::MakeDesignedAppOptions()")!=std::string::npos);
    // App export creates both files with a relative include path, and never 
    // replaces an existing hand-written main unless explicitly requested.
    namespace fs=std::filesystem;
    const auto temp=fs::path("export-test-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    fs::create_directories(temp/"headers");
    auto headPath=(temp/"headers"/"Design.hpp").generic_string();
    auto entryPath=(temp/"main.cpp").generic_string();
    std::snprintf(editor.exportPath.data(),editor.exportPath.size(),"%s",headPath.c_str());
    std::snprintf(editor.mainPath.data(),editor.mainPath.size(),"%s",entryPath.c_str());
    {std::ofstream sentinel(entryPath);sentinel<<"// keep my logic";}
    assert(!editor.ExportApplication(false)&&!fs::exists(headPath));
    {std::ifstream sentinel(entryPath);std::string content;std::getline(sentinel,content);assert(content=="// keep my logic");}
    assert(editor.ExportApplication(true)&&fs::exists(headPath));
    {std::ifstream entry(entryPath);std::stringstream content;content<<entry.rdbuf();assert(content.str().find("#include \"headers/Design.hpp\"")!=std::string::npos);}
    std::snprintf(editor.mainPath.data(),editor.mainPath.size(),"%s",headPath.c_str());
    assert(!editor.ExportApplication(true));
    std::snprintf(editor.exportPath.data(),editor.exportPath.size(),"DesignedUI.hpp");
    std::snprintf(editor.mainPath.data(),editor.mainPath.size(),"main.cpp");
    fs::remove_all(temp);
    std::cout<<"PASS: native starter code, relative header include, combined export, main overwrite protection and path collision rejection\n";

    std::ofstream multiFile("MultiWindowExample.novaui");assert(SaveProject(snapshot,multiFile));multiFile.close();
    assert(editor.OpenProject("MultiWindowExample.novaui")&&editor.project.activeId==settingsId&&editor.Doc.width==340);
    assert(editor.SwitchWindow(1));
    editor.StartPreview(false);assert(editor.previewId==1&&editor.previewStates.count(inputId));
    std::snprintf(editor.previewStates.at(inputId).input,128,"Saved in preview");
    assert(editor.SwitchPreview(settingsId)&&editor.previewStates.count(checkId));
    editor.previewStates.at(checkId).checked=true;
    assert(editor.SwitchPreview(1)&&std::strcmp(editor.previewStates.at(inputId).input,"Saved in preview")==0);
    editor.StartPreview(true);assert(editor.mode==3&&!editor.previewWindows.at(settingsId).open);
    editor.previewWindows.at(settingsId).open=true;
    frame({-100,-100});frame({-100,-100});
    auto windowName=[&](const char* title,int id){return std::string(title)+"###NovaPreview_"+std::to_string(id);};
    auto* pw1=ImGui::FindWindowByName(windowName("Login",1).c_str());
    auto* pw2=ImGui::FindWindowByName(windowName("Settings",settingsId).c_str());
    assert(pw1&&pw2&&pw1!=pw2&&pw1->Active&&pw2->Active);
    assert(!(pw1->Flags&ImGuiWindowFlags_NoResize)&&(pw2->Flags&ImGuiWindowFlags_NoResize));
    auto fixedSize=pw2->SizeFull;ImGui::SetWindowSize(pw2,{500,300},ImGuiCond_Always);
    frame({-100,-100});assert(pw2->SizeFull.x==fixedSize.x&&pw2->SizeFull.y==fixedSize.y);
    ImGui::SetWindowPos(pw1,{200,150},ImGuiCond_Always);ImGui::SetWindowPos(pw2,{700,150},ImGuiCond_Always);
    frame({-100,-100});frame({-100,-100});
    ImVec2 checkPoint={pw2->DC.CursorStartPos.x+30,pw2->DC.CursorStartPos.y+33};
    frame(checkPoint);frame(checkPoint,1);frame(checkPoint,0);frame({-100,-100});
    assert(!editor.previewWindows.at(settingsId).states.at(checkId).checked&&logged("Settings / remember"));
    ImVec2 hidePoint={pw1->WorkRect.Max.x-12-13,pw1->Pos.y+24};
    frame(hidePoint);frame(hidePoint,1);frame(hidePoint,0);frame({-100,-100});
    assert(!editor.previewWindows.at(1).open&&editor.previewWindows.at(settingsId).open&&logged("Login / Window / Close"));
    editor.StartPreview(false);assert(editor.mode==1&&std::strcmp(editor.previewStates.at(inputId).input,"Saved in preview")==0);
    assert(editor.SwitchPreview(settingsId)&&!editor.previewStates.at(checkId).checked);
    assert(editor.Doc.Find(firstWidget)&&std::strcmp(editor.Doc.Find(inputId)->input.data(),"Saved in preview")!=0);
    std::cout<<"PASS: project windows, independent undo, duplicate/delete, migration, save/load, per-window preview state, simultaneous interactive preview, independent resize policies and close isolation\n";
    // Editor appearance is a preference, not part of project history or export.
    const auto prefDir=fs::path("preferences-test-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    const auto prefFile=prefDir/"preferences.ini";
    Showcase preferences;
    preferences.LoadEditorPreferences(prefFile);
    assert(preferences.Theme.Visual==Nova::VisualStyle::Slate);
    assert(!preferences.SetEditorTheme(-1)&&!preferences.SetEditorTheme(EditorThemeCount));
    const auto savedProject=GenerateProject(editor.ProjectSnapshot());
    const auto savedMain=editor.MainSource();
    editor.preferencesPath=prefFile;
    editor.Theme.Scale=1.25f;
    for(int preset=0;preset<EditorThemeCount;++preset)
    {
        assert(editor.SetEditorTheme(preset)&&editor.RequestThemeApply);
        assert(int(editor.Theme.Visual)==preset&&editor.Theme.Scale==1.25f&&!editor.Theme.Animations.Enabled);
        assert(WriteEditorTheme(prefFile,preset)&&ReadEditorTheme(prefFile)==preset);
        Showcase reopened;reopened.LoadEditorPreferences(prefFile);
        assert(int(reopened.Theme.Visual)==preset);
        assert(GenerateProject(editor.ProjectSnapshot())==savedProject&&editor.MainSource()==savedMain);
    }
    editor.Theme.Scale=1.f;
    editor.mode=0;
    for(int preset=0;preset<EditorThemeCount;++preset)
    {
        assert(editor.SetEditorTheme(preset));
        Nova::ApplyTheme(editor.Theme);editor.RequestThemeApply=false;
        for(int mode=0;mode<4;++mode)
        {
            editor.mode=mode;frame({-100,-100});
            assert(ImGui::GetDrawData()->TotalVtxCount>100);
            const auto background=ImGui::GetStyleColorVec4(ImGuiCol_WindowBg);
            assert(background.x==editor.Theme.Window.x&&background.y==editor.Theme.Window.y&&background.z==editor.Theme.Window.z);
            assert(GImGui->ColorStack.empty()&&GImGui->StyleVarStack.empty());
        }
    }
    assert(GenerateProject(editor.ProjectSnapshot())==savedProject);
    // Exercise the real selector with mouse events, then reload its saved choice.
    editor.mode=0;assert(editor.SetEditorTheme(int(Nova::VisualStyle::Slate)));
    Nova::ApplyTheme(editor.Theme);editor.RequestThemeApply=false;
    frame({-100,-100});frame({-100,-100});
    ImGuiWindow* rightPanel=nullptr;
    for(auto* window:GImGui->Windows)
        if(window->Active&&std::strstr(window->Name,"##right")&&window->ParentWindow&&std::strcmp(window->ParentWindow->Name,"##NovaHost")==0)
            rightPanel=window;
    assert(rightPanel);
    ImVec2 comboPoint={rightPanel->DC.CursorStartPos.x+40,
        rightPanel->DC.CursorStartPos.y+ImGui::GetTextLineHeightWithSpacing()+ImGui::GetFrameHeight()*.5f};
    frame(comboPoint);frame(comboPoint,1);frame(comboPoint,0);frame({-100,-100});
    assert(GImGui->OpenPopupStack.Size>0);
    auto* themePopup=GImGui->OpenPopupStack.back().Window;
    assert(themePopup&&themePopup->Active);
    ImVec2 classicPoint={themePopup->DC.CursorStartPos.x+35,themePopup->DC.CursorStartPos.y+ImGui::GetTextLineHeight()*.5f};
    frame(classicPoint);frame(classicPoint,1);frame(classicPoint,0);
    assert(editor.Theme.Visual==Nova::VisualStyle::Classic&&editor.RequestThemeApply);
    assert(ReadEditorTheme(prefFile)==int(Nova::VisualStyle::Classic));
    assert(GenerateProject(editor.ProjectSnapshot())==savedProject);
    Nova::ApplyTheme(editor.Theme);editor.RequestThemeApply=false;
    {std::ofstream invalid(prefFile);invalid<<"theme unrecognized";}
    Showcase broken;broken.LoadEditorPreferences(prefFile);
    assert(broken.Theme.Visual==Nova::VisualStyle::Slate&&ReadEditorTheme(prefFile)==-1);
    fs::remove_all(prefDir);
    std::cout<<"PASS: all seven editor themes, separate persistent preferences, preserved DPI and animation settings, four rendered modes, unchanged project and export\n";
    ImGui::DestroyContext();
    std::cout<<"PASS: model, serialization, invalid load, stable ids, code output and all three rendered modes\n";
}
