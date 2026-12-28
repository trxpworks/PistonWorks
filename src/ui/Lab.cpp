#include "ui/Lab.h"
#include "garage/Garage.h"
#include <imgui.h>
#include <chrono>
#include <cstdio>

namespace pw {
namespace {
constexpr auto gold=IM_COL32(255,177,69,255), mint=IM_COL32(91,224,186,255);
constexpr auto text=IM_COL32(235,241,248,255), muted=IM_COL32(162,178,198,255);
constexpr auto line=IM_COL32(50,63,79,255), panel=IM_COL32(26,34,45,255);
constexpr auto ink=IM_COL32(13,18,25,255), red=IM_COL32(255,133,110,255);
ImVec4 color(ImU32 c){return ImGui::ColorConvertU32ToFloat4(c);}
float width(){return ImGui::GetContentRegionAvail().x;}
void title(const char* label) {
    ImGui::Spacing();
    ImGui::TextColored(color(gold),"%s",label);
    ImGui::Separator();
}
void label(float x,float y,ImU32 c,const char* value,float size=18,float align=0) {
    auto font=ImGui::GetFont();
    const float w=font->CalcTextSizeA(size,FLT_MAX,0,value).x;
    ImGui::GetWindowDrawList()->AddText(font,size,{x-align*w,y-size*.5f},c,value);
}
bool primary(const char* name,float w) {
    ImGui::PushStyleColor(ImGuiCol_Button,gold);
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered,IM_COL32(255,202,119,255));
    ImGui::PushStyleColor(ImGuiCol_ButtonActive,IM_COL32(225,148,45,255));
    ImGui::PushStyleColor(ImGuiCol_Text,ink);
    const bool pressed=ImGui::Button(name,{w,32});
    ImGui::PopStyleColor(4);
    return pressed;
}
void edit(const char* name,double& x,float lo,float hi,const char* fmt="%.2f",const char* hint=nullptr) {
    float v=static_cast<float>(x);
    ImGui::AlignTextToFramePadding();
    ImGui::TextUnformatted(name);
    const bool onLabel=ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled);
    ImGui::SameLine(0,std::max(6.f,std::min(165.f,width()*.44f)-ImGui::GetItemRectSize().x));
    ImGui::SetNextItemWidth(-1);
    ImGui::PushID(name);
    if(ImGui::SliderFloat("##edit",&v,lo,hi,fmt,ImGuiSliderFlags_AlwaysClamp))
        x=std::clamp(double(v),double(lo),double(hi));
    if(hint && (onLabel || ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)))ImGui::SetTooltip("%s",hint);
    ImGui::PopID();
}
void map(const char* name,std::array<double,9>& values,float lo,float hi) {
    title(name);
    if(ImGui::BeginTable(name,4,ImGuiTableFlags_SizingStretchSame)){
        for(auto h:{"Load","0% rpm","50% rpm","100% rpm"})ImGui::TableSetupColumn(h);
        ImGui::TableHeadersRow();
        for(int i=0;i<9;++i) {
            if(i%3==0){
                ImGui::TableNextColumn();
                ImGui::AlignTextToFramePadding();
                ImGui::Text("%d%%",i/3*50);
            }
            ImGui::TableNextColumn();
            ImGui::PushID(i);
            ImGui::SetNextItemWidth(-1);
            float v=static_cast<float>(values[i]);
            if(ImGui::SliderFloat("##cell",&v,lo,hi,"%.2f",ImGuiSliderFlags_AlwaysClamp))values[i]=v;
            ImGui::PopID();
        }
        ImGui::EndTable();
    }
}
void meters(const Snapshot& s) {
    ImGui::Text("%.0f rpm    %.0f hp    %.1f Nm    %.2f bar boost    %.1f L/h",s.rpm,s.hp,s.shaftTorque,s.boost,s.fuelRate);
    ImGui::Text("Block %.1f °C    Oil %.1f °C    Coolant %.1f °C    Exhaust %.0f °C",s.block,s.oil,s.coolant,s.exhaust);
}

// Reserve equal-width readouts in the current row, including on narrow screens.
void metric(int index,int count,const char* name,const char* value,ImU32 accent=text) {
    if(index)ImGui::SameLine();
    const float w=(width()+ImGui::GetStyle().ItemSpacing.x)/(count-index)-ImGui::GetStyle().ItemSpacing.x;
    const auto [x,y]=ImGui::GetCursorScreenPos();
    auto d=ImGui::GetWindowDrawList();
    d->AddRectFilled({x,y},{x+w,y+64},panel,5);
    label(x+13,y+17,muted,name,16);
    label(x+13,y+42,accent,value,w>210?24.f:20.f);
    ImGui::Dummy({w,64});
}
void readout(int i,int n,const char* name,const char* format,double value,ImU32 accent=text) {
    char str[60];
    std::snprintf(str,sizeof(str),format,value);
    metric(i,n,name,str,accent);
}
void presets(Build& draft) {
    constexpr const char* models[]={"GT-R","Corvette","Aventador","Chiron SS"};
    constexpr const char* series[]={"3.8 L   /   V6","7.0 L   /   V8 TT","6.5 L   /   V12","8.0 L   /   W16"};
    const float w=std::floor((width()-3*ImGui::GetStyle().ItemSpacing.x)/4);
    const bool small=w<215;
    for(int i=0;i<4;++i){
        if(i)ImGui::SameLine();
        const auto [x,y]=ImGui::GetCursorScreenPos();
        ImGui::PushID(i);
        ImGui::PushStyleColor(ImGuiCol_Button,panel);
        if(ImGui::Button("##model",{w,75}))draft=preset(i);
        ImGui::PopStyleColor();
        if(ImGui::IsItemHovered())ImGui::SetTooltip("Load %s into the draft",names[i]);
        const bool selected=i==draft.model;
        auto d=ImGui::GetWindowDrawList();
        if(selected)d->AddRect({x,y},{x+w,y+75},gold,5,0,2);
        label(x+13,y+25,selected?gold:text,models[i],21);
        label(x+13,y+51,muted,series[i],16);
        const auto b=preset(i);
        const float spacing=small?7.f:10.f;
        for(int j=0;j<b.count();++j){
            const float cx=x+w-12-spacing*(j/b.banks());
            const float cy=y+37.5f+spacing*(b.row(j)-(b.banks()-1)*.5f);
            d->AddCircle({cx,cy},spacing*.33f,selected?gold:muted,12,1.5f);
        }
        ImGui::PopID();
    }
}

void liftGraph(const Build& b) {
    const auto [x,y]=ImGui::GetCursorScreenPos();
    const float w=width(),h=std::clamp(ImGui::GetIO().DisplaySize.y*.22f-64,86.f,154.f);
    auto d=ImGui::GetWindowDrawList();
    d->AddRectFilled({x,y},{x+w,y+h},ink,4);
    label(x+12,y+16,gold,"Exhaust",16);
    label(x+84,y+16,mint,"Intake",16);
    char val[64];
    std::snprintf(val,sizeof(val),"%.1f mm lift",b.lift);
    label(x+w-12,y+16,muted,val,16,1);
    for(int i=0;i<5;++i){
        const float pos=x+18+i*(w-36)/4;
        d->AddLine({pos,y+29},{pos,y+h-21},line);
        std::snprintf(val,sizeof(val),"%d°",180*i);
        label(pos,y+h-11,muted,val,14,.5f);
    }
    for(bool inlet:{false,true}){
        for(int a=0;a<=720;a+=4)
            d->PathLineTo({x+18+(w-36)*a/720,y+h-22-float(b.valveLift(a,inlet))*(h-52)/13});
        d->PathStroke(inlet?mint:gold,0,2);
    }
    ImGui::Dummy({w,h});
}

void compareSettings(const Build& active,const Build& draft) {
    title("Build comparison");
    if(ImGui::BeginTable("Build specs",7,ImGuiTableFlags_RowBg|ImGuiTableFlags_SizingStretchSame)){
        for(auto name:{"Engine","Capacity","Boost","Valve lift","Intake phase","Pipe","Limiter"})
            ImGui::TableSetupColumn(name);
        ImGui::TableHeadersRow();
        auto row=[&](const char* name,const Build& b,bool highlight){
            ImGui::TableNextColumn();
            ImGui::TextUnformatted(name);
            auto cell=[&](double value,double reference,const char* fmt){
                ImGui::TableNextColumn();
                ImGui::TextColored(color(highlight && value!=reference?mint:text),fmt,value);
            };
            cell(b.volume(),active.volume(),"%.2f L");
            cell(b.induction?b.boost:0,active.induction?active.boost:0,"%.2f bar");
            cell(b.lift,active.lift,"%.1f mm");
            cell(b.cam,active.cam,"%+.1f°");
            cell(b.diameter,active.diameter,"%.1f mm");
            cell(b.limit,active.limit,"%.0f rpm");
        };
        row("Active",active,false);
        row("Draft",draft,true);
        ImGui::EndTable();
    }
    ImGui::TextDisabled("Apply the draft to test it. Ctrl-click a slider to type a value.");
}


void plot(const Dyno& dyno,const Dyno* baseline) {
    const auto [x,y]=ImGui::GetCursorScreenPos();
    const float w=width(),h=std::clamp(ImGui::GetIO().DisplaySize.y*.32f,180.f,355.f);
    const float left=x+54,right=x+w-32,top=y+43,bottom=y+h-33;
    const float minRpm=1000;
    float maxRpm=static_cast<float>(dyno.engine.read().build.limit);
    float low=0,high=100;
    auto range=[&](const Dyno& run){
        for(auto data:{&run.power,&run.torque})for(float v:*data){
            high=std::max(v,high);
            low=std::min(v,low);
        }
    };
    range(dyno);
    if(baseline){
        range(*baseline);
        maxRpm=std::max(maxRpm,baseline->rpm.back());
    }
    low=std::floor(low/100)*100;
    high=std::ceil(high/100)*100;
    const auto px=[&](float rpm){return left+(right-left)*(rpm-minRpm)/(maxRpm-minRpm);};
    const auto py=[&](float v){return bottom-(bottom-top)*(v-low)/(high-low);};
    auto d=ImGui::GetWindowDrawList();
    d->AddRectFilled({x,y},{x+w,y+h},ink,5);
    label(x+17,y+18,gold,"Power (hp)");
    label(x+128,y+18,mint,"Torque (Nm)");
    label(right,y+18,muted,baseline?"Faint lines show the previous sweep":"Engine speed (rpm)",16,1);
    char buf[32];
    for(int i=0;i<=4;++i){
        const float value=low+(high-low)*i/4;
        d->AddLine({left,py(value)},{right,py(value)},line);
        std::snprintf(buf,sizeof(buf),"%.0f",value);
        label(left-10,py(value),muted,buf,16,1);
    }
    const int step=w<850 && maxRpm>8000?2000:1000;
    for(int i=1000;i<=maxRpm;i+=step){
        const float pos=px(float(i));
        d->AddLine({pos,top},{pos,bottom},line);
        std::snprintf(buf,sizeof(buf),"%d",i);
        label(pos,bottom+16,muted,buf,16,.5f);
    }
    auto curve=[&](const Dyno& run,const std::vector<float>& data,ImU32 c,float thickness){
        for(size_t i=0;i<run.rpm.size();++i)d->PathLineTo({px(run.rpm[i]),py(data[i])});
        d->PathStroke(c,0,thickness);
        d->AddCircleFilled({px(run.rpm.back()),py(data.back())},3,c);
    };
    if(baseline){
        curve(*baseline,baseline->power,IM_COL32(169,123,66,185),1.5f);
        curve(*baseline,baseline->torque,IM_COL32(57,144,127,185),1.5f);
    }
    curve(dyno,dyno.power,gold,2.5f);
    curve(dyno,dyno.torque,mint,2.5f);
    ImGui::InvisibleButton("##curves",{w,h});
    if(ImGui::IsItemHovered()){
        const auto mx=ImGui::GetIO().MousePos.x;
        const auto nearest=std::clamp(std::lround((mx-left)/(right-left)*(maxRpm-minRpm)/250),0L,long(dyno.rpm.size()-1));
        const float pos=px(dyno.rpm[nearest]);
        d->AddLine({pos,top},{pos,bottom},muted);
        for(auto v:{dyno.power[nearest],dyno.torque[nearest]})d->AddCircleFilled({pos,py(v)},4,text);
        ImGui::BeginTooltip();
        ImGui::Text("%.0f rpm    %.1f hp    %.1f Nm    %.1f L/h",dyno.rpm[nearest],dyno.power[nearest],
                    dyno.torque[nearest],dyno.fuel[nearest]);
        if(baseline && size_t(nearest)<baseline->rpm.size())
            ImGui::Text("Change   %+.1f hp    %+.1f Nm",dyno.power[nearest]-baseline->power[nearest],
                        dyno.torque[nearest]-baseline->torque[nearest]);
        ImGui::EndTooltip();
    }
}
}

void Lab::tuning() {
    auto& b=draft;
    const auto base=preset(b.model);
    ImGui::AlignTextToFramePadding();
    ImGui::TextColored(color(gold),"Engine presets");
    ImGui::SameLine();
    ImGui::TextDisabled("Pick an engine, then click Apply & reset");
    if(ImGui::IsItemHovered())ImGui::SetTooltip("Choosing a preset replaces your draft. Save changes in Garage first.");
    ImGui::SameLine(ImGui::GetCursorPosX()+width()-124);
    ImGui::Checkbox("Advanced",&advanced);
    presets(b);
    const auto flags=ImGuiTableFlags_SizingStretchSame|ImGuiTableFlags_PadOuterX|ImGuiTableFlags_BordersInnerV;
    if(ImGui::BeginTable("Settings",2,flags)){
        ImGui::TableNextColumn();
        title("Air, fuel & ignition");
        ImGui::AlignTextToFramePadding();
        ImGui::TextUnformatted("Induction");
        if(ImGui::IsItemHovered())ImGui::SetTooltip("How the engine takes in air. A turbo or supercharger pushes extra air in.");
        ImGui::SameLine(0,std::max(6.f,std::min(165.f,width()*.44f)-ImGui::GetItemRectSize().x));
        ImGui::SetNextItemWidth(-1);
        if(ImGui::BeginCombo("##induction",inductionNames[b.induction])){
            for(int i=0;i<4;++i){
                ImGui::BeginDisabled(i==2 && b.model!=3);
                if(ImGui::Selectable(inductionNames[i],i==b.induction))b.induction=i;
                ImGui::EndDisabled();
            }
            ImGui::EndCombo();
        }
        ImGui::BeginDisabled(!b.induction);
        edit("Boost",b.boost,0,2,"%.2f bar",
             "Extra air pressure supplied by the turbo or supercharger.");
        ImGui::BeginDisabled(b.induction==3);
        edit("Spool time",b.spool,.1f,1.2f,"%.2f s",
             "A shorter time lets the turbo build pressure more quickly.");
        ImGui::EndDisabled();
        ImGui::EndDisabled();
        edit("Fuel multiplier",b.fuel,.7f,1.35f,"%.2f x",
             "1.00 keeps the base fuel amount. Higher values add fuel.");
        edit("Spark offset",b.advance,-6,9,"%+.1f°",
             "Positive values fire the spark earlier. Negative values fire it later.");
        edit("Idle speed",b.idle,700,1200,"%.0f rpm",
             "The target speed when you let go of the throttle.");
        edit("Rev limiter",b.limit,4500,9500,"%.0f rpm",
             "The engine cuts power near this speed to keep revs down.");
        edit("Cooling capacity",b.cooling,.25f,2,"%.2f x",
             "Higher values let the cooling system remove more heat.");
        ImGui::Checkbox("Enable damage",&b.damage);
        ImGui::SameLine();
        ImGui::TextDisabled("Reset repairs the engine");
        ImGui::TableNextColumn();
        title("Camshafts & exhaust");
        auto pair=[](const char* a,const char* b,auto first,auto second){
            const float half=std::floor((width()-ImGui::GetStyle().ItemSpacing.x)/2);
            if(ImGui::Button(a,{half,30}))first();
            ImGui::SameLine();
            if(ImGui::Button(b,{half,30}))second();
        };
        pair("Stock cams","High lift",[&]{b.lift=base.lift;b.cam=0;},[&]{b.lift=12;b.cam=8;});
        liftGraph(b);
        pair("Street exhaust","Open exhaust",[&]{b.pipe=1.8;b.diameter=65;b.muffler=.72;},
             [&]{b.pipe=.85;b.diameter=88;b.muffler=.08;});
        edit("Pipe length",b.pipe,.45f,3,"%.2f m",
             "The distance exhaust pulses travel along the pipe. Try changing it and listen.");
        edit("Pipe diameter",b.diameter,40,115,"%.1f mm",
             "The width of the exhaust pipe. Wider pipes reduce flow restriction.");
        edit("Muffler",b.muffler,0,1, "%.2f",
             "Higher values quiet the exhaust.");
        if(advanced){
            ImGui::TableNextColumn();
            title("Short block");
            edit("Bore",b.bore,float(base.bore-2),float(base.bore+3),"%.2f mm",
                 "The width of each cylinder.");
            edit("Stroke",b.stroke,float(base.stroke-6),float(base.stroke+7),"%.2f mm",
                 "How far the piston travels from top to bottom.");
            edit("Connecting rod",b.rod,float(base.rod-6),float(base.rod+6),"%.2f mm",
                 "The distance between the piston pin and the crank pin.");
            edit("Compression",b.compression,7,13,"%.2f : 1",
                 "The ratio of the largest cylinder volume to the smallest.");
            edit("Inertia",b.inertia,.15f,.9f,"%.2f kg m²",
                 "A higher value makes the engine speed change more slowly.");
            ImGui::TableNextColumn();
            title("Cylinder heads");
            edit("Valve diameter",b.valve,24,b.model==1?42.f:32.f,"%.1f mm",
                 "The width of a valve head.");
            edit("Valve lift",b.lift,6,13,"%.1f mm",
                 "How far the valve opens.");
            edit("Intake phase",b.cam,-18,18,"%+.1f°",
                 "Shifts when the intake valves open and close.");
            ImGui::TableNextColumn();
            map("Fuel multiplier",b.fuelMap,.8f,1.2f);
            ImGui::TableNextColumn();
            map("Spark advance offset (degrees)",b.timingMap,-5,5);
        }
        ImGui::EndTable();
    }
    if(!advanced)return;
    title("Firing order");
    ImGui::TextDisabled("Select a cylinder to swap with the next one. The last swaps with the first.");
    for(int i=0;i<b.count();++i){
        if(i%8)ImGui::SameLine();
        ImGui::PushID(i);
        if(ImGui::Button(std::to_string(b.order[i]).c_str(),{46,28}))
            std::swap(b.order[i],b.order[(i+1)%b.count()]);
        ImGui::PopID();
    }
    if(b.induction){
        title("Boost duty");
        edit("Low rpm",b.boostMap[0],0,1);
        edit("Middle rpm",b.boostMap[1],0,1);
        edit("High rpm",b.boostMap[2],0,1);
    }
}

void Lab::garage() {
    title("Save a build");
    ImGui::Text("Draft   %s",draft.name());
    ImGui::InputText("Build name",filename,sizeof(filename));
    ImGui::TextDisabled("Use 1 to 48 letters, numbers, spaces, hyphens or underscores.");
    auto saveAs=[&](bool replace){
        auto file=localFile(filename);
        if(replace && !fs::exists(file))throw std::runtime_error("No build with this name. Choose Save new.");
        if(!replace && fs::exists(file))throw std::runtime_error("Name exists. Choose a new name or use Replace.");
        saveBuild(file,draft,replace?SaveMode::replace:SaveMode::create);
        selected=filename;
        message("Saved "+selected);
    };
    if(ImGui::Button("Save new / duplicate"))saveAs(false);
    ImGui::SameLine();
    if(ImGui::Button("Replace"))ImGui::OpenPopup("Replace saved build?");
    ImGui::SameLine();
    if(ImGui::Button("Import file")) {
        auto file=selectFile(false);
        if(!file.empty()){draft=loadBuild(file);message("Imported to draft. Apply to run.");}
    }
    ImGui::SameLine();
    if(ImGui::Button("Export draft")){
        auto file=selectFile(true);
        if(!file.empty()){saveBuild(file,draft,SaveMode::replace);message("Exported.");}
    }
    if(ImGui::BeginPopupModal("Replace saved build?",nullptr,ImGuiWindowFlags_AlwaysAutoResize)){
        ImGui::TextUnformatted(filename);
        if(ImGui::Button("Confirm replace")){
            try{saveAs(true);}catch(const std::exception& e){message(e.what(),true);}
            ImGui::CloseCurrentPopup();
        }
        ImGui::SameLine();if(ImGui::Button("Cancel"))ImGui::CloseCurrentPopup();
        ImGui::EndPopup();
    }
    title("Local builds");
    ImGui::TextDisabled("Select a file, then load it into the draft. Save with a new name to duplicate.");
    bool found=false, unsupported=false;
    for(auto& entry:fs::directory_iterator(garageFolder())){
        if(!buildFile(entry.path()) || !entry.is_regular_file())continue;
        const auto stem=entry.path().stem().u8string();
        const std::string name(stem.begin(),stem.end());
        try { validateLocalName(name); }
        catch(const std::runtime_error&) {unsupported=true;continue;}
        found=true;
        if(ImGui::Selectable(name.c_str(),name==selected)){
            selected=name;
            std::snprintf(filename,sizeof(filename),"%s",name.c_str());
        }
    }
    if(unsupported)ImGui::TextWrapped("Some files have unsupported local names. Choose Import file to open them.");
    else if(!found)ImGui::TextWrapped("Your garage is empty. Save this draft or import a .piston file to get started.");
    if(selected.empty())return;
    if(ImGui::Button("Load draft")){
        draft=loadBuild(localFile(selected));message("Loaded. Apply to run.");
    }
    ImGui::SameLine();
    if(ImGui::Button("Rename to build name")){
        auto target=localFile(filename);
        if(fs::exists(target))throw std::runtime_error("Name already exists");
        moveBuild(localFile(selected),target);selected=filename;message("Renamed to "+selected);
    }
    ImGui::SameLine();
    if(ImGui::Button("Archive"))ImGui::OpenPopup("Archive this build?");
    if(ImGui::BeginPopupModal("Archive this build?",nullptr,ImGuiWindowFlags_AlwaysAutoResize)){
        ImGui::TextUnformatted(selected.c_str());
        if(ImGui::Button("Archive file")){
            try {
                auto from=localFile(selected);
                auto to=from;to+=L".bak";
                if(fs::exists(to))throw std::runtime_error("Backup exists. Rename first.");
                moveBuild(from,to);selected.clear();message("Archived as .piston.bak");
            }catch(const std::exception& e){message(e.what(),true);}
            ImGui::CloseCurrentPopup();
        }
        ImGui::SameLine();if(ImGui::Button("Cancel"))ImGui::CloseCurrentPopup();
        ImGui::EndPopup();
    }
}


void Lab::dynoPanel(const Build& build) {
    if(primary(dyno.running?"Stop sweep":"Start sweep",135)){
        if(dyno.running)dyno.running=false;
        else {
            if(complete)previous=dyno;
            complete=false;
            dyno.start(build);
            status.clear();
        }
    }
    ImGui::SameLine();
    ImGui::BeginDisabled(dyno.rpm.empty() || dyno.running);
    const bool save=ImGui::Button("Save CSV",{110,32});
    ImGui::EndDisabled();
    if(save){
        const auto file=garageFolder()/("dyno-"+std::to_string(std::chrono::system_clock::now().time_since_epoch().count())+".csv");
        dyno.save(file);
        message("Saved "+file.filename().string()+" in the local garage.");
    }
    if(dyno.running){
        dyno.step();
        complete=!dyno.running && !dyno.engine.read().failure;
    }
    ImGui::SameLine();
    const auto& run=dyno.engine.read();
    if(dyno.rpm.empty() && !run.failure)ImGui::TextDisabled("Full throttle   /   Active engine   /   250 rpm steps");
    else ImGui::TextColored(color(run.failure?red:complete?mint:gold),"%s   /   %s",run.build.name(),
                           run.failure?"Failed":complete?"Complete":dyno.running?"Running":"Stopped early");
    if(dyno.rpm.empty()){
        title("Engine dynamometer");
        ImGui::TextWrapped("Start a sweep to measure the active engine. Apply your draft before testing any changes.");
        ImGui::TextWrapped("The last complete sweep stays available for comparison. This test runs separately from the live engine.");
        return;
    }
    auto peak=[](const std::vector<float>& values){return std::max_element(values.begin(),values.end());};
    auto best=[&](int i,const char* name,const std::vector<float>& values,const char* unit,ImU32 accent){
        char buf[72];
        const auto it=peak(values);
        std::snprintf(buf,sizeof(buf),"%.1f %s   /   %.0f rpm",*it,unit,dyno.rpm[it-values.begin()]);
        metric(i,3,name,buf,accent);
    };
    best(0,complete?"Peak power":"Highest power so far",dyno.power,"hp",gold);
    best(1,complete?"Peak torque":"Highest torque so far",dyno.torque,"Nm",mint);
    readout(2,3,"Last sample","%.0f rpm",dyno.rpm.back());
    if(!previous.rpm.empty()){
        ImGui::Checkbox("Previous sweep",&overlay);
        ImGui::SameLine();
        ImGui::TextDisabled("%s",previous.engine.read().build.name());
        if(complete){
            ImGui::SameLine();
            ImGui::Text("Peak change   %+.1f hp    %+.1f Nm",*peak(dyno.power)-*peak(previous.power),
                        *peak(dyno.torque)-*peak(previous.torque));
        }
    }
    plot(dyno,overlay && !previous.rpm.empty()?&previous:nullptr);
    ImGui::TextDisabled("Hover over the curves to inspect each rpm sample.");
    ImGui::Text("Last sample    %.1f hp    %.1f Nm    %.1f L/h    %.2f bar boost",dyno.power.back(),
                dyno.torque.back(),dyno.fuel.back(),run.boost);
    ImGui::TextDisabled("Block %.1f °C    Oil %.1f °C    Coolant %.1f °C    Exhaust %.0f °C",run.block,run.oil,run.coolant,run.exhaust);
    if(ImGui::BeginTable("Samples",4,ImGuiTableFlags_RowBg)){
        for(auto h:{"Speed (rpm)","Torque (Nm)","Power (hp)","Fuel (L/h)"})ImGui::TableSetupColumn(h);
        ImGui::TableHeadersRow();
        for(size_t i=0;i<dyno.rpm.size();++i)
            for(auto v:{dyno.rpm[i],dyno.torque[i],dyno.power[i],dyno.fuel[i]}) {
                ImGui::TableNextColumn();ImGui::Text("%.1f",v);
            }
        ImGui::EndTable();
    }
}

void Lab::vehiclePanel(const Build& b) {
    auto& car=test.car;
    auto& driving=test.driving;
    const auto& road=test.road;
    if(primary(road.read().tick?"Restart test":"Launch",126))test.launch(b);
    ImGui::SameLine();
    ImGui::BeginDisabled(!road.read().tick);
    if(ImGui::Button(driving?"Pause":"Resume",{95,32}))driving=!driving;
    ImGui::EndDisabled();
    ImGui::SameLine();
    ImGui::Checkbox("Automatic",&car.automatic);
    if(!car.automatic){
        ImGui::SameLine();
        if(ImGui::Button("Gear -"))car.change(car.gear-1);
        ImGui::SameLine();
        if(ImGui::Button("Gear +"))car.change(car.gear+1);
        edit("Clutch engagement",car.clutch,0,1);
    }
    test.update(ImGui::GetIO().DeltaTime,pedal,brake);
    readout(0,4,"Speed","%.1f km/h",car.velocity*3.6,mint);
    const char* gears[]={"Reverse","Neutral","1","2","3","4","5","6"};
    metric(1,4,car.shift>0?"Shifting":"Gear",gears[car.gear+1],gold);
    readout(2,4,"Distance","%.1f m",car.distance);
    readout(3,4,"Elapsed","%.2f s",car.time);
    auto split=[](int i,const char* name,double seconds){
        if(seconds>0)readout(i,4,name,"%.2f s",seconds,mint);
        else metric(i,4,name,"Pending",muted);
    };
    split(0,"0 - 60 mph",car.mph60);
    split(1,"0 - 100 km/h",car.km100);
    split(2,"0 - 200 km/h",car.km200);
    split(3,"Quarter mile",car.quarter);
    if(car.quarter)ImGui::Text("Quarter-mile speed   %.1f km/h",car.trap);
    ImGui::Text("Peak %.1f km/h     Acceleration %.2f m/s²     Wheel slip %.2f",car.peak*3.6,car.acceleration,car.slip);
    ImGui::Text("Wheel torque %.0f Nm     Wheel power %.1f hp",car.wheelTorque,car.wheelTorque*car.velocity/car.radius/745.7);
    auto testControl=[](const char* name,float& setting){
        float percent=setting*100;
        if(ImGui::SliderFloat(name,&percent,0,100,"%.0f%%",ImGuiSliderFlags_AlwaysClamp))
            setting=percent/100;
        if(ImGui::IsItemHovered())ImGui::SetTooltip("This setting only affects the vehicle test.");
    };
    testControl("Test throttle",pedal);
    testControl("Test brake",brake);
    if(road.read().tick)meters(road.read());
    else ImGui::TextDisabled("Launch runs a separate test of the active engine. Leaving this tab pauses the test.");
    if(ImGui::BeginTable("Road setup",2,ImGuiTableFlags_BordersInnerV|ImGuiTableFlags_SizingStretchSame)){
        ImGui::TableNextColumn();
        title("Vehicle");
        edit("Mass",car.mass,600,3500,"%.0f kg");
        edit("Tire radius",car.radius,.23f,.45f,"%.3f m");
        edit("Grip",car.grip,.3f,2);
        edit("Drag coefficient",car.drag,.15f,.9f);
        edit("Frontal area",car.area,1.2f,4,"%.2f m²");
        edit("Rolling resistance",car.rolling,.005f,.05f,"%.3f");
        edit("Efficiency",car.efficiency,.65f,1);
        edit("Shift time",car.shiftTime,.04f,.9f,"%.2f s");
        ImGui::TableNextColumn();
        title("Transmission");
        edit("Final drive",car.finalDrive,2,6);
        for(int i=0;i<6;++i)edit(("Gear "+std::to_string(i+1)).c_str(),car.ratios[i],.45f,5);
        ImGui::EndTable();
    }
}


namespace {
void health(const Snapshot& s) {
    title("Live engine");
    readout(0,4,"Engine speed","%.0f rpm",s.rpm,mint);
    readout(1,4,"Shaft power","%.1f hp",s.hp);
    readout(2,4,"Shaft torque","%.1f Nm",s.shaftTorque);
    readout(3,4,"Boost","%.2f bar",s.boost);
    title("Temperatures");
    readout(0,4,"Block","%.1f °C",s.block);
    readout(1,4,"Coolant","%.1f °C",s.coolant);
    readout(2,4,"Oil","%.1f °C",s.oil);
    readout(3,4,"Exhaust","%.0f °C",s.exhaust);
    ImGui::Text("Charge %.1f °C     Turbo %.1f °C     Oil pressure %.1f bar     Fuel %.1f L/h",s.charge,s.turboTemp,s.oilPressure,s.fuelRate);
    title("Engine condition");
    const char* failures[]={"Operational","Piston / knock","Overheating / seizure","Bearing / oil","Valvetrain / overspeed","Head gasket","Turbo overheating"};
    ImGui::TextColored(color(s.failure?red:s.stress>0?gold:mint),"%s",failures[s.failure]);
    ImGui::SameLine();
    ImGui::Text("   Knock index %.2f    Stress %.2f    Damage %s",s.knock,s.stress,s.build.damage?"enabled":"disabled");
    if(s.build.damage){
        char buf[64];
        std::snprintf(buf,sizeof(buf),"Accumulated wear    %.1f%%",s.wear*100);
        ImGui::ProgressBar(float(s.wear),{-1,25},buf);
    }
    ImGui::TextWrapped("The model estimates failures using stress thresholds. Reset repairs the active engine. Garage files save settings only.");
}
void mixer(Audio* audio,const Snapshot& s) {
    title("Stereo mixer");
    if(!audio || !audio->device)ImGui::TextColored(color(gold),"No audio device in this session.");
    else ImGui::TextColored(color(mint),"48 kHz    /    Stereo    /    %u buffer interruptions",audio->gaps);
    if(!audio)ImGui::TextDisabled("Open the interactive workbench to hear the mix.");
    else if(!audio->device)ImGui::TextWrapped("Check your Windows playback device and reopen the app.");
    else if(s.paused || !s.rpm)ImGui::TextDisabled("Return to the engine to start or resume playback.");
    else ImGui::Text("%.0f rpm    /    Live engine",s.rpm);
    Mix fallback;
    auto& m=audio?audio->mix:fallback;
    ImGui::BeginDisabled(!audio || !audio->device);
    auto slider=[](const char* name,float& value){
        float percent=value*100;
        if(ImGui::SliderFloat(name,&percent,0,100,"%.0f%%",ImGuiSliderFlags_AlwaysClamp))
            value=percent*.01f;
    };
    slider("Master volume",m.volume);
    ImGui::SliderFloat("Stereo balance", &m.pan,-1,1,"%.2f",ImGuiSliderFlags_AlwaysClamp);
    title("Sources");
    slider("Exhaust",m.exhaust);
    slider("Intake",m.intake);
    slider("Mechanics",m.mechanical);
    slider("Compressor",m.whine);
    if(ImGui::Button("Reset mix"))m=Mix{};
    ImGui::EndDisabled();
    ImGui::TextWrapped("Mixer controls affect the live engine. The dyno and vehicle simulations run separately.");
}
}

bool Lab::draw(Simulation& sim,Audio* audio,View& view) {
    bool changed=false;
    if(tab!=view.tool-1){tab=view.tool-1;status.clear();}
    const auto& s=sim.read();
    const auto [w,h]=ImGui::GetIO().DisplaySize;
    const float pad=w<950?16.f:26.f;
    const float gap=h>=900?10.f:6.f;
    ImGui::SetNextWindowPos({0,0});
    ImGui::SetNextWindowSize({w,h});
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding,{pad,0});
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding,{8,5});
    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding,4);
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing,{10,gap});
    ImGui::PushStyleVar(ImGuiStyleVar_CellPadding,{w<950?6.f:14.f,4});
    ImGui::PushStyleColor(ImGuiCol_WindowBg,IM_COL32(18,24,32,255));
    ImGui::PushStyleColor(ImGuiCol_Text,text);
    ImGui::PushStyleColor(ImGuiCol_TextDisabled,muted);
    ImGui::PushStyleColor(ImGuiCol_Border,line);
    ImGui::PushStyleColor(ImGuiCol_Separator,line);
    ImGui::PushStyleColor(ImGuiCol_Button,IM_COL32(48,63,82,255));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered,IM_COL32(64,85,109,255));
    ImGui::PushStyleColor(ImGuiCol_ButtonActive,IM_COL32(80,101,125,255));
    ImGui::PushStyleColor(ImGuiCol_FrameBg,IM_COL32(34,46,61,255));
    ImGui::PushStyleColor(ImGuiCol_SliderGrab,IM_COL32(156,100,39,255));
    ImGui::PushStyleColor(ImGuiCol_SliderGrabActive,gold);
    ImGui::PushStyleColor(ImGuiCol_CheckMark,gold);
    ImGui::Begin("Engine Lab",nullptr,ImGuiWindowFlags_NoDecoration|ImGuiWindowFlags_NoMove|ImGuiWindowFlags_NoSavedSettings);
    auto d=ImGui::GetWindowDrawList();
    d->AddRectFilled({0,0},{w,102},ink);
    for(int i=0;i<3;++i)d->AddLine({pad+10*i,40},{pad+8+10*i,18},gold,5);
    label(pad+46,29,text,"PistonWorks",25);
    label(w-pad-160,30,mint,s.build.name(),18,1);
    ImGui::SetCursorPos({w-pad-138,13});
    if(ImGui::Button("Back to engine",{138,32}))view.lab=false;
    constexpr const char* titles[]{"Change engine","Tune engine","Power test","Acceleration test","My garage","Engine health","Sound mixer"};
    constexpr const char* tips[]{"Pick a car to reset the engine. Press S to start.",
        "Edit a draft, then apply it to the engine.",
        "Measure power at different engine speeds.",
        "Time a separate straight-line run.",
        "Save a build or open it for editing.",
        "Check temperatures, wear and warnings.",
        "Adjust volume and engine sounds."};
    label(pad,78,gold,titles[view.tool],21);
    label(pad+206,78,muted,tips[view.tool],17);
    d->AddLine({0,102},{w,102},line);
    int selectedModel=-1;

    ImGui::SetCursorPos({pad,113});
    ImGui::PushID(tab);
    ImGui::BeginChild("Content",{w-2*pad,h-182});
    ImGui::PushItemWidth(width()*.62f);
    try {
        if(tab<0){
            const bool studio=s.build.studio;
            constexpr const char* studioCars[]{"Nissan GT-R","Corvette LS7","Aventador SVJ"};
            constexpr const char* studioSpecs[]{"3.8 L   /   Twin turbo","7.0 L   /   Street cam","6.5 L   /   Naturally aspirated"};
            constexpr const char* cars[]{"Nissan GT-R","Corvette","Aventador","Chiron Super Sport"};
            constexpr const char* specs[]{"3.8 L V6    /    Twin turbo","7.0 L V8    /    Twin turbo",
                "6.5 L V12    /    Naturally aspirated","8.0 L W16    /    Quad turbo"};
            const float cw=std::floor(studio?(width()-24)/3:(width()-12)*.5f);
            const float ch=studio?std::min(486.f,h-226):std::min(242.f,(h-214)*.5f);
            if(studio)ImGui::SetCursorPosY((h-182-ch)*.5f);
            for(int m=0;m<(studio?3:4);++m){
                if(studio?m>0:m%2)ImGui::SameLine();
                const auto [x,y]=ImGui::GetCursorScreenPos();
                ImGui::PushID(m);
                if(ImGui::InvisibleButton("Choose",{cw,ch}))selectedModel=m;
                const auto hover=ImGui::IsItemHovered();
                auto* card=ImGui::GetWindowDrawList();
                const auto accent=m==s.build.model?mint:gold;
                card->AddRectFilled({x,y},{x+cw,y+ch},hover?line:panel,12);
                card->AddRect({x,y},{x+cw,y+ch},hover?gold:line,12);
                const auto b=studio?studioPreset(m):preset(m);
                if(studio){
                    label(x+20,y+26,accent,m==0?"V6":m==1?"V8":"V12",22);
                    const float size=std::min(cw*.31f,ch*.22f);
                    const float cx=x+cw*.5f,cy=y+(ch-56)*.5f;
                    const float span=size*.88f;
                    // Three-quarter illustration of both banks. Sample the
                    // crank geometry at a fixed angle so each card is stable.
                    for(int j=b.count()-1;j>=0;--j){
                        const float offset=float(j/2)/(b.count()/2-1)-.5f;
                        const float px=cx+span*offset,py=cy+size*(.61f-.41f*offset);
                        const float angle=float(b.bank(j)*vr::rad);
                        const auto pose=b.motion(b.phase(78,j));
                        auto project=[&](float a,float u){
                            return ImVec2{px+size*(a*std::cos(angle)-u*std::sin(angle)),
                                          py-size*(a*std::sin(angle)+u*std::cos(angle))};
                        };
                        const float scale=1.f/float(.001*b.deck());
                        const auto pin=project(float(pose.pinX)*scale,float(pose.pinY)*scale);
                        const float wrist=float(pose.wrist)*scale;
                        const auto color= j<2 ? text : muted;
                        card->AddLine({px,py},pin,ink,size*.17f);
                        card->AddLine(pin,project(0,wrist),ink,size*.15f);
                        card->AddLine(pin,project(0,wrist),color,size*.07f);
                        card->AddCircleFilled(pin,size*.09f,accent);
                        card->AddCircleFilled(pin,size*.045f,ink);
                        card->AddQuadFilled(project(-.12f,wrist-.09f),project(.12f,wrist-.09f),
                            project(.12f,wrist+.13f),project(-.12f,wrist+.13f),color);
                        card->AddLine(project(-.12f,wrist+.07f),project(.12f,wrist+.07f),ink,2);
                        card->AddLine(project(-.12f,wrist+.14f),project(.12f,wrist+.14f),accent,3);
                    }
                    card->AddLine({x+20,y+ch-115},{x+cw-20,y+ch-115},muted);
                }else
                for(int j=0;j<b.count();++j){
                    const float px=x+24+18.f*(j/b.banks()),py=y+20+12.f*b.row(j);
                    card->AddCircleFilled({px,py},4,accent,16);
                }
                label(x+20,y+ch-83,text,studio?studioCars[m]:cars[m],25);
                label(x+20,y+ch-44,muted,studio?studioSpecs[m]:specs[m],17);
                label(x+cw-20,y+26,accent,m==s.build.model?"Current":"Select",16,1);
                ImGui::PopID();
            }
        } else if(tab==0){
            tuning();
            compareSettings(s.build,draft);
        }
        else if(tab==1)dynoPanel(s.build);
        else if(tab==2)vehiclePanel(s.build);
        else if(tab==3)garage();
        else if(tab==4)health(s);
        else mixer(audio,s);
    } catch(const std::exception& e){message(e.what(),true);}
    ImGui::PopItemWidth();
    ImGui::EndChild();
    ImGui::PopID();

    const float foot=h-59;
    d->AddRectFilled({0,foot},{w,h},ink);
    d->AddLine({0,foot},{w,foot},line);
    const bool editing=tab==0 || tab==3;
    if(tab==0 && ImGui::IsMouseClicked(0) && ImGui::GetMousePos().y<foot)status.clear();
    const float end=w-pad-(editing?289:0);
    if(tab<0)label(pad,foot+29,muted,s.build.studio?"Select an engine, then press S to start.":"Choosing a car replaces the tuning draft. Save changes in My garage first.");
    else if(status.empty()){
        char buf[120];
        if(editing)std::snprintf(buf,sizeof(buf),"Draft    /    %s    /    %.2f L",draft.name(),draft.volume());
        else std::snprintf(buf,sizeof(buf),"Active engine    /    %s    /    %.0f rpm",s.build.name(),s.rpm);
        label(pad,foot+29,muted,buf);
    }else{
        ImGui::SetCursorPos({pad,foot+16});
        ImGui::PushStyleColor(ImGuiCol_Text,problem?red:mint);
        const float avail=end-pad;
        const bool clipped=ImGui::CalcTextSize(status.c_str()).x>avail;
        d->PushClipRect({pad,foot},{end-(clipped?22:0),h},true);
        ImGui::TextUnformatted(status.c_str());
        d->PopClipRect();
        if(clipped){
            label(end-19,foot+27,muted,"...");
            if(ImGui::IsMouseHoveringRect({pad,foot},{end,h})){
                ImGui::BeginTooltip();
                ImGui::PushTextWrapPos(475);
                ImGui::TextUnformatted(status.c_str());
                ImGui::PopTextWrapPos();
                ImGui::EndTooltip();
            }
        }
        ImGui::PopStyleColor();
    }
    if(editing){
        ImGui::SetCursorPos({w-pad-272,foot+13});
        if(ImGui::Button("Revert draft",{109,32})){
            draft=s.build;
            message("Restored active settings.");
        }
        ImGui::SameLine();
    }
    if(selectedModel>=0 || (editing && primary("Apply & reset",153))){
            if(selectedModel>=0)draft=s.build.studio?studioPreset(selectedModel):preset(selectedModel);
            try{
                draft.validate();
                sim=Simulation(draft);
                changed=true;
                view.lab=false;
                test.driving=false;
                test.car.reset();
                test.road=Simulation(draft);
                dyno.running=false;
                if(complete)previous=dyno;
                dyno=Dyno{};
                complete=false;
                status.clear();
            }catch(const std::exception& e){message(e.what(),true);}
    }
    ImGui::End();
    ImGui::PopStyleColor(12);
    ImGui::PopStyleVar(5);
    return changed;
}
}
