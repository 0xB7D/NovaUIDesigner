// Generated from tools/generate_catalog.py; do not edit switches by hand.
unsigned DrawCatalog(const Widget& w,LiveState& st,const Nova::Theme& t,Nova::FileDropQueue& drops) {
unsigned eventMask=0;
const std::string idLabel=WidgetLabel(w);
switch(w.kind) {
case Kind::Label: {
ImGui::PushStyleColor(ImGuiCol_Text, t.Text);
Nova::AlignedText(w.text.data(), static_cast<Nova::Align>(w.variant), Nova::Align::Center, float(w.height), t);
ImGui::PopStyleColor();
break; }
case Kind::Button: {
Nova::ButtonOptions o; o.Size={float(w.width),float(w.height)}; o.Accent=w.accent; o.Image=IconFor(w.icon);
st.clicked=Nova::Button(idLabel.c_str(),o,t);
if (st.clicked) eventMask |= 1u;
break; }
case Kind::TextBox: {
const std::string before = st.input;
Nova::TextBoxOptions o; o.ShowLabel=w.showLabel; o.Placeholder=w.text.data(); o.Width=float(w.width); o.Height=w.showLabel?std::max(24.f,float(w.height)-(ImGui::GetTextLineHeight()+ImGui::GetStyle().ItemSpacing.y)/t.Scale):float(w.height); o.Mode=static_cast<Nova::TextMode>(w.variant); o.Image=IconFor(w.icon); o.ClearButton=w.option; o.ReadOnly=w.readOnly;
o.Flags |= ImGuiInputTextFlags_EnterReturnsTrue; const bool submitted = Nova::TextBox(idLabel.c_str(),st.input,sizeof(st.input),o,t) && (ImGui::IsKeyPressed(ImGuiKey_Enter,false)||ImGui::IsKeyPressed(ImGuiKey_KeypadEnter,false));
if (before != st.input) eventMask |= 2u;
if (submitted) eventMask |= 4u;
break; }
case Kind::Checkbox: {
const auto before = st.checked;
Nova::Checkbox(idLabel.c_str(),&st.checked,t);
if (before != st.checked) eventMask |= 2u;
break; }
case Kind::Slider: {
const auto before = st.value;
Nova::SliderOptions o; o.Width=float(w.width); o.Step=w.step; o.Style=static_cast<Nova::SliderStyle>(w.variant); o.ShowLabel=w.showLabel; o.ShowValue=w.showValue;
Nova::SliderFloat(idLabel.c_str(),&st.value,w.minimum,w.maximum,o,t);
if (before != st.value) eventMask |= 2u;
break; }
case Kind::Toggle: {
const auto before = st.checked;
Nova::ToggleOptions o; o.ShowLabel=w.showLabel; o.Image=IconFor(w.icon);
Nova::Toggle(idLabel.c_str(),&st.checked,o,t);
if (before != st.checked) eventMask |= 2u;
break; }
case Kind::IconButton: {
Nova::ButtonOptions o; o.Size={float(w.width),float(w.height)}; o.Accent=w.accent; o.ImageSize=22;
st.clicked=Nova::IconButton(idLabel.c_str(),IconFor(w.icon),o,t,w.text.data());
if (st.clicked) eventMask |= 1u;
break; }
case Kind::Image: {
Nova::ImageOptions o; o.Size={float(w.width),float(w.height)}; o.Border=w.option; o.Tooltip=w.text.data();
Nova::Image(st.image,o,t);
break; }
case Kind::ImageButton: {
Nova::ButtonOptions o; o.Size={float(w.width),float(w.height)}; o.Accent=w.accent;
st.clicked=Nova::ImageButton(idLabel.c_str(),IconFor(w.icon),o,t,w.text.data());
if (st.clicked) eventMask |= 1u;
break; }
case Kind::Progress: {
Nova::ProgressOptions o; o.Height=12; o.ShowPercent=w.showValue;
Nova::ProgressBar(idLabel.c_str(),st.value/100.0f,o,t);
break; }
case Kind::RangeSlider: {
const float beforeLow=st.low,beforeHigh=st.high;
Nova::RangeSlider(idLabel.c_str(),&st.low,&st.high,w.minimum,w.maximum,t);
if (beforeLow!=st.low || beforeHigh!=st.high) eventMask |= 2u;
break; }
case Kind::Knob: {
const auto before = st.value;
Nova::Knob(idLabel.c_str(),&st.value,w.minimum,w.maximum,std::min(float(w.width),float(w.height)-24.f),t);
if (before != st.value) eventMask |= 2u;
break; }
case Kind::VerticalSlider: {
const auto before = st.value;
Nova::VerticalSlider(idLabel.c_str(),&st.value,w.minimum,w.maximum,std::max(24.f,float(w.height)-50.f),t);
if (before != st.value) eventMask |= 2u;
break; }
case Kind::Segmented: {
const int before = st.index;
auto labels=DesignedLabels(st.items); Nova::Segmented(idLabel.c_str(),labels.data(),int(labels.size()),&st.index,t);
if (before != st.index) eventMask |= 8u;
break; }
case Kind::RadioGroup: {
const auto before = st.index;
auto labels=DesignedLabels(st.items); Nova::RadioGroup(idLabel.c_str(),labels.data(),int(labels.size()),&st.index,w.option,t);
if (before != st.index) eventMask |= 2u;
break; }
case Kind::Radio: {
const auto before = st.index;
Nova::RadioButton(idLabel.c_str(),&st.index,1,true,t);
if (before != st.index) eventMask |= 2u;
break; }
case Kind::Dropdown: {
const auto before = st.index;
auto labels=DesignedLabels(st.items); Nova::SearchDropdown(idLabel.c_str(),labels.data(),int(labels.size()),&st.index,st.dropdown,t);
if (before != st.index) eventMask |= 2u;
break; }
case Kind::MultiSelect: {
bool before[16]; std::copy_n(st.multiple,16,before);
auto labels=DesignedLabels(st.items); Nova::MultiSelect(idLabel.c_str(),labels.data(),int(labels.size()),st.multiple,&st.dropdown,t);
if (!std::equal(before,before+16,st.multiple)) eventMask |= 2u;
break; }
case Kind::ColorPicker: {
const auto before=st.color;
Nova::ColorPickerOptions o; o.Width=float(w.width); o.Alpha=w.option; Nova::ColorPicker(idLabel.c_str(),&st.color,o,t);
if (before.x!=st.color.x || before.y!=st.color.y || before.z!=st.color.z || before.w!=st.color.w) eventMask |= 2u;
break; }
case Kind::StepperFloat: {
const auto before = st.value;
Nova::StepperOptions o; o.Width=float(w.width); o.ShowLabel=w.showLabel; Nova::StepperFloat(idLabel.c_str(),&st.value,w.minimum,w.maximum,w.step,o,t);
if (before != st.value) eventMask |= 2u;
break; }
case Kind::StepperInt: {
const auto before = st.integer;
Nova::StepperOptions o; o.Width=float(w.width); o.ShowLabel=w.showLabel; Nova::StepperInt(idLabel.c_str(),&st.integer,int(w.minimum),int(w.maximum),std::max(1,int(w.step)),o,t);
if (before != st.integer) eventMask |= 2u;
break; }
case Kind::Tabs: {
const int before = st.index;
std::vector<Nova::TabItem> tabs; for(auto& text:st.items) tabs.push_back({text.c_str()}); Nova::TabOptions o; o.Width=float(w.width); o.Orientation=w.option ? Nova::TabOrientation::Horizontal : Nova::TabOrientation::Vertical; Nova::Tabs(idLabel.c_str(),tabs.data(),int(tabs.size()),&st.index,o,t);
if (before != st.index) eventMask |= 8u;
break; }
case Kind::AnimatedTabs: {
const int before = st.index;
std::vector<Nova::TabItem> tabs; for(auto& text:st.items) tabs.push_back({text.c_str()}); Nova::AnimatedTabs(idLabel.c_str(),tabs.data(),int(tabs.size()),&st.index,t);
if (before != st.index) eventMask |= 8u;
break; }
case Kind::Sidebar: {
const int before = st.index;
std::vector<Nova::TabItem> tabs; for(auto& text:st.items) tabs.push_back({text.c_str()}); Nova::Sidebar(idLabel.c_str(),tabs.data(),int(tabs.size()),&st.index,float(w.width),t);
if (before != st.index) eventMask |= 8u;
break; }
case Kind::Badge: {
Nova::Badge(w.text.data(),AsColor(w.color),t);
break; }
case Kind::Loading: {
Nova::Loading(static_cast<Nova::Indicator>(w.variant),std::min(float(w.width),float(w.height)),t);
break; }
case Kind::MiniGraph: {
Nova::MiniGraph(idLabel.c_str(),st.samples.data(),int(st.samples.size()),w.minimum,w.maximum,float(w.height),t);
break; }
case Kind::Chart: {
Nova::ChartSeries series[]{ {w.text.data(),st.samples.data(),t.Accent} }; Nova::ChartOptions o; o.Kind=static_cast<Nova::ChartKind>(w.variant); o.Height=float(w.height); o.Legend=w.showValue; Nova::Chart(idLabel.c_str(),series,1,int(st.samples.size()),o,t);
break; }
case Kind::Breadcrumbs: {
auto labels=DesignedLabels(st.items); st.index=Nova::Breadcrumbs(idLabel.c_str(),labels.data(),int(labels.size()),t);
if (st.index>=0) eventMask |= 2u;
break; }
case Kind::Status: {
Nova::StatusBar(w.text.data(),w.input.data(),static_cast<Nova::StatusTone>(w.variant),t);
break; }
case Kind::Tags: {
const auto before = st.items;
Nova::TagInput(idLabel.c_str(),st.items,st.tags,{},t);
if (before != st.items) eventMask |= 2u;
break; }
case Kind::Date: {
const auto before=st.date;
Nova::DatePicker(idLabel.c_str(),&st.date,st.calendar,t);
if (before.Year!=st.date.Year || before.Month!=st.date.Month || before.Day!=st.date.Day) eventMask |= 2u;
break; }
case Kind::Time: {
const auto before=st.time;
Nova::TimePicker(idLabel.c_str(),&st.time,t);
if (before.Hour!=st.time.Hour || before.Minute!=st.time.Minute) eventMask |= 2u;
break; }
case Kind::Pagination: {
const auto before = st.index;
Nova::Pagination(idLabel.c_str(),&st.index,w.count,t);
if (before != st.index) eventMask |= 2u;
break; }
case Kind::Rating: {
const auto before = st.index;
Nova::Rating(idLabel.c_str(),&st.index,w.count,w.option,t);
if (before != st.index) eventMask |= 2u;
break; }
case Kind::Skeleton: {
Nova::SkeletonOptions o; o.Size={float(w.width),float(w.height)}; o.Animate=w.option; Nova::Skeleton(idLabel.c_str(),o,t);
break; }
case Kind::Scrollbar: {
const auto before = st.value;
Nova::ScrollbarOptions o; o.Vertical=!w.option; o.Length=o.Vertical?float(w.height):float(w.width); o.Thickness=12; Nova::Scrollbar(idLabel.c_str(),&st.value,200,100,o,t);
if (before != st.value) eventMask |= 2u;
break; }
case Kind::TreeLeaf: {
const auto before = st.checked;
if(Nova::TreeLeaf(idLabel.c_str(),st.checked,t)) st.checked=!st.checked;
if (before != st.checked) eventMask |= 2u;
break; }
case Kind::TreeNode: {
const auto before = st.checked;
Nova::TreeOptions o; o.Height=std::max(20.f,float(w.height)-40.f); if(Nova::BeginTreeNode(idLabel.c_str(),&st.checked,o,t)){ ImGui::TextWrapped("%s",w.input.data()); Nova::EndTreeNode(); }
if (before != st.checked) eventMask |= 2u;
break; }
case Kind::Accordion: {
const auto before = st.index;
Nova::AccordionOptions o; o.Height=std::max(20.f,float(w.height)-40.f); if(Nova::BeginAccordionItem(idLabel.c_str(),0,&st.index,o,t)){ ImGui::TextWrapped("%s",w.input.data()); Nova::EndAccordionItem(); }
if (before != st.index) eventMask |= 2u;
break; }
case Kind::Card: {
if(Nova::BeginCard(idLabel.c_str(),t)) ImGui::TextWrapped("%s",w.input.data()); Nova::EndCard();
break; }
case Kind::Collapsible: {
const auto before = st.checked;
if(Nova::BeginCollapsibleCard(idLabel.c_str(),&st.checked,std::max(20.f,float(w.height)-40.f),t)){ ImGui::TextWrapped("%s",w.input.data()); Nova::EndCollapsibleCard(); }
if (before != st.checked) eventMask |= 2u;
break; }
case Kind::Split: {
const auto before = st.value;
Nova::SplitOptions o; o.Size={float(w.width),float(w.height)}; o.Axis=w.option?Nova::SplitAxis::Horizontal:Nova::SplitAxis::Vertical; o.MinimumFirst=32; o.MinimumSecond=32; float ratio=st.value/100.f; Nova::SplitPanel(idLabel.c_str(),&ratio,[&]{ImGui::TextWrapped("%s",w.text.data());},[&]{ImGui::TextWrapped("%s",w.input.data());},o,t); st.value=ratio*100.f;
if (before != st.value) eventMask |= 2u;
break; }
case Kind::DataTable: {
Nova::DataColumn columns[]={{w.text.data()},{w.input.data()}}; Nova::DataTableOptions o; o.Height=float(w.height); o.Sortable=false; if(Nova::BeginDataTable("table",columns,2,o,t)){ for(int i=0;i<int(st.items.size());++i){Nova::DataTableNextRow();if(Nova::DataTableNextColumn()) ImGui::TextUnformatted(st.items[i].c_str()); if(Nova::DataTableNextColumn()) ImGui::Text("%d",i+1);} Nova::EndDataTable(); }
break; }
case Kind::ListView: {
const auto before = st.index;
Nova::ListViewColumn columns[]={{w.text.data(),0,false}}; auto labels=DesignedLabels(st.items); std::vector<std::string> keys; for(int i=0;i<int(labels.size());++i)keys.push_back(std::to_string(i)); std::vector<Nova::ListViewRow> rows; for(int i=0;i<int(labels.size());++i)rows.push_back({keys[i].c_str(),&labels[i],1}); Nova::ListViewOptions o; o.Height=float(w.height); auto result=Nova::ListView("list",columns,1,rows.data(),int(rows.size()),st.index>=0&&st.index<int(keys.size())?keys[st.index].c_str():nullptr,st.list,o,t); if(result.Clicked>=0)st.index=result.Clicked;
if (before != st.index) eventMask |= 2u;
break; }
case Kind::Gallery: {
const auto before = st.index;
std::vector<Nova::GalleryItem> items; for(auto& name:st.items){Nova::GalleryItem item; item.Label=name.c_str(); item.Paint=[](ImDrawList* dl,ImVec2 a,ImVec2 b,int i){dl->AddRectFilled(a,b,IM_COL32(45+i%3*25,65,95,255),5);Nova::Icons::Picture(dl,{a.x+8,a.y+8},32,IM_COL32_WHITE);}; items.push_back(item);} Nova::GalleryOptions o; o.MinTileWidth=100; o.ImageHeight=70; Nova::ImageGallery(idLabel.c_str(),items.data(),int(items.size()),&st.index,o,t);
if (before != st.index) eventMask |= 2u;
break; }
case Kind::EditableList: {
const auto before = st.items;
Nova::EditableList(idLabel.c_str(),st.items,st.editList,{},t);
if (before != st.items) eventMask |= 2u;
break; }
case Kind::FileDrop: {
const auto before = st.files;
Nova::FileDropOptions o; o.Height=float(w.height); o.Hint=w.input.data(); Nova::FileDropZone(idLabel.c_str(),drops,st.files,o,t);
if (before != st.files) eventMask |= 2u;
break; }
case Kind::FloatingAction: {
Nova::FloatingActionOptions o; o.Diameter=std::min(float(w.width),float(w.height))-4; o.Margin=2; o.Tooltip=w.text.data(); st.clicked=Nova::FloatingActionButton(idLabel.c_str(),IconFor(w.icon),o,t);
if (st.clicked) eventMask |= 1u;
break; }
case Kind::Confirm: {
const auto before=st.decision;
Nova::ButtonOptions o; o.Size={float(w.width),float(w.height)};o.Accent=w.accent; st.clicked=Nova::Button(idLabel.c_str(),o,t); if(st.clicked)st.confirmation.Open(); st.decision=Nova::ConfirmDialog(idLabel.c_str(),w.input.data(),st.confirmation,t);
if (st.clicked) eventMask |= 1u;
if (before!=st.decision && st.decision!=Nova::Decision::Pending) eventMask |= 2u;
break; }
case Kind::CommandPalette: {
Nova::ButtonOptions o; o.Size={float(w.width),float(w.height)};o.Accent=w.accent; st.clicked=Nova::Button(idLabel.c_str(),o,t); if(st.clicked)st.command.Open(); std::vector<Nova::CommandItem> commands; for(auto& name:st.items)commands.push_back({name.c_str()}); st.index=Nova::CommandPalette(idLabel.c_str(),commands.data(),int(commands.size()),st.command,t);
if (st.clicked) eventMask |= 1u;
if (st.index>=0) eventMask |= 2u;
break; }
case Kind::Separator: {
ImGui::Separator();
break; }
case Kind::TitleBar: {
Nova::TitleBarConfig o; o.Title=w.text.data(); o.Height=float(w.height); o.CenterTitle=w.option; o.ShowSymbols=w.showLabel; o.ShowIcon=w.checked; o.ShowMaximize=w.showValue; o.ShowMinimize=w.accent; o.ShowClose=!w.readOnly; o.ApplicationIcon=IconFor(w.icon); st.action=Nova::TitleBar("title",o,t).Action;
if (st.action != Nova::WindowAction::None) eventMask |= 1u;
break; }
case Kind::Columns: {
Nova::LayoutOptions o; o.MinColumnWidth=std::max(24.f,float(w.width)/float(w.count)-12.f); if(Nova::BeginColumns(idLabel.c_str(),w.count,o,t)){ for(int i=0;i<w.count;++i){ if(i)Nova::NextColumn(); if(i<int(st.items.size()))ImGui::TextWrapped("%s",st.items[i].c_str()); } Nova::EndColumns(); }
break; }
case Kind::ContextMenu: {
Nova::ButtonOptions o; o.Size={float(w.width),float(w.height)}; o.Accent=w.accent; st.clicked=Nova::Button(idLabel.c_str(),o,t); st.index=-1; if(Nova::BeginContextMenu("menu",t)){ for(int i=0;i<int(st.items.size());++i){ImGui::PushID(i);if(ImGui::MenuItem(st.items[i].c_str()))st.index=i;ImGui::PopID();} Nova::EndContextMenu(); }
if (st.clicked) eventMask |= 1u;
if (st.index>=0) eventMask |= 2u;
break; }
default: break;
} return eventMask; }
std::string BodyCode(const Widget& w,const std::string& geometry={}) {
switch(w.kind) {
case Kind::Label: return "ImGui::PushStyleColor(ImGuiCol_Text, t.Text);\nNova::AlignedText(" + (Literal(w.text.data())) + ", static_cast<Nova::Align>(" + (I(w.variant)) + "), Nova::Align::Center, " + (geometry.empty()?F(float(w.height)):("float("+geometry+".height)")) + ", t);\nImGui::PopStyleColor();";
case Kind::Button: return "Nova::ButtonOptions o; o.Size={" + (geometry.empty()?F(float(w.width)):("float("+geometry+".width)")) + "," + (geometry.empty()?F(float(w.height)):("float("+geometry+".height)")) + "}; o.Accent=" + (B(w.accent)) + "; o.Image=" + (IconLiteral(w.icon)) + ";\nst.clicked=Nova::Button(" + (Literal(WidgetLabel(w).c_str())) + ",o,t);\nif (st.clicked) eventMask |= 1u;";
case Kind::TextBox: return "const std::string before = st.input;\nNova::TextBoxOptions o; o.ShowLabel=" + (B(w.showLabel)) + "; o.Placeholder=" + (Literal(w.text.data())) + "; o.Width=" + (geometry.empty()?F(float(w.width)):("float("+geometry+".width)")) + "; o.Height=" + (B(w.showLabel)) + "?std::max(24.f," + (geometry.empty()?F(float(w.height)):("float("+geometry+".height)")) + "-(ImGui::GetTextLineHeight()+ImGui::GetStyle().ItemSpacing.y)/t.Scale):" + (geometry.empty()?F(float(w.height)):("float("+geometry+".height)")) + "; o.Mode=static_cast<Nova::TextMode>(" + (I(w.variant)) + "); o.Image=" + (IconLiteral(w.icon)) + "; o.ClearButton=" + (B(w.option)) + "; o.ReadOnly=" + (B(w.readOnly)) + ";\no.Flags |= ImGuiInputTextFlags_EnterReturnsTrue; const bool submitted = Nova::TextBox(" + (Literal(WidgetLabel(w).c_str())) + ",st.input,sizeof(st.input),o,t) && (ImGui::IsKeyPressed(ImGuiKey_Enter,false)||ImGui::IsKeyPressed(ImGuiKey_KeypadEnter,false));\nif (before != st.input) eventMask |= 2u;\nif (submitted) eventMask |= 4u;";
case Kind::Checkbox: return "const auto before = st.checked;\nNova::Checkbox(" + (Literal(WidgetLabel(w).c_str())) + ",&st.checked,t);\nif (before != st.checked) eventMask |= 2u;";
case Kind::Slider: return "const auto before = st.value;\nNova::SliderOptions o; o.Width=" + (geometry.empty()?F(float(w.width)):("float("+geometry+".width)")) + "; o.Step=" + (F(w.step)) + "; o.Style=static_cast<Nova::SliderStyle>(" + (I(w.variant)) + "); o.ShowLabel=" + (B(w.showLabel)) + "; o.ShowValue=" + (B(w.showValue)) + ";\nNova::SliderFloat(" + (Literal(WidgetLabel(w).c_str())) + ",&st.value," + (F(w.minimum)) + "," + (F(w.maximum)) + ",o,t);\nif (before != st.value) eventMask |= 2u;";
case Kind::Toggle: return "const auto before = st.checked;\nNova::ToggleOptions o; o.ShowLabel=" + (B(w.showLabel)) + "; o.Image=" + (IconLiteral(w.icon)) + ";\nNova::Toggle(" + (Literal(WidgetLabel(w).c_str())) + ",&st.checked,o,t);\nif (before != st.checked) eventMask |= 2u;";
case Kind::IconButton: return "Nova::ButtonOptions o; o.Size={" + (geometry.empty()?F(float(w.width)):("float("+geometry+".width)")) + "," + (geometry.empty()?F(float(w.height)):("float("+geometry+".height)")) + "}; o.Accent=" + (B(w.accent)) + "; o.ImageSize=22;\nst.clicked=Nova::IconButton(" + (Literal(WidgetLabel(w).c_str())) + "," + (IconLiteral(w.icon)) + ",o,t," + (Literal(w.text.data())) + ");\nif (st.clicked) eventMask |= 1u;";
case Kind::Image: return "Nova::ImageOptions o; o.Size={" + (geometry.empty()?F(float(w.width)):("float("+geometry+".width)")) + "," + (geometry.empty()?F(float(w.height)):("float("+geometry+".height)")) + "}; o.Border=" + (B(w.option)) + "; o.Tooltip=" + (Literal(w.text.data())) + ";\nNova::Image(st.image,o,t);";
case Kind::ImageButton: return "Nova::ButtonOptions o; o.Size={" + (geometry.empty()?F(float(w.width)):("float("+geometry+".width)")) + "," + (geometry.empty()?F(float(w.height)):("float("+geometry+".height)")) + "}; o.Accent=" + (B(w.accent)) + ";\nst.clicked=Nova::ImageButton(" + (Literal(WidgetLabel(w).c_str())) + "," + (IconLiteral(w.icon)) + ",o,t," + (Literal(w.text.data())) + ");\nif (st.clicked) eventMask |= 1u;";
case Kind::Progress: return "Nova::ProgressOptions o; o.Height=12; o.ShowPercent=" + (B(w.showValue)) + ";\nNova::ProgressBar(" + (Literal(WidgetLabel(w).c_str())) + ",st.value/100.0f,o,t);";
case Kind::RangeSlider: return "const float beforeLow=st.low,beforeHigh=st.high;\nNova::RangeSlider(" + (Literal(WidgetLabel(w).c_str())) + ",&st.low,&st.high," + (F(w.minimum)) + "," + (F(w.maximum)) + ",t);\nif (beforeLow!=st.low || beforeHigh!=st.high) eventMask |= 2u;";
case Kind::Knob: return "const auto before = st.value;\nNova::Knob(" + (Literal(WidgetLabel(w).c_str())) + ",&st.value," + (F(w.minimum)) + "," + (F(w.maximum)) + ",std::min(" + (geometry.empty()?F(float(w.width)):("float("+geometry+".width)")) + "," + (geometry.empty()?F(float(w.height)):("float("+geometry+".height)")) + "-24.f),t);\nif (before != st.value) eventMask |= 2u;";
case Kind::VerticalSlider: return "const auto before = st.value;\nNova::VerticalSlider(" + (Literal(WidgetLabel(w).c_str())) + ",&st.value," + (F(w.minimum)) + "," + (F(w.maximum)) + ",std::max(24.f," + (geometry.empty()?F(float(w.height)):("float("+geometry+".height)")) + "-50.f),t);\nif (before != st.value) eventMask |= 2u;";
case Kind::Segmented: return "const int before = st.index;\nauto labels=DesignedLabels(st.items); Nova::Segmented(" + (Literal(WidgetLabel(w).c_str())) + ",labels.data(),int(labels.size()),&st.index,t);\nif (before != st.index) eventMask |= 8u;";
case Kind::RadioGroup: return "const auto before = st.index;\nauto labels=DesignedLabels(st.items); Nova::RadioGroup(" + (Literal(WidgetLabel(w).c_str())) + ",labels.data(),int(labels.size()),&st.index," + (B(w.option)) + ",t);\nif (before != st.index) eventMask |= 2u;";
case Kind::Radio: return "const auto before = st.index;\nNova::RadioButton(" + (Literal(WidgetLabel(w).c_str())) + ",&st.index,1,true,t);\nif (before != st.index) eventMask |= 2u;";
case Kind::Dropdown: return "const auto before = st.index;\nauto labels=DesignedLabels(st.items); Nova::SearchDropdown(" + (Literal(WidgetLabel(w).c_str())) + ",labels.data(),int(labels.size()),&st.index,st.dropdown,t);\nif (before != st.index) eventMask |= 2u;";
case Kind::MultiSelect: return "bool before[16]; std::copy_n(st.multiple,16,before);\nauto labels=DesignedLabels(st.items); Nova::MultiSelect(" + (Literal(WidgetLabel(w).c_str())) + ",labels.data(),int(labels.size()),st.multiple,&st.dropdown,t);\nif (!std::equal(before,before+16,st.multiple)) eventMask |= 2u;";
case Kind::ColorPicker: return "const auto before=st.color;\nNova::ColorPickerOptions o; o.Width=" + (geometry.empty()?F(float(w.width)):("float("+geometry+".width)")) + "; o.Alpha=" + (B(w.option)) + "; Nova::ColorPicker(" + (Literal(WidgetLabel(w).c_str())) + ",&st.color,o,t);\nif (before.x!=st.color.x || before.y!=st.color.y || before.z!=st.color.z || before.w!=st.color.w) eventMask |= 2u;";
case Kind::StepperFloat: return "const auto before = st.value;\nNova::StepperOptions o; o.Width=" + (geometry.empty()?F(float(w.width)):("float("+geometry+".width)")) + "; o.ShowLabel=" + (B(w.showLabel)) + "; Nova::StepperFloat(" + (Literal(WidgetLabel(w).c_str())) + ",&st.value," + (F(w.minimum)) + "," + (F(w.maximum)) + "," + (F(w.step)) + ",o,t);\nif (before != st.value) eventMask |= 2u;";
case Kind::StepperInt: return "const auto before = st.integer;\nNova::StepperOptions o; o.Width=" + (geometry.empty()?F(float(w.width)):("float("+geometry+".width)")) + "; o.ShowLabel=" + (B(w.showLabel)) + "; Nova::StepperInt(" + (Literal(WidgetLabel(w).c_str())) + ",&st.integer,int(" + (F(w.minimum)) + "),int(" + (F(w.maximum)) + "),std::max(1,int(" + (F(w.step)) + ")),o,t);\nif (before != st.integer) eventMask |= 2u;";
case Kind::Tabs: return "const int before = st.index;\nstd::vector<Nova::TabItem> tabs; for(auto& text:st.items) tabs.push_back({text.c_str()}); Nova::TabOptions o; o.Width=" + (geometry.empty()?F(float(w.width)):("float("+geometry+".width)")) + "; o.Orientation=" + (B(w.option)) + " ? Nova::TabOrientation::Horizontal : Nova::TabOrientation::Vertical; Nova::Tabs(" + (Literal(WidgetLabel(w).c_str())) + ",tabs.data(),int(tabs.size()),&st.index,o,t);\nif (before != st.index) eventMask |= 8u;";
case Kind::AnimatedTabs: return "const int before = st.index;\nstd::vector<Nova::TabItem> tabs; for(auto& text:st.items) tabs.push_back({text.c_str()}); Nova::AnimatedTabs(" + (Literal(WidgetLabel(w).c_str())) + ",tabs.data(),int(tabs.size()),&st.index,t);\nif (before != st.index) eventMask |= 8u;";
case Kind::Sidebar: return "const int before = st.index;\nstd::vector<Nova::TabItem> tabs; for(auto& text:st.items) tabs.push_back({text.c_str()}); Nova::Sidebar(" + (Literal(WidgetLabel(w).c_str())) + ",tabs.data(),int(tabs.size()),&st.index," + (geometry.empty()?F(float(w.width)):("float("+geometry+".width)")) + ",t);\nif (before != st.index) eventMask |= 8u;";
case Kind::Badge: return "Nova::Badge(" + (Literal(w.text.data())) + "," + (ColorLiteral(w.color)) + ",t);";
case Kind::Loading: return "Nova::Loading(static_cast<Nova::Indicator>(" + (I(w.variant)) + "),std::min(" + (geometry.empty()?F(float(w.width)):("float("+geometry+".width)")) + "," + (geometry.empty()?F(float(w.height)):("float("+geometry+".height)")) + "),t);";
case Kind::MiniGraph: return "Nova::MiniGraph(" + (Literal(WidgetLabel(w).c_str())) + ",st.samples.data(),int(st.samples.size())," + (F(w.minimum)) + "," + (F(w.maximum)) + "," + (geometry.empty()?F(float(w.height)):("float("+geometry+".height)")) + ",t);";
case Kind::Chart: return "Nova::ChartSeries series[]{ {" + (Literal(w.text.data())) + ",st.samples.data(),t.Accent} }; Nova::ChartOptions o; o.Kind=static_cast<Nova::ChartKind>(" + (I(w.variant)) + "); o.Height=" + (geometry.empty()?F(float(w.height)):("float("+geometry+".height)")) + "; o.Legend=" + (B(w.showValue)) + "; Nova::Chart(" + (Literal(WidgetLabel(w).c_str())) + ",series,1,int(st.samples.size()),o,t);";
case Kind::Breadcrumbs: return "auto labels=DesignedLabels(st.items); st.index=Nova::Breadcrumbs(" + (Literal(WidgetLabel(w).c_str())) + ",labels.data(),int(labels.size()),t);\nif (st.index>=0) eventMask |= 2u;";
case Kind::Status: return "Nova::StatusBar(" + (Literal(w.text.data())) + "," + (Literal(w.input.data())) + ",static_cast<Nova::StatusTone>(" + (I(w.variant)) + "),t);";
case Kind::Tags: return "const auto before = st.items;\nNova::TagInput(" + (Literal(WidgetLabel(w).c_str())) + ",st.items,st.tags,{},t);\nif (before != st.items) eventMask |= 2u;";
case Kind::Date: return "const auto before=st.date;\nNova::DatePicker(" + (Literal(WidgetLabel(w).c_str())) + ",&st.date,st.calendar,t);\nif (before.Year!=st.date.Year || before.Month!=st.date.Month || before.Day!=st.date.Day) eventMask |= 2u;";
case Kind::Time: return "const auto before=st.time;\nNova::TimePicker(" + (Literal(WidgetLabel(w).c_str())) + ",&st.time,t);\nif (before.Hour!=st.time.Hour || before.Minute!=st.time.Minute) eventMask |= 2u;";
case Kind::Pagination: return "const auto before = st.index;\nNova::Pagination(" + (Literal(WidgetLabel(w).c_str())) + ",&st.index," + (I(w.count)) + ",t);\nif (before != st.index) eventMask |= 2u;";
case Kind::Rating: return "const auto before = st.index;\nNova::Rating(" + (Literal(WidgetLabel(w).c_str())) + ",&st.index," + (I(w.count)) + "," + (B(w.option)) + ",t);\nif (before != st.index) eventMask |= 2u;";
case Kind::Skeleton: return "Nova::SkeletonOptions o; o.Size={" + (geometry.empty()?F(float(w.width)):("float("+geometry+".width)")) + "," + (geometry.empty()?F(float(w.height)):("float("+geometry+".height)")) + "}; o.Animate=" + (B(w.option)) + "; Nova::Skeleton(" + (Literal(WidgetLabel(w).c_str())) + ",o,t);";
case Kind::Scrollbar: return "const auto before = st.value;\nNova::ScrollbarOptions o; o.Vertical=!" + (B(w.option)) + "; o.Length=o.Vertical?" + (geometry.empty()?F(float(w.height)):("float("+geometry+".height)")) + ":" + (geometry.empty()?F(float(w.width)):("float("+geometry+".width)")) + "; o.Thickness=12; Nova::Scrollbar(" + (Literal(WidgetLabel(w).c_str())) + ",&st.value,200,100,o,t);\nif (before != st.value) eventMask |= 2u;";
case Kind::TreeLeaf: return "const auto before = st.checked;\nif(Nova::TreeLeaf(" + (Literal(WidgetLabel(w).c_str())) + ",st.checked,t)) st.checked=!st.checked;\nif (before != st.checked) eventMask |= 2u;";
case Kind::TreeNode: return "const auto before = st.checked;\nNova::TreeOptions o; o.Height=std::max(20.f," + (geometry.empty()?F(float(w.height)):("float("+geometry+".height)")) + "-40.f); if(Nova::BeginTreeNode(" + (Literal(WidgetLabel(w).c_str())) + ",&st.checked,o,t)){ ImGui::TextWrapped(\"%s\"," + (Literal(w.input.data())) + "); Nova::EndTreeNode(); }\nif (before != st.checked) eventMask |= 2u;";
case Kind::Accordion: return "const auto before = st.index;\nNova::AccordionOptions o; o.Height=std::max(20.f," + (geometry.empty()?F(float(w.height)):("float("+geometry+".height)")) + "-40.f); if(Nova::BeginAccordionItem(" + (Literal(WidgetLabel(w).c_str())) + ",0,&st.index,o,t)){ ImGui::TextWrapped(\"%s\"," + (Literal(w.input.data())) + "); Nova::EndAccordionItem(); }\nif (before != st.index) eventMask |= 2u;";
case Kind::Card: return "if(Nova::BeginCard(" + (Literal(WidgetLabel(w).c_str())) + ",t)) ImGui::TextWrapped(\"%s\"," + (Literal(w.input.data())) + "); Nova::EndCard();";
case Kind::Collapsible: return "const auto before = st.checked;\nif(Nova::BeginCollapsibleCard(" + (Literal(WidgetLabel(w).c_str())) + ",&st.checked,std::max(20.f," + (geometry.empty()?F(float(w.height)):("float("+geometry+".height)")) + "-40.f),t)){ ImGui::TextWrapped(\"%s\"," + (Literal(w.input.data())) + "); Nova::EndCollapsibleCard(); }\nif (before != st.checked) eventMask |= 2u;";
case Kind::Split: return "const auto before = st.value;\nNova::SplitOptions o; o.Size={" + (geometry.empty()?F(float(w.width)):("float("+geometry+".width)")) + "," + (geometry.empty()?F(float(w.height)):("float("+geometry+".height)")) + "}; o.Axis=" + (B(w.option)) + "?Nova::SplitAxis::Horizontal:Nova::SplitAxis::Vertical; o.MinimumFirst=32; o.MinimumSecond=32; float ratio=st.value/100.f; Nova::SplitPanel(" + (Literal(WidgetLabel(w).c_str())) + ",&ratio,[&]{ImGui::TextWrapped(\"%s\"," + (Literal(w.text.data())) + ");},[&]{ImGui::TextWrapped(\"%s\"," + (Literal(w.input.data())) + ");},o,t); st.value=ratio*100.f;\nif (before != st.value) eventMask |= 2u;";
case Kind::DataTable: return "Nova::DataColumn columns[]={{" + (Literal(w.text.data())) + "},{" + (Literal(w.input.data())) + "}}; Nova::DataTableOptions o; o.Height=" + (geometry.empty()?F(float(w.height)):("float("+geometry+".height)")) + "; o.Sortable=false; if(Nova::BeginDataTable(\"table\",columns,2,o,t)){ for(int i=0;i<int(st.items.size());++i){Nova::DataTableNextRow();if(Nova::DataTableNextColumn()) ImGui::TextUnformatted(st.items[i].c_str()); if(Nova::DataTableNextColumn()) ImGui::Text(\"%d\",i+1);} Nova::EndDataTable(); }";
case Kind::ListView: return "const auto before = st.index;\nNova::ListViewColumn columns[]={{" + (Literal(w.text.data())) + ",0,false}}; auto labels=DesignedLabels(st.items); std::vector<std::string> keys; for(int i=0;i<int(labels.size());++i)keys.push_back(std::to_string(i)); std::vector<Nova::ListViewRow> rows; for(int i=0;i<int(labels.size());++i)rows.push_back({keys[i].c_str(),&labels[i],1}); Nova::ListViewOptions o; o.Height=" + (geometry.empty()?F(float(w.height)):("float("+geometry+".height)")) + "; auto result=Nova::ListView(\"list\",columns,1,rows.data(),int(rows.size()),st.index>=0&&st.index<int(keys.size())?keys[st.index].c_str():nullptr,st.list,o,t); if(result.Clicked>=0)st.index=result.Clicked;\nif (before != st.index) eventMask |= 2u;";
case Kind::Gallery: return "const auto before = st.index;\nstd::vector<Nova::GalleryItem> items; for(auto& name:st.items){Nova::GalleryItem item; item.Label=name.c_str(); item.Paint=[](ImDrawList* dl,ImVec2 a,ImVec2 b,int i){dl->AddRectFilled(a,b,IM_COL32(45+i%3*25,65,95,255),5);Nova::Icons::Picture(dl,{a.x+8,a.y+8},32,IM_COL32_WHITE);}; items.push_back(item);} Nova::GalleryOptions o; o.MinTileWidth=100; o.ImageHeight=70; Nova::ImageGallery(" + (Literal(WidgetLabel(w).c_str())) + ",items.data(),int(items.size()),&st.index,o,t);\nif (before != st.index) eventMask |= 2u;";
case Kind::EditableList: return "const auto before = st.items;\nNova::EditableList(" + (Literal(WidgetLabel(w).c_str())) + ",st.items,st.editList,{},t);\nif (before != st.items) eventMask |= 2u;";
case Kind::FileDrop: return "const auto before = st.files;\nNova::FileDropOptions o; o.Height=" + (geometry.empty()?F(float(w.height)):("float("+geometry+".height)")) + "; o.Hint=" + (Literal(w.input.data())) + "; Nova::FileDropZone(" + (Literal(WidgetLabel(w).c_str())) + ",drops,st.files,o,t);\nif (before != st.files) eventMask |= 2u;";
case Kind::FloatingAction: return "Nova::FloatingActionOptions o; o.Diameter=std::min(" + (geometry.empty()?F(float(w.width)):("float("+geometry+".width)")) + "," + (geometry.empty()?F(float(w.height)):("float("+geometry+".height)")) + ")-4; o.Margin=2; o.Tooltip=" + (Literal(w.text.data())) + "; st.clicked=Nova::FloatingActionButton(" + (Literal(WidgetLabel(w).c_str())) + "," + (IconLiteral(w.icon)) + ",o,t);\nif (st.clicked) eventMask |= 1u;";
case Kind::Confirm: return "const auto before=st.decision;\nNova::ButtonOptions o; o.Size={" + (geometry.empty()?F(float(w.width)):("float("+geometry+".width)")) + "," + (geometry.empty()?F(float(w.height)):("float("+geometry+".height)")) + "};o.Accent=" + (B(w.accent)) + "; st.clicked=Nova::Button(" + (Literal(WidgetLabel(w).c_str())) + ",o,t); if(st.clicked)st.confirmation.Open(); st.decision=Nova::ConfirmDialog(" + (Literal(WidgetLabel(w).c_str())) + "," + (Literal(w.input.data())) + ",st.confirmation,t);\nif (st.clicked) eventMask |= 1u;\nif (before!=st.decision && st.decision!=Nova::Decision::Pending) eventMask |= 2u;";
case Kind::CommandPalette: return "Nova::ButtonOptions o; o.Size={" + (geometry.empty()?F(float(w.width)):("float("+geometry+".width)")) + "," + (geometry.empty()?F(float(w.height)):("float("+geometry+".height)")) + "};o.Accent=" + (B(w.accent)) + "; st.clicked=Nova::Button(" + (Literal(WidgetLabel(w).c_str())) + ",o,t); if(st.clicked)st.command.Open(); std::vector<Nova::CommandItem> commands; for(auto& name:st.items)commands.push_back({name.c_str()}); st.index=Nova::CommandPalette(" + (Literal(WidgetLabel(w).c_str())) + ",commands.data(),int(commands.size()),st.command,t);\nif (st.clicked) eventMask |= 1u;\nif (st.index>=0) eventMask |= 2u;";
case Kind::Separator: return "ImGui::Separator();";
case Kind::TitleBar: return "Nova::TitleBarConfig o; o.Title=" + (Literal(w.text.data())) + "; o.Height=" + (geometry.empty()?F(float(w.height)):("float("+geometry+".height)")) + "; o.CenterTitle=" + (B(w.option)) + "; o.ShowSymbols=" + (B(w.showLabel)) + "; o.ShowIcon=" + (B(w.checked)) + "; o.ShowMaximize=" + (B(w.showValue)) + "; o.ShowMinimize=" + (B(w.accent)) + "; o.ShowClose=!" + (B(w.readOnly)) + "; o.ApplicationIcon=" + (IconLiteral(w.icon)) + "; st.action=Nova::TitleBar(\"title\",o,t).Action;\nif (st.action != Nova::WindowAction::None) eventMask |= 1u;";
case Kind::Columns: return "Nova::LayoutOptions o; o.MinColumnWidth=std::max(24.f," + (geometry.empty()?F(float(w.width)):("float("+geometry+".width)")) + "/float(" + (I(w.count)) + ")-12.f); if(Nova::BeginColumns(" + (Literal(WidgetLabel(w).c_str())) + "," + (I(w.count)) + ",o,t)){ for(int i=0;i<" + (I(w.count)) + ";++i){ if(i)Nova::NextColumn(); if(i<int(st.items.size()))ImGui::TextWrapped(\"%s\",st.items[i].c_str()); } Nova::EndColumns(); }";
case Kind::ContextMenu: return "Nova::ButtonOptions o; o.Size={" + (geometry.empty()?F(float(w.width)):("float("+geometry+".width)")) + "," + (geometry.empty()?F(float(w.height)):("float("+geometry+".height)")) + "}; o.Accent=" + (B(w.accent)) + "; st.clicked=Nova::Button(" + (Literal(WidgetLabel(w).c_str())) + ",o,t); st.index=-1; if(Nova::BeginContextMenu(\"menu\",t)){ for(int i=0;i<int(st.items.size());++i){ImGui::PushID(i);if(ImGui::MenuItem(st.items[i].c_str()))st.index=i;ImGui::PopID();} Nova::EndContextMenu(); }\nif (st.clicked) eventMask |= 1u;\nif (st.index>=0) eventMask |= 2u;";
default:return "";
}}
std::string StateCode(const Widget& w) {
std::string r;
switch(w.kind) {
case Kind::Label:
    break;
case Kind::Button:
    r += std::string("bool clicked = ") + "false" + ";\n";
    break;
case Kind::TextBox:
    r += std::string("char input[128] = ") + Literal(w.input.data()) + ";\n";
    break;
case Kind::Checkbox:
    r += std::string("bool checked = ") + B(w.checked) + ";\n";
    break;
case Kind::Slider:
    r += std::string("float value = ") + F(w.value) + ";\n";
    break;
case Kind::Toggle:
    r += std::string("bool checked = ") + B(w.checked) + ";\n";
    break;
case Kind::IconButton:
    r += std::string("bool clicked = ") + "false" + ";\n";
    break;
case Kind::Image:
    r += std::string("Nova::Icon image = ") + IconLiteral(w.icon) + ";\n";
    break;
case Kind::ImageButton:
    r += std::string("bool clicked = ") + "false" + ";\n";
    r += std::string("Nova::Icon image = ") + IconLiteral(w.icon) + ";\n";
    break;
case Kind::Progress:
    r += std::string("float value = ") + F(w.value) + ";\n";
    break;
case Kind::RangeSlider:
    r += std::string("float low = ") + F(w.low) + ";\n";
    r += std::string("float high = ") + F(w.high) + ";\n";
    break;
case Kind::Knob:
    r += std::string("float value = ") + F(w.value) + ";\n";
    break;
case Kind::VerticalSlider:
    r += std::string("float value = ") + F(w.value) + ";\n";
    break;
case Kind::Segmented:
    r += std::string("std::vector<std::string> items = ") + ItemsLiteral(w.items.data()) + ";\n";
    r += std::string("int index = ") + I((w.kind==Kind::Radio||w.kind==Kind::Accordion)?(w.checked?(w.kind==Kind::Radio?1:0):-1):w.choice) + ";\n";
    break;
case Kind::RadioGroup:
    r += std::string("std::vector<std::string> items = ") + ItemsLiteral(w.items.data()) + ";\n";
    r += std::string("int index = ") + I((w.kind==Kind::Radio||w.kind==Kind::Accordion)?(w.checked?(w.kind==Kind::Radio?1:0):-1):w.choice) + ";\n";
    break;
case Kind::Radio:
    r += std::string("int index = ") + I((w.kind==Kind::Radio||w.kind==Kind::Accordion)?(w.checked?(w.kind==Kind::Radio?1:0):-1):w.choice) + ";\n";
    break;
case Kind::Dropdown:
    r += std::string("std::vector<std::string> items = ") + ItemsLiteral(w.items.data()) + ";\n";
    r += std::string("int index = ") + I((w.kind==Kind::Radio||w.kind==Kind::Accordion)?(w.checked?(w.kind==Kind::Radio?1:0):-1):w.choice) + ";\n";
    r += std::string("Nova::DropdownState dropdown = ") + "{}" + ";\n";
    break;
case Kind::MultiSelect:
    r += std::string("std::vector<std::string> items = ") + ItemsLiteral(w.items.data()) + ";\n";
    r += std::string("bool multiple[16] = ") + "{}" + ";\n";
    r += std::string("Nova::DropdownState dropdown = ") + "{}" + ";\n";
    break;
case Kind::ColorPicker:
    r += std::string("ImVec4 color = ") + ColorLiteral(w.color) + ";\n";
    break;
case Kind::StepperFloat:
    r += std::string("float value = ") + F(w.value) + ";\n";
    break;
case Kind::StepperInt:
    r += std::string("int integer = ") + I(int(w.value)) + ";\n";
    break;
case Kind::Tabs:
    r += std::string("std::vector<std::string> items = ") + ItemsLiteral(w.items.data()) + ";\n";
    r += std::string("int index = ") + I((w.kind==Kind::Radio||w.kind==Kind::Accordion)?(w.checked?(w.kind==Kind::Radio?1:0):-1):w.choice) + ";\n";
    break;
case Kind::AnimatedTabs:
    r += std::string("std::vector<std::string> items = ") + ItemsLiteral(w.items.data()) + ";\n";
    r += std::string("int index = ") + I((w.kind==Kind::Radio||w.kind==Kind::Accordion)?(w.checked?(w.kind==Kind::Radio?1:0):-1):w.choice) + ";\n";
    break;
case Kind::Sidebar:
    r += std::string("std::vector<std::string> items = ") + ItemsLiteral(w.items.data()) + ";\n";
    r += std::string("int index = ") + I((w.kind==Kind::Radio||w.kind==Kind::Accordion)?(w.checked?(w.kind==Kind::Radio?1:0):-1):w.choice) + ";\n";
    break;
case Kind::Badge:
    break;
case Kind::Loading:
    break;
case Kind::MiniGraph:
    r += std::string("std::vector<float> samples = ") + SamplesLiteral(w.items.data()) + ";\n";
    break;
case Kind::Chart:
    r += std::string("std::vector<float> samples = ") + SamplesLiteral(w.items.data()) + ";\n";
    break;
case Kind::Breadcrumbs:
    r += std::string("std::vector<std::string> items = ") + ItemsLiteral(w.items.data()) + ";\n";
    r += std::string("int index = ") + I((w.kind==Kind::Radio||w.kind==Kind::Accordion)?(w.checked?(w.kind==Kind::Radio?1:0):-1):w.choice) + ";\n";
    break;
case Kind::Status:
    break;
case Kind::Tags:
    r += std::string("std::vector<std::string> items = ") + ItemsLiteral(w.items.data()) + ";\n";
    r += std::string("Nova::TagInputState tags = ") + "{}" + ";\n";
    break;
case Kind::Date:
    r += std::string("Nova::CivilDate date = ") + "{" + I(w.year) + "," + I(w.month) + "," + I(w.day) + "}" + ";\n";
    r += std::string("Nova::DatePickerState calendar = ") + "{}" + ";\n";
    break;
case Kind::Time:
    r += std::string("Nova::CivilTime time = ") + "{" + I(w.hour) + "," + I(w.minute) + "}" + ";\n";
    break;
case Kind::Pagination:
    r += std::string("int index = ") + I((w.kind==Kind::Radio||w.kind==Kind::Accordion)?(w.checked?(w.kind==Kind::Radio?1:0):-1):w.choice) + ";\n";
    break;
case Kind::Rating:
    r += std::string("int index = ") + I((w.kind==Kind::Radio||w.kind==Kind::Accordion)?(w.checked?(w.kind==Kind::Radio?1:0):-1):w.choice) + ";\n";
    break;
case Kind::Skeleton:
    break;
case Kind::Scrollbar:
    r += std::string("float value = ") + F(w.value) + ";\n";
    break;
case Kind::TreeLeaf:
    r += std::string("bool checked = ") + B(w.checked) + ";\n";
    break;
case Kind::TreeNode:
    r += std::string("bool checked = ") + B(w.checked) + ";\n";
    break;
case Kind::Accordion:
    r += std::string("int index = ") + I((w.kind==Kind::Radio||w.kind==Kind::Accordion)?(w.checked?(w.kind==Kind::Radio?1:0):-1):w.choice) + ";\n";
    break;
case Kind::Card:
    break;
case Kind::Collapsible:
    r += std::string("bool checked = ") + B(w.checked) + ";\n";
    break;
case Kind::Split:
    r += std::string("float value = ") + F(w.value) + ";\n";
    break;
case Kind::DataTable:
    r += std::string("std::vector<std::string> items = ") + ItemsLiteral(w.items.data()) + ";\n";
    break;
case Kind::ListView:
    r += std::string("std::vector<std::string> items = ") + ItemsLiteral(w.items.data()) + ";\n";
    r += std::string("int index = ") + I((w.kind==Kind::Radio||w.kind==Kind::Accordion)?(w.checked?(w.kind==Kind::Radio?1:0):-1):w.choice) + ";\n";
    r += std::string("Nova::ListViewState list = ") + "{}" + ";\n";
    break;
case Kind::Gallery:
    r += std::string("std::vector<std::string> items = ") + ItemsLiteral(w.items.data()) + ";\n";
    r += std::string("int index = ") + I((w.kind==Kind::Radio||w.kind==Kind::Accordion)?(w.checked?(w.kind==Kind::Radio?1:0):-1):w.choice) + ";\n";
    break;
case Kind::EditableList:
    r += std::string("std::vector<std::string> items = ") + ItemsLiteral(w.items.data()) + ";\n";
    r += std::string("Nova::EditableListState editList = ") + "{}" + ";\n";
    break;
case Kind::FileDrop:
    r += std::string("std::vector<std::string> files = ") + "{}" + ";\n";
    break;
case Kind::FloatingAction:
    r += std::string("bool clicked = ") + "false" + ";\n";
    break;
case Kind::Confirm:
    r += std::string("Nova::Confirmation confirmation = ") + "{}" + ";\n";
    r += std::string("Nova::Decision decision = ") + "Nova::Decision::Pending" + ";\n";
    r += std::string("bool clicked = ") + "false" + ";\n";
    break;
case Kind::CommandPalette:
    r += std::string("std::vector<std::string> items = ") + ItemsLiteral(w.items.data()) + ";\n";
    r += std::string("Nova::CommandPaletteState command = ") + "{}" + ";\n";
    r += std::string("int index = ") + I((w.kind==Kind::Radio||w.kind==Kind::Accordion)?(w.checked?(w.kind==Kind::Radio?1:0):-1):w.choice) + ";\n";
    r += std::string("bool clicked = ") + "false" + ";\n";
    break;
case Kind::Separator:
    break;
case Kind::TitleBar:
    r += std::string("Nova::WindowAction action = ") + "Nova::WindowAction::None" + ";\n";
    break;
case Kind::Columns:
    r += std::string("std::vector<std::string> items = ") + ItemsLiteral(w.items.data()) + ";\n";
    break;
case Kind::ContextMenu:
    r += std::string("std::vector<std::string> items = ") + ItemsLiteral(w.items.data()) + ";\n";
    r += std::string("int index = ") + I((w.kind==Kind::Radio||w.kind==Kind::Accordion)?(w.checked?(w.kind==Kind::Radio?1:0):-1):w.choice) + ";\n";
    r += std::string("bool clicked = ") + "false" + ";\n";
    break;
default:break;
} return r;
}
