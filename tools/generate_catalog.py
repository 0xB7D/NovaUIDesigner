"""Generate matching native renderer and C++ exporter from one widget catalog."""
from pathlib import Path
import re, json
root=Path(__file__).resolve().parents[1]/"src"
# enum name, display, category, default width/height, inspector flags, persistent state fields, C++ body
spec=[]
def add(k,n,c,w,h,flags,fields,body):spec.append((k,n,c,w,h,flags.split(),fields.split(),body.strip()))
add("Label","Label","Basic",220,26,"align","",'''
ImGui::PushStyleColor(ImGuiCol_Text, t.Text);
Nova::AlignedText(@label@, static_cast<Nova::Align>(@variant@), Nova::Align::Center, @h@, t);
ImGui::PopStyleColor();
''')
add("Button","Button","Basic",160,34,"accent icon","clicked",'''
Nova::ButtonOptions o; o.Size={@w@,@h@}; o.Accent=@accent@; o.Image=@icon@;
st.clicked=Nova::Button(@idlabel@,o,t);
''')
add("TextBox","Text input","Inputs",240,34,"textmode initial icon label clear readonly","input",'''
Nova::TextBoxOptions o; o.ShowLabel=@showLabel@; o.Placeholder=@label@; o.Width=@w@; o.Height=@showLabel@?std::max(24.f,@h@-(ImGui::GetTextLineHeight()+ImGui::GetStyle().ItemSpacing.y)/t.Scale):@h@; o.Mode=static_cast<Nova::TextMode>(@variant@); o.Image=@icon@; o.ClearButton=@option@; o.ReadOnly=@readOnly@;
o.Flags |= ImGuiInputTextFlags_EnterReturnsTrue; const bool submitted = Nova::TextBox(@idlabel@,st.input,sizeof(st.input),o,t) && (ImGui::IsKeyPressed(ImGuiKey_Enter,false)||ImGui::IsKeyPressed(ImGuiKey_KeypadEnter,false));
''')
add("Checkbox","Checkbox","Inputs",220,32,"checked","checked",'''Nova::Checkbox(@idlabel@,&st.checked,t);''')
add("Slider","Slider","Inputs",240,64,"range value step sliderstyle label showvalue","value",'''
Nova::SliderOptions o; o.Width=@w@; o.Step=@step@; o.Style=static_cast<Nova::SliderStyle>(@variant@); o.ShowLabel=@showLabel@; o.ShowValue=@showValue@;
Nova::SliderFloat(@idlabel@,&st.value,@min@,@max@,o,t);
''')
add("Toggle","Toggle","Inputs",220,32,"checked label icon","checked",'''
Nova::ToggleOptions o; o.ShowLabel=@showLabel@; o.Image=@icon@;
Nova::Toggle(@idlabel@,&st.checked,o,t);
''')
add("IconButton","Icon button","Basic",48,40,"accent icon","clicked",'''
Nova::ButtonOptions o; o.Size={@w@,@h@}; o.Accent=@accent@; o.ImageSize=22;
st.clicked=Nova::IconButton(@idlabel@,@icon@,o,t,@label@);
''')
add("Image","Icon image","Basic",100,100,"icon border","image",'''
Nova::ImageOptions o; o.Size={@w@,@h@}; o.Border=@option@; o.Tooltip=@label@;
Nova::Image(st.image,o,t);
''')
add("ImageButton","Image button","Basic",100,100,"icon accent","clicked image",'''
Nova::ButtonOptions o; o.Size={@w@,@h@}; o.Accent=@accent@;
st.clicked=Nova::ImageButton(@idlabel@,@icon@,o,t,@label@);
''')
add("Progress","Progress bar","Display",240,46,"value showvalue","value",'''
Nova::ProgressOptions o; o.Height=12; o.ShowPercent=@showValue@;
Nova::ProgressBar(@idlabel@,st.value/100.0f,o,t);
''')
add("RangeSlider","Range slider","Inputs",280,75,"range lowhigh","low high",'''Nova::RangeSlider(@idlabel@,&st.low,&st.high,@min@,@max@,t);''')
add("Knob","Knob","Inputs",110,130,"range value","value",'''Nova::Knob(@idlabel@,&st.value,@min@,@max@,std::min(@w@,@h@-24.f),t);''')
add("VerticalSlider","Vertical slider","Inputs",95,170,"range value","value",'''Nova::VerticalSlider(@idlabel@,&st.value,@min@,@max@,std::max(24.f,@h@-50.f),t);''')
add("Segmented","Segmented","Navigation",300,46,"items choice","items index",'''auto labels=DesignedLabels(st.items); Nova::Segmented(@idlabel@,labels.data(),int(labels.size()),&st.index,t);''')
add("RadioGroup","Radio group","Inputs",260,120,"items choice horizontal","items index",'''auto labels=DesignedLabels(st.items); Nova::RadioGroup(@idlabel@,labels.data(),int(labels.size()),&st.index,@option@,t);''')
add("Radio","Radio button","Inputs",180,35,"checked","index",'''Nova::RadioButton(@idlabel@,&st.index,1,true,t);''')
add("Dropdown","Search dropdown","Inputs",260,75,"items choice","items index dropdown",'''auto labels=DesignedLabels(st.items); Nova::SearchDropdown(@idlabel@,labels.data(),int(labels.size()),&st.index,st.dropdown,t);''')
add("MultiSelect","Multi-select","Inputs",260,75,"items","items multiple dropdown",'''auto labels=DesignedLabels(st.items); Nova::MultiSelect(@idlabel@,labels.data(),int(labels.size()),st.multiple,&st.dropdown,t);''')
add("ColorPicker","Color picker","Inputs",300,250,"color alpha","color",'''Nova::ColorPickerOptions o; o.Width=@w@; o.Alpha=@option@; Nova::ColorPicker(@idlabel@,&st.color,o,t);''')
add("StepperFloat","Float stepper","Inputs",240,74,"range step value label","value",'''Nova::StepperOptions o; o.Width=@w@; o.ShowLabel=@showLabel@; Nova::StepperFloat(@idlabel@,&st.value,@min@,@max@,@step@,o,t);''')
add("StepperInt","Integer stepper","Inputs",240,74,"range step value label","integer",'''Nova::StepperOptions o; o.Width=@w@; o.ShowLabel=@showLabel@; Nova::StepperInt(@idlabel@,&st.integer,int(@min@),int(@max@),std::max(1,int(@step@)),o,t);''')
add("Tabs","Tabs","Navigation",330,48,"items choice horizontal","items index",'''std::vector<Nova::TabItem> tabs; for(auto& text:st.items) tabs.push_back({text.c_str()}); Nova::TabOptions o; o.Width=@w@; o.Orientation=@option@ ? Nova::TabOrientation::Horizontal : Nova::TabOrientation::Vertical; Nova::Tabs(@idlabel@,tabs.data(),int(tabs.size()),&st.index,o,t);''')
add("AnimatedTabs","Animated tabs","Navigation",330,48,"items choice","items index",'''std::vector<Nova::TabItem> tabs; for(auto& text:st.items) tabs.push_back({text.c_str()}); Nova::AnimatedTabs(@idlabel@,tabs.data(),int(tabs.size()),&st.index,t);''')
add("Sidebar","Sidebar","Navigation",180,190,"items choice","items index",'''std::vector<Nova::TabItem> tabs; for(auto& text:st.items) tabs.push_back({text.c_str()}); Nova::Sidebar(@idlabel@,tabs.data(),int(tabs.size()),&st.index,@w@,t);''')
add("Badge","Badge","Display",140,34,"color","",'''Nova::Badge(@label@,@color@,t);''')
add("Loading","Loading indicator","Display",100,50,"indicator","",'''Nova::Loading(static_cast<Nova::Indicator>(@variant@),std::min(@w@,@h@),t);''')
add("MiniGraph","Mini graph","Display",260,100,"samples range","samples",'''Nova::MiniGraph(@idlabel@,st.samples.data(),int(st.samples.size()),@min@,@max@,@h@,t);''')
add("Chart","Chart","Display",330,220,"samples chartstyle showvalue","samples",'''Nova::ChartSeries series[]{ {@label@,st.samples.data(),t.Accent} }; Nova::ChartOptions o; o.Kind=static_cast<Nova::ChartKind>(@variant@); o.Height=@h@; o.Legend=@showValue@; Nova::Chart(@idlabel@,series,1,int(st.samples.size()),o,t);''')
add("Breadcrumbs","Breadcrumbs","Navigation",300,42,"items","items index",'''auto labels=DesignedLabels(st.items); st.index=Nova::Breadcrumbs(@idlabel@,labels.data(),int(labels.size()),t);''')
add("Status","Status bar","Display",300,38,"initial status","",'''Nova::StatusBar(@label@,@initial@,static_cast<Nova::StatusTone>(@variant@),t);''')
add("Tags","Tag input","Inputs",300,120,"items","items tags",'''Nova::TagInput(@idlabel@,st.items,st.tags,{},t);''')
add("Date","Date picker","Inputs",280,320,"date","date calendar",'''Nova::DatePicker(@idlabel@,&st.date,st.calendar,t);''')
add("Time","Time picker","Inputs",240,85,"time","time",'''Nova::TimePicker(@idlabel@,&st.time,t);''')
add("Pagination","Pagination","Navigation",280,46,"count choice","index",'''Nova::Pagination(@idlabel@,&st.index,@count@,t);''')
add("Rating","Rating","Inputs",230,70,"count choice clear","index",'''Nova::Rating(@idlabel@,&st.index,@count@,@option@,t);''')
add("Skeleton","Skeleton","Display",220,26,"animate","",'''Nova::SkeletonOptions o; o.Size={@w@,@h@}; o.Animate=@option@; Nova::Skeleton(@idlabel@,o,t);''')
add("Scrollbar","Scrollbar","Inputs",36,170,"horizontal value","value",'''Nova::ScrollbarOptions o; o.Vertical=!@option@; o.Length=o.Vertical?@h@:@w@; o.Thickness=12; Nova::Scrollbar(@idlabel@,&st.value,200,100,o,t);''')
add("TreeLeaf","Tree leaf","Structure",200,40,"checked","checked",'''if(Nova::TreeLeaf(@idlabel@,st.checked,t)) st.checked=!st.checked;''')
add("TreeNode","Tree node","Structure",240,140,"checked initial","checked",'''Nova::TreeOptions o; o.Height=std::max(20.f,@h@-40.f); if(Nova::BeginTreeNode(@idlabel@,&st.checked,o,t)){ ImGui::TextWrapped("%s",@initial@); Nova::EndTreeNode(); }''')
add("Accordion","Accordion","Structure",280,140,"checked initial","index",'''Nova::AccordionOptions o; o.Height=std::max(20.f,@h@-40.f); if(Nova::BeginAccordionItem(@idlabel@,0,&st.index,o,t)){ ImGui::TextWrapped("%s",@initial@); Nova::EndAccordionItem(); }''')
add("Card","Card","Structure",250,120,"initial","",'''if(Nova::BeginCard(@idlabel@,t)) ImGui::TextWrapped("%s",@initial@); Nova::EndCard();''')
add("Collapsible","Collapsible card","Structure",260,145,"checked initial","checked",'''if(Nova::BeginCollapsibleCard(@idlabel@,&st.checked,std::max(20.f,@h@-40.f),t)){ ImGui::TextWrapped("%s",@initial@); Nova::EndCollapsibleCard(); }''')
add("Split","Split panel","Structure",300,150,"initial horizontal value","value",'''Nova::SplitOptions o; o.Size={@w@,@h@}; o.Axis=@option@?Nova::SplitAxis::Horizontal:Nova::SplitAxis::Vertical; o.MinimumFirst=32; o.MinimumSecond=32; float ratio=st.value/100.f; Nova::SplitPanel(@idlabel@,&ratio,[&]{ImGui::TextWrapped("%s",@label@);},[&]{ImGui::TextWrapped("%s",@initial@);},o,t); st.value=ratio*100.f;''')
add("DataTable","Data table","Data",320,190,"items initial","items",'''Nova::DataColumn columns[]={{@label@},{@initial@}}; Nova::DataTableOptions o; o.Height=@h@; o.Sortable=false; if(Nova::BeginDataTable("table",columns,2,o,t)){ for(int i=0;i<int(st.items.size());++i){Nova::DataTableNextRow();if(Nova::DataTableNextColumn()) ImGui::TextUnformatted(st.items[i].c_str()); if(Nova::DataTableNextColumn()) ImGui::Text("%d",i+1);} Nova::EndDataTable(); }''')
add("ListView","List view","Data",320,190,"items choice","items index list",'''Nova::ListViewColumn columns[]={{@label@,0,false}}; auto labels=DesignedLabels(st.items); std::vector<std::string> keys; for(int i=0;i<int(labels.size());++i)keys.push_back(std::to_string(i)); std::vector<Nova::ListViewRow> rows; for(int i=0;i<int(labels.size());++i)rows.push_back({keys[i].c_str(),&labels[i],1}); Nova::ListViewOptions o; o.Height=@h@; auto result=Nova::ListView("list",columns,1,rows.data(),int(rows.size()),st.index>=0&&st.index<int(keys.size())?keys[st.index].c_str():nullptr,st.list,o,t); if(result.Clicked>=0)st.index=result.Clicked;''')
add("Gallery","Image gallery","Data",320,220,"items choice","items index",'''std::vector<Nova::GalleryItem> items; for(auto& name:st.items){Nova::GalleryItem item; item.Label=name.c_str(); item.Paint=[](ImDrawList* dl,ImVec2 a,ImVec2 b,int i){dl->AddRectFilled(a,b,IM_COL32(45+i%3*25,65,95,255),5);Nova::Icons::Picture(dl,{a.x+8,a.y+8},32,IM_COL32_WHITE);}; items.push_back(item);} Nova::GalleryOptions o; o.MinTileWidth=100; o.ImageHeight=70; Nova::ImageGallery(@idlabel@,items.data(),int(items.size()),&st.index,o,t);''')
add("EditableList","Editable list","Data",300,260,"items","items editList",'''Nova::EditableList(@idlabel@,st.items,st.editList,{},t);''')
add("FileDrop","File drop zone","Data",280,110,"initial","files",'''Nova::FileDropOptions o; o.Height=@h@; o.Hint=@initial@; Nova::FileDropZone(@idlabel@,drops,st.files,o,t);''')
add("FloatingAction","Floating action","Basic",60,60,"icon","clicked",'''Nova::FloatingActionOptions o; o.Diameter=std::min(@w@,@h@)-4; o.Margin=2; o.Tooltip=@label@; st.clicked=Nova::FloatingActionButton(@idlabel@,@icon@,o,t);''')
add("Confirm","Confirmation dialog","Dialogs",210,38,"initial accent","confirmation decision clicked",'''Nova::ButtonOptions o; o.Size={@w@,@h@};o.Accent=@accent@; st.clicked=Nova::Button(@idlabel@,o,t); if(st.clicked)st.confirmation.Open(); st.decision=Nova::ConfirmDialog(@idlabel@,@initial@,st.confirmation,t);''')
add("CommandPalette","Command palette","Dialogs",210,38,"items accent","items command index clicked",'''Nova::ButtonOptions o; o.Size={@w@,@h@};o.Accent=@accent@; st.clicked=Nova::Button(@idlabel@,o,t); if(st.clicked)st.command.Open(); std::vector<Nova::CommandItem> commands; for(auto& name:st.items)commands.push_back({name.c_str()}); st.index=Nova::CommandPalette(@idlabel@,commands.data(),int(commands.size()),st.command,t);''')
add("Separator","Separator","Basic",220,12,"","",'''ImGui::Separator();''')
add("TitleBar","Title bar","Structure",360,44,"titlebar icon","action",'''Nova::TitleBarConfig o; o.Title=@label@; o.Height=@h@; o.CenterTitle=@option@; o.ShowSymbols=@showLabel@; o.ShowIcon=@checked@; o.ShowMaximize=@showValue@; o.ShowMinimize=@accent@; o.ShowClose=!@readOnly@; o.ApplicationIcon=@icon@; st.action=Nova::TitleBar("title",o,t).Action;''')
add("Columns","Columns","Structure",320,120,"items count","items",'''Nova::LayoutOptions o; o.MinColumnWidth=std::max(24.f,@w@/float(@count@)-12.f); if(Nova::BeginColumns(@idlabel@,@count@,o,t)){ for(int i=0;i<@count@;++i){ if(i)Nova::NextColumn(); if(i<int(st.items.size()))ImGui::TextWrapped("%s",st.items[i].c_str()); } Nova::EndColumns(); }''')
add("ContextMenu","Context menu","Dialogs",210,38,"items accent","items index clicked",'''Nova::ButtonOptions o; o.Size={@w@,@h@}; o.Accent=@accent@; st.clicked=Nova::Button(@idlabel@,o,t); st.index=-1; if(Nova::BeginContextMenu("menu",t)){ for(int i=0;i<int(st.items.size());++i){ImGui::PushID(i);if(ImGui::MenuItem(st.items[i].c_str()))st.index=i;ImGui::PopID();} Nova::EndContextMenu(); }''')
# Click=1, Change=2, Submit=4, TabChanged=8.
events={}
def event(k,bit,pre,condition):
    events.setdefault(k,[]).append((bit,pre,condition))
for k in ["Button","IconButton","ImageButton","FloatingAction","Confirm","CommandPalette","ContextMenu"]:
    event(k,1,"","st.clicked")
event("TitleBar",1,"","st.action != Nova::WindowAction::None")
for k,field in {
    "Checkbox":"checked","Toggle":"checked","TreeLeaf":"checked","TreeNode":"checked","Collapsible":"checked",
    "Slider":"value","Knob":"value","VerticalSlider":"value","StepperFloat":"value","Scrollbar":"value","Split":"value",
    "StepperInt":"integer","RadioGroup":"index","Radio":"index","Dropdown":"index","Pagination":"index","Rating":"index",
    "Accordion":"index","ListView":"index","Gallery":"index","Tags":"items","EditableList":"items","FileDrop":"files"
}.items():
    event(k,2,f"const auto before = st.{field};",f"before != st.{field}")
for k in ["Tabs","AnimatedTabs","Sidebar","Segmented"]:
    event(k,8,"const int before = st.index;","before != st.index")
event("TextBox",2,"const std::string before = st.input;","before != st.input")
event("TextBox",4,"","submitted")
event("RangeSlider",2,"const float beforeLow=st.low,beforeHigh=st.high;","beforeLow!=st.low || beforeHigh!=st.high")
event("MultiSelect",2,"bool before[16]; std::copy_n(st.multiple,16,before);","!std::equal(before,before+16,st.multiple)")
event("ColorPicker",2,"const auto before=st.color;","before.x!=st.color.x || before.y!=st.color.y || before.z!=st.color.z || before.w!=st.color.w")
event("Date",2,"const auto before=st.date;","before.Year!=st.date.Year || before.Month!=st.date.Month || before.Day!=st.date.Day")
event("Time",2,"const auto before=st.time;","before.Hour!=st.time.Hour || before.Minute!=st.time.Minute")
event("Confirm",2,"const auto before=st.decision;","before!=st.decision && st.decision!=Nova::Decision::Pending")
for k in ["Breadcrumbs","CommandPalette","ContextMenu"]:
    event(k,2,"","st.index>=0")
def instrument(k,body):
    e=events.get(k,[])
    return "\n".join([p for _,p,_ in e if p]+[body]+[f"if ({c}) eventMask |= {bit}u;" for bit,_,c in e])
# stable indices for migration. Catalog metadata used by editor.
allflags=sorted({f for *_,flags,fields,body in spec for f in flags})
header=['#pragma once','namespace Designer {','enum class Kind { '+', '.join(a[0] for a in spec)+', Count };','enum Property : unsigned long long {']
header += [f'    P_{f}=1ull<<{i},' for i,f in enumerate(allflags)]
header += ['};','struct WidgetInfo { const char* name; const char* category; int width,height; unsigned long long properties; };','inline constexpr WidgetInfo Catalog[] = {']
for k,n,c,w,h,flags,fields,body in spec:header.append(f'    {{"{n}","{c}",{w},{h},'+('|'.join('P_'+f for f in flags) or '0')+'},')
header += ['};','inline constexpr unsigned EventCapabilities(Kind k) { constexpr unsigned flags[] = {'+','.join(str(sum(bit for bit,_,_ in events.get(row[0],[])))+'u' for row in spec)+'}; return flags[int(k)]; }','inline const WidgetInfo& Info(Kind k){return Catalog[int(k)];}','inline bool Has(Kind k,Property p){return (Info(k).properties&p)!=0;}','}']
(root/'catalog.hpp').write_text('\n'.join(header)+'\n')
# runtime state definitions: type and initializer for generated state (initialized from model)
states={
'action':('Nova::WindowAction','"Nova::WindowAction::None"'), 'image':('Nova::Icon','IconLiteral(w.icon)'), 'clicked':('bool','"false"'), 'checked':('bool','B(w.checked)'),'value':('float','F(w.value)'),
'low':('float','F(w.low)'),'high':('float','F(w.high)'),'index':('int','I((w.kind==Kind::Radio||w.kind==Kind::Accordion)?(w.checked?(w.kind==Kind::Radio?1:0):-1):w.choice)'),
'integer':('int','I(int(w.value))'),'input':('char[128]','Literal(w.input.data())'),'items':('std::vector<std::string>','ItemsLiteral(w.items.data())'),
'multiple':('bool[16]','"{}"'),'dropdown':('Nova::DropdownState','"{}"'),'color':('ImVec4','ColorLiteral(w.color)'),
'samples':('std::vector<float>','SamplesLiteral(w.items.data())'),'tags':('Nova::TagInputState','"{}"'),
'date':('Nova::CivilDate','"{" + I(w.year) + "," + I(w.month) + "," + I(w.day) + "}"'),
'calendar':('Nova::DatePickerState','"{}"'),'time':('Nova::CivilTime','"{" + I(w.hour) + "," + I(w.minute) + "}"'),
'list':('Nova::ListViewState','"{}"'),'editList':('Nova::EditableListState','"{}"'),'files':('std::vector<std::string>','"{}"'),
'confirmation':('Nova::Confirmation','"{}"'),'decision':('Nova::Decision','"Nova::Decision::Pending"'),'command':('Nova::CommandPaletteState','"{}"')}
runtime=['#pragma once','#include "model.hpp"','#include <nova/nova.hpp>','#include <nova/icons.hpp>','#include <algorithm>','namespace Designer {','struct LiveState {','    unsigned eventMask=0;']
for name,(typ,expr) in states.items():
 suffix=''
 if '[' in typ:typ,suffix=typ.split('[',1);suffix='['+suffix
 init=' = Nova::Decision::Pending' if name=='decision' else '{}'
 runtime.append(f'    {typ} {name}{suffix}{init};')
runtime+=['};','LiveState InitialState(const Widget& w);','Nova::Theme DesignTheme(const Document& doc,float scale);','Nova::TitleBarConfig WindowTitleConfig(const Document& doc);','void DrawWidget(const Widget& w,LiveState& st, ImVec2 origin,const Nova::Theme& theme,Nova::FileDropQueue& drops,bool design,float fontScale=1.f);','void DrawPageWidget(const Widget& w,LiveState& st, ImVec2 origin,const Nova::Theme& theme,Nova::FileDropQueue& drops,bool design,const std::vector<const Page*>& pages,const std::function<void(int,ImVec2,const Nova::Theme&)>& drawPage,float fontScale=1.f);','std::string StateCode(const Widget& w);','std::string WidgetCode(const Widget& w,const std::string& member);','std::string ThemeCode(const Document& doc);','}']
(root/'widgets_designer.hpp').write_text('\n'.join(runtime)+'\n')
tokens={
'label':('w.text.data()','Literal(w.text.data())'),'idlabel':('idLabel.c_str()','Literal(WidgetLabel(w).c_str())'),'initial':('w.input.data()','Literal(w.input.data())'),
'w':('float(w.width)','geometry.empty()?F(float(w.width)):("float("+geometry+".width)")'),'h':('float(w.height)','geometry.empty()?F(float(w.height)):("float("+geometry+".height)")'),
'variant':('w.variant','I(w.variant)'),'accent':('w.accent','B(w.accent)'),'checked':('w.checked','B(w.checked)'),'showLabel':('w.showLabel','B(w.showLabel)'),
'showValue':('w.showValue','B(w.showValue)'),'option':('w.option','B(w.option)'),'readOnly':('w.readOnly','B(w.readOnly)'),
'min':('w.minimum','F(w.minimum)'),'max':('w.maximum','F(w.maximum)'),'step':('w.step','F(w.step)'),
'icon':('IconFor(w.icon)','IconLiteral(w.icon)'),'color':('AsColor(w.color)','ColorLiteral(w.color)'),'count':('w.count','I(w.count)')}
def native(body):return re.sub(r'@(\w+)@',lambda m:tokens[m[1]][0],body)
def export(body):
 parts=re.split(r'@(\w+)@',body)
 return ' + '.join([json.dumps(p) if i%2==0 else '('+tokens[p][1]+')' for i,p in enumerate(parts)])
lines=['// Generated from tools/generate_catalog.py; do not edit switches by hand.','unsigned DrawCatalog(const Widget& w,LiveState& st,const Nova::Theme& t,Nova::FileDropQueue& drops) {','unsigned eventMask=0;','const std::string idLabel=WidgetLabel(w);','switch(w.kind) {']
for k,n,c,w,h,flags,fields,body in spec:lines += ['case Kind::'+k+': {',native(instrument(k,body)),'break; }']
lines+=['default: break;','} return eventMask; }','std::string BodyCode(const Widget& w,const std::string& geometry={}) {','switch(w.kind) {']
for k,n,c,w,h,flags,fields,body in spec:lines += ['case Kind::'+k+': return '+export(instrument(k,body))+';']
lines+=['default:return "";','}}','std::string StateCode(const Widget& w) {','std::string r;','switch(w.kind) {']
for k,n,c,w,h,flags,fields,body in spec:
 lines+=['case Kind::'+k+':']
 for f in fields:
  typ,expr=states[f];suffix=''
  if '[' in typ:typ,suffix=typ.split('[',1);suffix='['+suffix
  lines+=['    r += std::string('+json.dumps(typ+' '+f+suffix+' = ')+') + '+expr+' + ";\\n";']
 lines+=['    break;']
lines+=['default:break;','} return r;','}']
(root/'catalog_generated.inc').write_text('\n'.join(lines)+'\n')
