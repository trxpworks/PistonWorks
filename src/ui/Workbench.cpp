#include "ui/Workbench.h"
#include <imgui.h>
#include <cstdio>

namespace pw {
namespace {
constexpr auto amber = IM_COL32(255,176,65,255);
constexpr auto white = IM_COL32(236,240,245,255);
constexpr auto muted = IM_COL32(157,172,189,255);
constexpr auto line = IM_COL32(52,62,74,255);
constexpr auto panel = IM_COL32(25,31,39,255);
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
    if (s.paused) return "PAUSED";
    if (s.starter) return "CRANKING";
    if (s.stalled) return "STALLED";
    if (s.limiting) return "LIMITER";
    if (!s.ignition) return s.rpm>0 ? "COASTING" : "OFF";
    if (s.rpm==0) return "READY";
    return "RUNNING";
}

void header(const Snapshot& s,View& v,Fonts f,float w) {
    auto* d=ImGui::GetWindowDrawList();
    d->AddRectFilled({0,0},{w,67},ink);
    for (int i=0;i<3;++i) {
        float x=27.f+10*i;
        d->AddLine({x,44},{x+8,22},amber,6);
    }
    label(f.title,72,32,white,"PistonWorks");
    auto tab=[&](float x,const char* name,bool scene) {
        ImGui::SetCursorScreenPos({x,0});
        if (ImGui::InvisibleButton(name,{116,64})) v.show3D=scene;
        const bool selected=v.show3D==scene;
        label(f.body,x+58,33,selected || ImGui::IsItemHovered()?white:muted,name,.5f);
        if (selected) d->AddRectFilled({x+10,62},{x+106,65},amber);
    };
    tab(235,"3D view",true);
    tab(351,"Cylinders",false);
    const auto color=s.stalled || s.limiting ? red : s.paused || s.starter ? amber :
                     s.ignition ? mint : muted;
    d->AddCircleFilled({w-112,33},4,color);
    label(f.small,w-98,33,color,status(s));
    d->AddLine({0,66},{w,66},line);
}

void viewport(View& v,Fonts f) {
    auto* d=ImGui::GetWindowDrawList();
    const float right=v.x+v.width, bottom=v.y+v.height;
    ImGui::SetCursorScreenPos({v.x,v.y});
    ImGui::InvisibleButton("orbit",{v.width,v.height},
        ImGuiButtonFlags_MouseButtonLeft | ImGuiButtonFlags_MouseButtonRight);
    auto& io=ImGui::GetIO();
    if (ImGui::IsItemHovered()) {
        v.camera.zoom(io.MouseWheel);
        if (ImGui::IsMouseDoubleClicked(0)) v.camera={};
    }
    if (ImGui::IsItemActive()) {
        if (ImGui::IsMouseDragging(0)) v.camera.orbit(io.MouseDelta.x,io.MouseDelta.y);
        if (ImGui::IsMouseDragging(1))
            v.camera.pan(io.MouseDelta.x,io.MouseDelta.y,std::min(v.width,v.height));
    }
    if (ImGui::IsKeyPressed(ImGuiKey_F,false)) v.camera={};
    d->AddRectFilled({v.x,v.y},{right,v.y+36},IM_COL32(15,20,27,229));
    label(f.body,40,102,white,"VR38DETT");
    label(f.small,right-16,102,amber,"3.8 L   /   V6   /   UNBOOSTED",1);
    char angle[40];
    std::snprintf(angle,sizeof(angle),"%05.1f°  /  720°",v.crankDegrees);
    label(f.small,42,bottom-19,white,angle);
    label(f.small,right-18,bottom-19,muted,"F  Fit view",1);
    d->AddRect({v.x,v.y},{right,bottom},line);
}

void cylinders(const Snapshot& s,const View& v,Fonts f,std::uint64_t pulses) {
    auto* d=ImGui::GetWindowDrawList();
    const float x=v.x+16, end=v.x+v.width-16, row=(v.height-104)/6;
    const float bottom=v.y+v.height;
    d->AddRectFilled({v.x,v.y},{end+16,bottom},panel,9);
    label(f.body,x,v.y+24,white,"Four-stroke cycle");
    char text[80];
    std::snprintf(text,sizeof(text),"%.1f°   /   %llu sparks",s.angle,static_cast<unsigned long long>(pulses));
    label(f.small,end,v.y+24,muted,text,1);
    const char* names[]={"Power","Exhaust","Intake","Compression"};
    const ImU32 colors[]={amber,red,blue,mint};
    const float start=x+36, width=end-start-106;
    for (int i=0;i<6;++i) {
        const auto a=vr::phase(s.angle,i);
        const auto& c=s.cylinders[i];
        const int stroke=static_cast<int>(vr::strokeAt(a));
        const float y=v.y+51+i*row;
        d->AddLine({x,y-5},{end,y-5},line);
        std::snprintf(text,sizeof(text),"%02d",i+1);
        label(f.small,x,y+11,c.burning?amber:white,text);
        label(f.body,start,y+10,colors[stroke],names[stroke]);
        std::snprintf(text,sizeof(text),"%.0f cc",vr::motion(a).volume*1e6);
        label(f.small,start+width,y+10,muted,text,1);
        std::snprintf(text,sizeof(text),"%.2f bar",c.pressure/1e5);
        label(f.small,end,y+10,c.burning?amber:white,text,1);
        const float yBar=y+row*.65f;
        for (int j=0;j<4;++j) {
            const float l=start+j*width*.25f;
            d->AddRectFilled({l,yBar},{l+width*.25f-2,yBar+4},j==stroke ? colors[j] : line);
        }
        d->AddCircleFilled({start+width*static_cast<float>(a/720),yBar+2},4,white);
        if (row>56) {
            const double lift=std::max(vr::lift(a,true),vr::lift(a,false));
            std::snprintf(text,sizeof(text),"%.1f mm",lift*1000);
            label(f.small,end,yBar+2,muted,text,1);
        }
    }
    label(f.small,x,bottom-25,muted,"FIRING ORDER   1   2   3   4   5   6");
    label(f.small,end,bottom-25,muted,row>56 ? "bar abs / lift" : "bar abs",1);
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

void operation(const Snapshot& s,Fonts f,float x,float bottom,Input& cmd) {
    auto* d=ImGui::GetWindowDrawList();
    const float extra=std::min(155.f,bottom-440);
    const float y=138+extra*.09f;
    char buf[48];
    std::snprintf(buf,sizeof(buf),"%.0f",s.rpm);
    label(f.digits,x,y+21,s.limiting ? red : white,buf);
    label(f.small,x+224,y+24,muted,"RPM",1);
    for (int i=0;i<35;++i) {
        const float l=x+6.45f*i;
        d->AddRectFilled({l,y+49},{l+4.7f,y+62},
            s.rpm>i*200 ? (i>=32 ? red : amber) : (i>=32 ? IM_COL32(105,50,47,255) : line),1);
    }
    const float metrics=y+80+extra*.12f;
    label(f.small,x,metrics,muted,"SHAFT");
    label(f.small,x+122,metrics,muted,"MANIFOLD");
    std::snprintf(buf,sizeof(buf),"%.1f Nm",s.shaftTorque);
    label(f.body,x,metrics+21,white,buf);
    std::snprintf(buf,sizeof(buf),"%.2f bar",s.manifold/1.e5);
    label(f.body,x+122,metrics+21,white,buf);
    const float buttons=metrics+42+extra*.14f;
    if (button(x,buttons,111,32,s.ignition ? "Ignition on" : "Ignition off",
               s.ignition ? mint : line,s.ignition ? ink : white)) cmd=Command::ignition;
    const bool startable=s.rpm<480 && !s.paused;
    if (button(x+118,buttons,106,32,s.starter?"Cancel":"Starter",
               startable ? amber : line,startable ? ink : muted,startable)) cmd=Command::starter;
    const float throttle=buttons+53+extra*.12f;
    label(f.small,x,throttle,muted,"THROTTLE");
    float percent=static_cast<float>(s.throttle*100);
    if (slider(x,throttle+13,224,"##pedal",percent,100,"%.0f%%"))
        cmd=Action{Command::throttle,percent*.01};
    const float brake=throttle+55+extra*.12f;
    label(f.small,x,brake,muted,"BRAKE LOAD");
    float load=static_cast<float>(s.load);
    if (slider(x,brake+13,224,"##load",load,500,"%.0f Nm")) cmd=Action{Command::load,load};
    if (extra>55) {
        d->AddLine({x,bottom-59},{x+224,bottom-59},line);
        const char* hint=s.stalled ? "Release load and restart" :
            s.paused ? "Space to resume" : !s.ignition ? "Enable ignition to fire" :
            s.starter ? "Cranking..." : s.rpm==0 ? "Press S to start" :
            s.limiting ? "Limiter cutting spark" : s.throttle>0 ? "Adjust load to hold RPM" : "Idle control active";
        label(f.body,x,bottom-30,s.stalled || s.limiting ? red : muted,hint);
    }
}

void transport(const Snapshot& s,Fonts f,float w,float bottom,bool scene,Input& cmd) {
    const float y=bottom+16;
    if (button(24,y,104,40,s.paused?"Resume":"Pause",amber,ink)) cmd=Command::toggle;
    if (button(138,y,112,40,"Step 1 ms",line,white,s.paused)) cmd=Command::step;
    if (button(260,y,94,40,"Reset")) cmd=Command::reset;
    label(f.small,w-385,y+20,muted,"RATE");
    auto rate=[&](int i,int speed,const char* name,Command action) {
        const bool active=s.speedPercent==speed;
        if (button(w-334+i*79,y,73,40,name,active?amber:line,active?ink:white)) cmd=action;
    };
    rate(0,1,"0.01x",Command::slow);
    rate(1,25,"0.25x",Command::quarter);
    rate(2,50,"0.5x",Command::half);
    rate(3,100,"1x",Command::normal);
    if (s.paused && !s.rpm && !s.starter) {
        label(f.small,24,bottom+89,amber,"MANUAL CRANK");
        float angle=static_cast<float>(s.angle);
        if (slider(160,bottom+77,w-184,"##crank",angle,719.9f,"%.1f°")) cmd=Action{Command::crank,angle};
    } else {
        const char* help=scene ? "Drag  Orbit    Right drag  Pan    Wheel  Zoom" :
                                 "Phase marker   /   0° to 720°";
        label(f.small,24,bottom+89,muted,help);
        label(f.small,w-24,bottom+89,muted,w<940 ? "I  Ignition    S  Starter" :
              "I  Ignition    S  Starter    Space  Pause    R  Reset",1);
    }
}
}

Input workbench(const Snapshot& s,std::uint64_t pulses,Fonts f,View& view) {
    const auto [w,h]=ImGui::GetIO().DisplaySize;
    ImGui::SetNextWindowPos({0,0});
    ImGui::SetNextWindowSize({w,h});
    ImGui::Begin("Workbench",nullptr,ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove |
        ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoBringToFrontOnFocus);
    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding,5.f);
    ImGui::PushStyleColor(ImGuiCol_FrameBg,line);
    ImGui::PushStyleColor(ImGuiCol_FrameBgHovered,IM_COL32(67,81,98,255));
    ImGui::PushStyleColor(ImGuiCol_CheckMark,amber);
    ImGui::PushStyleColor(ImGuiCol_SliderGrab,amber);
    ImGui::PushStyleColor(ImGuiCol_SliderGrabActive,white);
    Input cmd;
    if (!ImGui::GetIO().WantTextInput) {
        if (ImGui::IsKeyPressed(ImGuiKey_Space,false)) cmd=Command::toggle;
        if (ImGui::IsKeyPressed(ImGuiKey_RightArrow) && s.paused) cmd=Command::step;
        if (ImGui::IsKeyPressed(ImGuiKey_R,false)) cmd=Command::reset;
        if (ImGui::IsKeyPressed(ImGuiKey_I,false)) cmd=Command::ignition;
        if (ImGui::IsKeyPressed(ImGuiKey_S,false)) cmd=Command::starter;
    }
    header(s,view,f,w);
    const float bottom=h-120, left=w-284;
    view.crankDegrees=s.angle;
    view.firingMask=0;
    for (int i=0;i<6;++i) if (s.cylinders[i].burning) view.firingMask |= 1<<i;
    view.x=24; view.y=84; view.width=left-40; view.height=bottom-84;
    if (view.show3D) {
        viewport(view,f);
        // Exclude the title strip from the GL projection.
        view.y+=36;
        view.height-=36;
    }
    else cylinders(s,view,f,pulses);
    ImGui::GetWindowDrawList()->AddRectFilled({left,84},{w-24,bottom},panel,9);
    const float x=left+18;
    if (button(x,95,110,30,"Run",view.parts?panel:line,view.parts?muted:white)) view.parts=false;
    if (button(x+114,95,110,30,"Parts",view.parts?line:panel,view.parts?white:muted)) view.parts=true;
    if (view.parts) parts(view,f,x,bottom);
    else operation(s,f,x,bottom,cmd);
    transport(s,f,w,bottom,view.show3D,cmd);
    ImGui::PopStyleColor(5);
    ImGui::PopStyleVar();
    ImGui::End();
    return cmd;
}
}
