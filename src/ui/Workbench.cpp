#include "ui/Workbench.h"
#include <imgui.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>

namespace pw {
namespace {
constexpr auto amber = IM_COL32(255,147,61,255);
constexpr auto white = IM_COL32(236,240,245,255);
constexpr auto muted = IM_COL32(157,172,189,255);
constexpr auto line = IM_COL32(48,54,63,255);
constexpr auto panel = IM_COL32(27,31,37,255);
constexpr auto ink = IM_COL32(14,18,24,255);
constexpr auto mint = IM_COL32(94,223,183,255);
constexpr auto red = IM_COL32(255,112,86,255);
constexpr auto blue = IM_COL32(113,185,249,255);
using Input = std::optional<Action>;

void label(ImFont* font,float x,float y,ImU32 color,const char* text,float anchor=0) {
    const auto size=font->CalcTextSizeA(font->FontSize,10000,0,text);
    ImGui::GetWindowDrawList()->AddText(font,font->FontSize,
        {x-anchor*size.x,y-size.y*.5f},color,text);
}

bool button(float x,float y,float width,float height,const char* name,
            ImU32 bg=line,ImU32 text=white,bool enabled=true) {
    ImGui::SetCursorScreenPos({x,y});
    ImGui::BeginDisabled(!enabled);
    ImGui::PushStyleColor(ImGuiCol_Button,bg);
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered,bg==amber || bg==mint ?
        IM_COL32(255,209,132,255) : IM_COL32(70,87,106,255));
    ImGui::PushStyleColor(ImGuiCol_ButtonActive,muted);
    ImGui::PushStyleColor(ImGuiCol_Text,text);
    bool clicked=ImGui::Button(name,{width,height});
    ImGui::PopStyleColor(4);
    ImGui::EndDisabled();
    return clicked;
}

bool slider(float x,float y,float width,const char* name,float& value,float max,const char* format) {
    ImGui::SetCursorScreenPos({x,y});
    ImGui::SetNextItemWidth(width);
    return ImGui::SliderFloat(name,&value,0,max,format,ImGuiSliderFlags_AlwaysClamp);
}

const char* status(const Snapshot& s) {
    if(s.failure)return "FAILED";
    if(s.stress>0)return "WARNING";
    if (s.paused) return "PAUSED";
    if (s.starter) return "CRANKING";
    if (s.stalled) return "STALLED";
    if (s.limiting) return "LIMITER";
    if (!s.ignition) return s.rpm>0 ? "COASTING" : "OFF";
    if (s.rpm==0) return "READY";
    return "RUNNING";
}

void header(const Snapshot& s,View& v,Fonts f,float w,bool& loadPanel) {
    auto* d=ImGui::GetWindowDrawList();
    d->AddRectFilled({0,0},{w,66},ink);
    for(int i=0;i<3;++i) {
        float x=27.f+10*i;
        d->AddLine({x,44},{x+8,22},amber,6);
    }
    label(f.title,72,32,white,"PistonWorks");
    const auto color=s.failure || s.stress>0 || s.stalled || s.limiting ? red : s.paused || s.starter ? amber :
                     s.ignition ? mint : muted;
    d->AddRectFilled({207,18},{319,48},panel,15);
    d->AddCircleFilled({222,33},4,color);
    label(f.small,236,33,color,status(s));
    auto tool=[&](int page){v.tool=page;v.lab=true;v.parts=loadPanel=false;};
    if(button(w-268,15,144,36,"Change engine"))tool(0);
    if(button(w-114,15,90,36,"More   +"))ImGui::OpenPopup("Tools");
    ImGui::SetNextWindowPos({w-264,57});
    ImGui::PushStyleColor(ImGuiCol_PopupBg,panel);
    ImGui::PushStyleColor(ImGuiCol_HeaderHovered,line);
    if(ImGui::BeginPopup("Tools")){
        auto item=[](const char* name){return ImGui::Selectable(name,false,0,{224,32});};
        if(item(v.show3D?"See cylinders":"Show 3D engine")){v.show3D=!v.show3D;v.parts=loadPanel=false;}
        if(item("Show or hide parts")){v.parts=v.show3D=true;loadPanel=false;}
        if(s.build.studio){
            if(item(v.waveform?"Hide waveform":"Show waveform"))v.waveform=!v.waveform;
            if(item("Sound mixer"))tool(6);
        }else{
            if(item("Brake load")){loadPanel=true;v.parts=false;}
            ImGui::Separator();
            constexpr const char* tools[]{"Tune engine","Power test","Acceleration test","My garage","Engine health","Sound mixer"};
            for(int i=0;i<6;++i)if(item(tools[i]))tool(i+1);
        }
        ImGui::EndPopup();
    }
    ImGui::PopStyleColor(2);
    d->AddLine({0,65},{w,65},line);
}

void viewport(View& v,Fonts f,const Snapshot& s) {
    auto* d=ImGui::GetWindowDrawList();
    const float right=v.x+v.width, bottom=v.y+v.height;
    ImGui::SetCursorScreenPos({v.x,v.y});
    ImGui::InvisibleButton("orbit",{v.width,v.height},
        ImGuiButtonFlags_MouseButtonLeft | ImGuiButtonFlags_MouseButtonRight);
    auto& io=ImGui::GetIO();
    if (ImGui::IsItemHovered()) {
        if (!ImGui::IsKeyDown(ImGuiKey_Space)) v.camera.zoom(io.MouseWheel);
        if (ImGui::IsMouseDoubleClicked(0)) v.camera={};
    }
    if (ImGui::IsItemActive()) {
        if (ImGui::IsMouseDragging(0)) v.camera.orbit(io.MouseDelta.x,io.MouseDelta.y);
        if (ImGui::IsMouseDragging(1))
            v.camera.pan(io.MouseDelta.x,io.MouseDelta.y,std::min(v.width,v.height));
    }
    if (!io.WantTextInput && ImGui::IsKeyPressed(ImGuiKey_F,false)) v.camera={};
    const float pad=v.x+18;
    const bool wide=v.width>640;
    label(wide?f.title:f.body,pad,v.y+24,white,v.build.name());
    char info[80];
    std::snprintf(info,sizeof(info),"%.1f L   %c%d   /   %s",v.build.volume(),v.build.model==3?'W':'V',v.build.count(),
        v.build.induction?inductionNames[v.build.induction]:"Naturally aspirated");
    label(wide?f.small:f.body,right-18,v.y+24,amber,info,1);
    const float top=bottom-67;
    d->AddRectFilled({pad,top},{right-18,bottom-6},IM_COL32(22,26,32,238),12);
    const float cell=(v.width-36)/3;
    auto instrument=[&](int index,const char* title,const char* fmt,double value){
        const float x=pad+cell*index;
        if(index)d->AddLine({x,top+12},{x,top+49},line);
        label(f.small,x+cell*.5f,top+15,muted,title,.5f);
        std::snprintf(info,sizeof(info),fmt,std::abs(value)<.5?0.:value);
        label(f.title,x+cell*.5f,top+40,white,info,.5f);
    };
    instrument(0,"POWER","%.0f hp",s.hp);
    instrument(1,"TORQUE","%.0f Nm",s.shaftTorque);
    instrument(2,"COOLANT","%.0f °C",s.coolant);
    if(v.waveform){
        ImGui::SetCursorScreenPos({pad,top-60});
        ImGui::PushStyleColor(ImGuiCol_PlotLines,amber);
        ImGui::PlotLines("##live",v.samples.data(),int(v.samples.size()),0,nullptr,-.55f,.55f,{cell*3,52});
        ImGui::PopStyleColor();
    }
}

void cylinders(const Snapshot& s,const View& v,Fonts f,std::uint64_t pulses) {
    auto* d=ImGui::GetWindowDrawList();
    const int count=s.build.count();
    const float x=v.x+16, end=v.x+v.width-16, row=(v.height-94)/count;
    const float bottom=v.y+v.height;
    d->AddRectFilled({v.x,v.y},{end+16,bottom},panel,9);
    label(f.body,x,v.y+24,white,"Four-stroke cycle");
    char text[80];
    std::snprintf(text,sizeof(text),"%.1f°   /   %llu sparks",s.angle,static_cast<unsigned long long>(pulses));
    label(f.small,end,v.y+24,muted,text,1);
    const char* strokes[]={"Power","Exhaust","Intake","Compression"};
    const ImU32 colors[]={amber,red,blue,mint};
    const float start=x+36, width=end-start-106;
    for (int i=0;i<count;++i) {
        const auto a=s.build.phase(s.angle,i);
        const auto& c=s.cylinders[i];
        const int stroke=static_cast<int>(vr::strokeAt(a));
        const float y=v.y+51+i*row;
        if(row>=28)d->AddLine({x,y-5},{end,y-5},line);
        std::snprintf(text,sizeof(text),"%02d",i+1);
        label(f.small,x,y+11,c.burning?amber:white,text);
        label(f.small,start,y+10,colors[stroke],strokes[stroke]);
        std::snprintf(text,sizeof(text),"%.0f cc",s.build.motion(a).volume*1e6);
        label(f.small,start+width,y+10,muted,text,1);
        std::snprintf(text,sizeof(text),"%.2f bar",c.pressure/1e5);
        label(f.small,end,y+10,c.burning?amber:white,text,1);
        const float yBar=y+row*.65f;
        if(row<36)continue;
        for (int j=0;j<4;++j) {
            const float l=start+j*width*.25f;
            d->AddRectFilled({l,yBar},{l+width*.25f-2,yBar+4},j==stroke ? colors[j] : line);
        }
        d->AddCircleFilled({start+width*static_cast<float>(a/720),yBar+2},4,white);
        if (row>56) {
            const double lift=std::max(s.build.valveLift(a,true),s.build.valveLift(a,false));
            std::snprintf(text,sizeof(text),"%.1f mm",lift);
            label(f.small,end,yBar+2,muted,text,1);
        }
    }
    std::string order="FIRE ";
    for(int i=0;i<count;++i)order+=" "+std::to_string(s.build.order[i]);
    label(f.small,x,bottom-20,muted,order.c_str());
}

void parts(View& v,Fonts f,float x,float bottom) {
    const float step=std::min(43.f,(bottom-290)/6);
    auto toggle=[&](int index,const char* name,bool& value) {
        ImGui::SetCursorScreenPos({x,139+index*step});
        ImGui::Checkbox(name,&value);
    };
    toggle(0,"Pistons & rings",v.piston);
    toggle(1,"Connecting rods",v.rod);
    toggle(2,"Crankshaft",v.crank);
    toggle(3,"Heads & valvetrain",v.valves);
    toggle(4,"Timing drives",v.timing);
    toggle(5,"Intake & exhaust",v.plumbing);
    const float y=144+6*step;
    label(f.small,x,y+7,muted,"BLOCK OPACITY");
    float opacity=v.sleeve*100;
    if (slider(x,y+22,224,"##opacity",opacity,100,"%.0f%%")) v.sleeve=.01f*opacity;
    label(f.small,x,y+65,muted,"MESH DETAIL");
    const char* levels[]={"Low","Mid","High"};
    for (int i=0;i<3;++i)
        if (button(x+77*i,y+77,70,26,levels[i],line,v.detail==i?amber:white)) v.detail=i;
    if (button(x,bottom-37,224,28,"Reset view")) v.camera={};
}

constexpr ImGuiKey pedalKeys[]{ImGuiKey_Q,ImGuiKey_W,ImGuiKey_E,ImGuiKey_R};
constexpr double positions[]{.01,.10,.20,1.};
constexpr const char* keys[]{"Q","W","E","R"};
constexpr const char* amounts[]{"1%","10%","20%","100%"};

void engineSpeed(const Snapshot& s,Fonts f,float x,float y) {
    auto* d=ImGui::GetWindowDrawList();
    char buf[32];
    std::snprintf(buf,sizeof(buf),"%.0f",s.rpm);
    label(f.digits,x,y+21,s.limiting ? red : white,buf);
    label(f.small,x+224,y+25,muted,"RPM",1);
    for (int i=0;i<35;++i) {
        const float l=x+6.45f*i;
        d->AddRectFilled({l,y+49},{l+4.7f,y+60},
            s.rpm>i*s.build.limit/35 ? (i>=32 ? red : amber) : (i>=32 ? IM_COL32(105,50,47,255) : line),1);
    }
    if(ImGui::IsMouseHoveringRect({x,y},{x+224,y+60}))
        ImGui::SetTooltip("RPM is how many turns the engine makes in a minute.");
}

bool canStart(const Snapshot& s) {
    return !s.failure && !s.paused && !s.starter && s.rpm<480;
}

void startButton(const Snapshot& s,float x,float y,Input& cmd) {
    const bool stop=s.ignition && (s.starter || s.rpm>=480);
    if(s.failure) {
        if(button(x,y,224,38,"Reset to repair",red,ink))cmd=Command::reset;
    } else if(s.paused) {
        if(button(x,y,224,38,"Resume",amber,ink))cmd=Command::toggle;
    } else if(stop) {
        if(button(x,y,224,38,s.starter?"Cancel start":"Stop engine",line,white))cmd=Command::ignition;
    } else if(button(x,y,224,38,s.stalled?"Restart engine":"Start engine",amber,ink,canStart(s))) {
        cmd=Command::starter;
    }
}

void tachometer(const Snapshot& s,Fonts f,float cx,float base,float radius) {
    auto* d=ImGui::GetWindowDrawList();
    const float t=std::clamp(float(s.rpm/s.build.limit),0.f,1.f);
    const auto point=[&](float u,float r){
        const float a=3.14159265f*u;
        return ImVec2{cx-r*std::cos(a),base-r*std::sin(a)};
    };
    // The arc runs from zero to the current build's rev limit.
    for(int i=0;i<61;++i){
        const float u=i/60.f;
        const bool lit=t>0 && u<=t;
        const auto tint=u>=.9f?(lit?red:IM_COL32(115,58,54,255)):(lit?amber:IM_COL32(61,76,92,255));
        d->AddLine(point(u,radius-(i%6?8:13)),point(u,radius),tint,2.5f);
    }
    d->AddCircleFilled(point(t,radius-5),4.2f,s.limiting?red:amber);
    char buf[24];
    std::snprintf(buf,sizeof(buf),"%.0f",s.rpm);
    label(f.digits,cx,base-32,s.limiting?red:white,buf,.5f);
    label(f.small,cx,base-3,muted,"RPM",.5f);
    if(ImGui::IsMouseHoveringRect({cx-radius,base-radius},{cx+radius,base+6}))
        ImGui::SetTooltip("Engine speed in turns per minute. Limit %.0f RPM.",s.build.limit);
}

const char* nextStep(const Snapshot& s,bool fine) {
    if(s.failure)return "Reset to repair the engine.";
    if(s.paused)return "Press P to resume.";
    if(s.stalled)return "Restart clears brake load.";
    if(!s.ignition)return s.rpm>=480?"Waiting for engine to stop":"Press S to start.";
    if(s.starter)return "Starting...";
    if(s.rpm<480)return "Press S to start.";
    if(s.blockedGear)return "Slow down before shifting.";
    if(s.shifting)return "Shifting...";
    if(s.braking)return "Braking";
    if(s.limiting)return s.gear && s.gear<6?"Shift up or let go.":"Rev limit! Let go.";
    if(s.stress>0)return "Engine stress. Ease off.";
    if(fine)return "Release Space to slow down.";
    if(s.gear)return s.throttle>.1?"Up / Down to change gear":"Hold R to accelerate.";
    if(s.throttle>.001)return "Let go to slow down.";
    if(s.load>0)return "Load is slowing the engine.";
    return "Hold W to rev or shift up.";
}

void drive(const Snapshot& s,Fonts f,float x,float bottom,Input& cmd,
           bool fine,bool enabled,int& held,double& drag,bool& brake) {
    auto* d=ImGui::GetWindowDrawList();
    const float extra=std::max(0.f,bottom-484);
    const float gap=std::min(extra*.1f,32.f);
    const float start=186+std::min(extra*.38f,104.f);
    tachometer(s,f,x+112,start-16-gap*.5f,77+std::min(29.f,extra*.18f));
    startButton(s,x,start,cmd);
    label(f.body,x+112,start+55,s.limiting || s.failure || s.blockedGear ? red : mint,nextStep(s,fine),.5f);
    const float bar=start+94+gap;
    label(f.small,x,bar-13,muted,fine?"FINE THROTTLE":"HOLD TO REV");
    char percent[20];
    std::snprintf(percent,sizeof(percent),"%.0f%%",s.throttle*100);
    label(f.small,x+224,bar-13,amber,percent,1);
    ImGui::SetCursorScreenPos({x,bar});
    ImGui::InvisibleButton("##pedal",{224,20});
    if(enabled && ImGui::IsItemActive())
        drag=std::clamp((ImGui::GetIO().MousePos.x-x)/224.f,0.f,1.f);
    if(ImGui::IsItemHovered())ImGui::SetTooltip("Drag to rev. Hold Space and scroll for fine control.");
    d->AddRectFilled({x,bar+6},{x+224,bar+14},line,4);
    if(s.throttle>0)d->AddRectFilled({x,bar+6},{x+float(224*s.throttle),bar+14},amber,4);

    const float row=bar+30+gap*.35f;
    for(int i=0;i<4;++i){
        const float left=x+i*57.f;
        ImGui::SetCursorScreenPos({left,row});
        ImGui::InvisibleButton(keys[i],{53,52});
        if(enabled && ImGui::IsItemActive())held=i;
        const bool down=enabled && held==i;
        const auto fill=down?amber:ImGui::IsItemHovered()?IM_COL32(70,87,106,255):line;
        d->AddRectFilled({left,row},{left+53,row+52},fill,8);
        label(f.body,left+26,row+15,down?ink:white,keys[i],.5f);
        label(f.small,left+26,row+36,down?ink:amber,amounts[i],.5f);
    }

    const float shift=row+82+gap*1.7f;
    if(gap>=13)label(f.body,x+112,row+72,muted,"Space + scroll for fine control",.5f);
    label(f.small,x,shift-14,muted,"GEAR");
    char speed[24];
    std::snprintf(speed,sizeof(speed),"%.0f km/h",std::abs(s.kmh));
    label(f.small,x+224,shift-14,mint,speed,1);
    const bool ready=!s.paused && s.ignition && !s.failure && s.rpm>=480 && !s.starter && !s.shifting;
    if(button(x,shift,72,38,"Down",line,white,ready && s.gear>0))cmd=Command::downshift;
    if(ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))ImGui::SetTooltip("Down arrow lowers the gear.");
    d->AddRectFilled({x+78,shift},{x+146,shift+38},ink,8);
    const char* gears[]{"N","1","2","3","4","5","6"};
    label(f.title,x+112,shift+18,amber,gears[s.gear],.5f);
    if(button(x+152,shift,72,38,"Up",ready && !s.gear?amber:line,ready && !s.gear?ink:white,ready && s.gear<6))
        cmd=Command::upshift;
    if(ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled|ImGuiHoveredFlags_DelayNormal))
        ImGui::SetTooltip("%s",s.ignition?"Up arrow raises the gear.":"Start the engine first.");
    const float last=shift+46+gap*.4f;
    if(button(x,last,109,32,"Neutral   N",line,s.gear?white:mint))cmd=Command::neutral;
    button(x+115,last,109,32,"Brake   B",s.braking?red:line,s.braking?ink:white);
    brake=brake || ImGui::IsItemActive();
    if(ImGui::IsItemHovered())ImGui::SetTooltip("Hold B or this button to slow the car.");
    if(bottom-last>114){
        d->AddLine({x,last+57},{x+224,last+57},line);
        label(f.body,x,last+79,white,"Use the arrow keys to shift.");
        label(f.body,x,last+101,muted,"The clutch is automatic.");
    }
}

void loadControls(const Snapshot& s,Fonts f,float x,float bottom,Input& cmd) {
    engineSpeed(s,f,x,136);
    startButton(s,x,208,cmd);
    char buf[48];
    label(f.small,x,267,muted,"TORQUE");
    label(f.small,x+122,267,muted,"MANIFOLD");
    std::snprintf(buf,sizeof(buf),"%.1f Nm",s.shaftTorque);
    label(f.body,x,289,white,buf);
    std::snprintf(buf,sizeof(buf),"%.2f bar",s.manifold/1.e5);
    label(f.body,x+122,289,white,buf);
    label(f.small,x,319,muted,"BRAKE LOAD");
    float load=static_cast<float>(s.load);
    ImGui::BeginDisabled(s.gear!=0);
    if(slider(x,330,224,"##load",load,s.build.count()>8?2000.f:1200.f,"%.0f Nm"))
        cmd=Action{Command::load,load};
    label(f.body,x,373,muted,s.gear?"Press N to change load.":"More load slows the engine.");
    if(button(x,392,224,32,"Clear load"))cmd=Action{Command::load,0};
    ImGui::EndDisabled();
    if(bottom>490) {
        label(f.body,x,455,white,"Hold Q, W, E or R to rev.");
        label(f.small,x,477,muted,"Too much load can stall it.");
    }
}

void guide(bool open) {
    if(open)ImGui::OpenPopup("Quick guide");
    if(!ImGui::IsPopupOpen("Quick guide"))return;
    ImGui::PushStyleColor(ImGuiCol_PopupBg,panel);
    ImGui::PushStyleColor(ImGuiCol_TitleBgActive,ink);
    ImGui::PushStyleColor(ImGuiCol_TitleBg,ink);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding,{18,14});
    ImGui::PushStyleVar(ImGuiStyleVar_PopupRounding,8);
    const auto size=ImGui::GetIO().DisplaySize;
    ImGui::SetNextWindowPos({size.x*.5f,size.y*.5f},ImGuiCond_Appearing,{.5f,.5f});
    ImGui::SetNextWindowSize({504,0});
    if(ImGui::BeginPopupModal("Quick guide",nullptr,ImGuiWindowFlags_AlwaysAutoResize|ImGuiWindowFlags_NoSavedSettings)){
        ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing,{10,10});
        auto step=[](const char* name,const char* tip){
            ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(amber),"%s",name);
            ImGui::TextWrapped("%s",tip);
            ImGui::Spacing();
        };
        step("1   Start","Click Start engine or press S. Wait for a steady idle.");
        step("2   Rev","Hold W briefly, then let go. Try Q for less, E for more or R for full power. Hold Space and scroll for fine control.");
        step("3   Drive","Press Up to select first gear, then hold R. Use the Up and Down arrows to shift. The clutch works automatically.");
        step("4   Slow down","Let go of the throttle. Hold B to brake. Press N for neutral to rev without driving.");
        ImGui::Separator();
        ImGui::TextWrapped("Change engine lets you pick a different car. Open More for parts and sound. P pauses. Backspace resets.");
        ImGui::PushStyleColor(ImGuiCol_Button,amber);
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered,IM_COL32(255,209,132,255));
        ImGui::PushStyleColor(ImGuiCol_Text,ink);
        if(ImGui::Button("Got it",{ -1,36 }) || ImGui::IsKeyPressed(ImGuiKey_Escape,false) ||
           (!open && ImGui::IsKeyPressed(ImGuiKey_F1,false)))
            ImGui::CloseCurrentPopup();
        ImGui::PopStyleColor(3);
        ImGui::PopStyleVar();
        ImGui::EndPopup();
    }
    ImGui::PopStyleVar(2);
    ImGui::PopStyleColor(3);
}

void transport(const Snapshot& s,Fonts f,float w,float bottom,bool scene,Input& cmd,bool& help) {
    const float y=bottom+18;
    if(button(24,y,102,38,s.paused?"Resume  P":"Pause  P"))cmd=Command::toggle;
    if(button(136,y,86,38,"Reset"))cmd=Command::reset;
    if(s.paused){
        if(button(232,y,106,38,"Step 1 ms"))cmd=Command::step;
        if(!s.rpm && !s.starter){
            float angle=static_cast<float>(s.angle);
            label(f.body,352,y+19,muted,"Crank");
            if(slider(404,y+7,w-584,"##crank",angle,719.9f,"%.1f°"))cmd=Action{Command::crank,angle};
        }
    } else {
        const char* rate=s.speedPercent==100?"Speed   1x":s.speedPercent==50?"Speed  0.5x":s.speedPercent==25?"Speed 0.25x":"Speed 0.01x";
        if(button(232,y,116,38,rate))ImGui::OpenPopup("Speed");
        ImGui::SetNextWindowPos({232,y-156});
        if(ImGui::BeginPopup("Speed")){
            if(ImGui::Selectable("Normal  1x",false,0,{126,30}))cmd=Command::normal;
            if(ImGui::Selectable("Half  0.5x",false,0,{126,30}))cmd=Command::half;
            if(ImGui::Selectable("Slow  0.25x",false,0,{126,30}))cmd=Command::quarter;
            if(ImGui::Selectable("Inspect  0.01x",false,0,{126,30}))cmd=Command::slow;
            ImGui::EndPopup();
        }
        if(scene)label(f.body,375,y+19,muted,"Drag to rotate     Scroll to zoom");
    }
    if(button(w-156,y,132,38,"Quick guide   F1"))help=true;
}
}

EventBatch WorkbenchInput::apply(Simulation& engine) const {
    if(engine.read().braking!=brake)engine.advance({},Action{Command::brake,brake?1.:0.});
    if(engine.read().throttle!=throttle)engine.advance({},Action{Command::throttle,throttle});
    if(action==Command::starter && canStart(engine.read())){
        if(engine.read().stalled)engine.advance({},Action{Command::load,0});
        if(!engine.read().ignition)engine.advance({},Command::ignition);
    }
    return action ? engine.advance({},action) : EventBatch{};
}

WorkbenchInput Workbench::draw(const Snapshot& s,std::uint64_t pulses,Fonts f,View& view,bool focused) {
    const auto [w,h]=ImGui::GetIO().DisplaySize;
    ImGui::SetNextWindowPos({0,0});
    ImGui::SetNextWindowSize({w,h});
    ImGui::Begin("Workbench",nullptr,ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove |
        ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoBringToFrontOnFocus);
    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding,9.f);
    ImGui::PushStyleColor(ImGuiCol_FrameBg,line);
    ImGui::PushStyleColor(ImGuiCol_FrameBgHovered,IM_COL32(67,81,98,255));
    ImGui::PushStyleColor(ImGuiCol_CheckMark,amber);
    ImGui::PushStyleColor(ImGuiCol_SliderGrab,amber);
    ImGui::PushStyleColor(ImGuiCol_SliderGrabActive,white);
    Input cmd;
    auto& io=ImGui::GetIO();
    const bool blocked=!focused || io.WantTextInput || ImGui::IsPopupOpen(nullptr,ImGuiPopupFlags_AnyPopup);
    bool help=false,brake=!blocked && ImGui::IsKeyDown(ImGuiKey_B);
    int held=-1;
    double drag=-1;
    const bool fine=ImGui::IsKeyDown(ImGuiKey_Space);
    for(int i=0;i<4;++i)if(ImGui::IsKeyDown(pedalKeys[i])){held=i;break;}
    const bool neutral=held<0 && !fine && !ImGui::IsMouseDown(0);
    if(neutral)waitForRelease=false;
    if (!blocked) {
        help=ImGui::IsKeyPressed(ImGuiKey_F1,false);
        if(ImGui::IsKeyPressed(ImGuiKey_UpArrow,false))cmd=Command::upshift;
        if(ImGui::IsKeyPressed(ImGuiKey_DownArrow,false))cmd=Command::downshift;
        if(ImGui::IsKeyPressed(ImGuiKey_N,false))cmd=Command::neutral;
        if (ImGui::IsKeyPressed(ImGuiKey_P,false)) cmd=Command::toggle;
        if (ImGui::IsKeyPressed(ImGuiKey_RightArrow) && s.paused) cmd=Command::step;
        if (ImGui::IsKeyPressed(ImGuiKey_Backspace,false)) cmd=Command::reset;
        if (ImGui::IsKeyPressed(ImGuiKey_I,false)) cmd=Command::ignition;
        if (ImGui::IsKeyPressed(ImGuiKey_S,false) && canStart(s))cmd=Command::starter;
    }
    header(s,view,f,w,loadPanel);
    const float bottom=h-76, left=w-284;
    view.build=s.build;
    view.crankDegrees=s.angle;
    view.firingMask=0;
    for (int i=0;i<s.build.count();++i) if (s.cylinders[i].burning) view.firingMask |= 1<<i;
    view.x=24; view.y=84; view.width=left-40; view.height=bottom-84;
    if (view.show3D) {
        view.x=0; view.y=66; view.width=left; view.height=bottom-60;
        viewport(view,f,s);
        if(!s.paused){
            const double shake=std::clamp((s.gasTorque-s.shaftTorque)*.000033,-.016,.016);
            view.rock+=float((shake-view.rock)*(1-std::exp(-25*io.DeltaTime)));
        }
    }
    else cylinders(s,view,f,pulses);
    ImGui::GetWindowDrawList()->AddRectFilled({left,84},{w-24,bottom},panel,9);
    const float x=left+18;
    if(view.parts || loadPanel){
        if(button(x,95,224,30,"Back to controls",line,mint))view.parts=loadPanel=false;
    }
    const bool enabled=!blocked && !s.paused && !s.failure && s.ignition && !waitForRelease;
    if(view.parts)parts(view,f,x,bottom);
    else if(loadPanel)loadControls(s,f,x,bottom,cmd);
    else drive(s,f,x,bottom,cmd,fine,enabled,held,drag,brake);
    if(!view.show3D && button(left-140,bottom-36,116,28,"3D engine"))view.show3D=true;
    transport(s,f,w,bottom,view.show3D,cmd,help);
    guide(help);
    ImGui::PopStyleColor(5);
    ImGui::PopStyleVar();
    ImGui::End();

    // Q takes precedence over W, E and R. Space holds the current target.
    // GLFW reports wheel notches instead of the Windows wheel delta of 120.
    if(blocked || ImGui::IsPopupOpen(nullptr,ImGuiPopupFlags_AnyPopup) || help || view.lab ||
       s.paused || s.failure || !s.ignition ||
       cmd==Command::toggle || cmd==Command::reset || cmd==Command::ignition){
        target=0;
        waitForRelease=!neutral;
        return {cmd,0,!blocked && !view.lab && !help && !s.paused && brake && cmd!=Command::reset};
    }
    if(waitForRelease)return {cmd,0,brake};
    if(held>=0)target=positions[held];
    else if(drag>=0)target=drag;
    else if(fine)target=std::clamp(target+io.MouseWheel*.012,0.,1.);
    else target=0;

    // Halfway to target per 60 Hz frame, with the same response at 30 FPS.
    const double mix=1-std::exp2(-60.*io.DeltaTime);
    double pedal=std::lerp(s.throttle,target,mix);
    if(std::abs(pedal-target)<.0001)pedal=target;
    return {cmd,pedal,brake};
}
}
