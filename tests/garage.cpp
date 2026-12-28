#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <commdlg.h>
#include "garage/Garage.h"
#include "physics/Bench.h"
#include <fstream>
#include <iostream>
#include <string_view>

using namespace pw;
#define CHECK(x) do { if (!(x)) throw std::runtime_error("Garage check failed: " #x); } while(false)

namespace {
void reject(auto action) {
    try { action(); } catch (const std::exception&) { return; }
    throw std::runtime_error("Expected rejection");
}

void checkFiles(const fs::path& dir) {
    const auto file=dir/L"test.PISTON", other=dir/L"other.piston", archive=dir/L"test.PISTON.bak";
    for (const auto* name : {"CON","prn","Nul","Lpt9","com1","aux","", " ", "a ","../x","a:b"})
        reject([&]{validateLocalName(name);});
    validateLocalName("GT-R 01");
    validateLocalName(std::string(48,'x'));
    reject([]{validateLocalName(std::string(49,'x'));});
    const auto csv=dir/L"\u6d4b\u8bd5.csv";
    Dyno dyno;
    dyno.save(csv);
    CHECK(fs::file_size(csv)>0);
    fs::remove(csv);
    CHECK(buildFile(file) && !buildFile(archive));
    saveBuild(file,preset(0));
    reject([&]{saveBuild(file,preset(1));});
    CHECK(loadBuild(file).model==0 && !loadBuild(file).studio);
    for(int m:{0,1,2}){
        saveBuild(file,studioPreset(m),SaveMode::replace);
        const auto restored=loadBuild(file);
        CHECK(restored.studio && restored.model==m && restored.order==studioPreset(m).order);
    }
    saveBuild(file,preset(2),SaveMode::replace);
    auto bad=preset(0);
    bad.order[1]=bad.order[0];
    reject([&]{saveBuild(file,bad,SaveMode::replace);});
    CHECK(loadBuild(file).model==2);
    saveBuild(other,preset(3));
    reject([&]{moveBuild(file,other);});
    CHECK(loadBuild(other).model==3);
    moveBuild(file,archive);
    CHECK(!fs::exists(file));
    reject([&]{moveBuild(other,archive);});
    moveBuild(archive,file);
    CHECK(loadBuild(file).model==2);
    std::ifstream stream(file,std::ios::binary);
    std::string valid{std::istreambuf_iterator<char>{stream},{}};
    stream.close();
    auto invalid=[&](const std::string& data){
        std::ofstream(other,std::ios::binary)<<data;
        reject([&]{loadBuild(other);});
    };
    invalid("");
    invalid(valid+std::string(65537,' '));
    invalid(valid+std::string(1,'\0'));
    invalid(valid.substr(0,valid.size()/2));
    invalid("[[[[[[[0]]]]]]]");
    invalid("{\"version\":1,"+valid.substr(1));
    for (auto [key,value] : {std::pair{"version","1.0"},{"model","0.1"},{"model","8"},
                            {"damage","1"},{"compression","100"},{"limit","null"},
                            {"order","[]"},{"fuelMap","[1,1,1,1,1,1,1,1,false]"}}) {
        auto data=valid;
        auto at=data.find(std::string("\"")+key+"\": ");
        CHECK(at!=std::string::npos);
        at=data.find(':',at)+1;
        const auto end=data.find_first_not_of(" \t",at);
        const auto last=data[end]=='[' ? data.find(']',end)+1 : data.find_first_of(",\r\n}",end);
        data.replace(at,last-at,value);
        invalid(data);
    }
    fs::remove(other);
    fs::remove(file);
    CHECK(fs::is_empty(dir));
}

// Optional interactive smoke check. Only this test thread's native common
// dialog receives input. Never type into another program or use a real save.
const wchar_t* selection{};
unsigned ticks{};
void CALLBACK respond(HWND,UINT,UINT_PTR,DWORD) {
    HWND dlg=GetActiveWindow();
    wchar_t kind[32]{};
    if(!dlg || GetWindowThreadProcessId(dlg,nullptr)!=GetCurrentThreadId() ||
       !GetClassNameW(dlg,kind,32) || wcscmp(kind,L"#32770"))return;
    ++ticks;
    if(ticks>30 || !selection) {
        PostMessageW(dlg,WM_COMMAND,IDCANCEL,0);
    } else if(ticks==5) {
        // Explorer dialogs put the filename edit in a combo box. Ignore
        // search/address controls. Older dialogs expose edt1 directly.
        HWND edit=GetDlgItem(dlg,0x480);
        if(!edit)EnumChildWindows(dlg,[](HWND child,LPARAM param)->BOOL{
            wchar_t type[32]{};
            GetClassNameW(child,type,32);
            if(wcscmp(type,L"Edit") || !IsWindowVisible(child))return TRUE;
            const auto parent=GetParent(child);
            GetClassNameW(parent,type,32);
            if(!wcscmp(type,L"ComboBox")) {
                *reinterpret_cast<HWND*>(param)=child;
                return FALSE;
            }
            return TRUE;
        },reinterpret_cast<LPARAM>(&edit));
        if(!edit || !SetWindowTextW(edit,selection))return;
    } else if(ticks==7) {
        PostMessageW(dlg,WM_COMMAND,IDOK,0);
    }
}
fs::path dialog(bool save,const wchar_t* filename) {
    std::cout<<(save?"Save":"Open")<<(filename?" select":" cancel")<<std::endl;
    ticks=0;
    selection=filename;
    const auto timer=SetTimer(nullptr,0,150,respond);
    CHECK(timer);
    auto path=selectFile(save);
    KillTimer(nullptr,timer);
    std::cout<<"Dialog timer ticks "<<ticks<<std::endl;
    CHECK(ticks && ticks<=30);
    return path;
}
void checkDialogs(const fs::path& dir) {
    const auto before=fs::current_path();
    const auto file=dir/L"Garage test.piston";
    CHECK(dialog(false,nullptr).empty());
    CHECK(dialog(true,nullptr).empty());
    CHECK(dialog(true,file.c_str())==file);
    saveBuild(file,preset(1));
    CHECK(dialog(false,file.c_str())==file);
    CHECK(loadBuild(file).model==1 && fs::current_path()==before);
    fs::remove(file);
}
}
int main(int argc,char** argv) try {
    const auto dir=fs::temp_directory_path()/("PistonWorks-test-"+std::to_string(GetCurrentProcessId())+
                                              "-"+std::to_string(GetTickCount64()));
    CHECK(fs::create_directory(dir));
    if(argc==2 && std::string_view(argv[1])=="--dialogs")checkDialogs(dir);
    else checkFiles(dir);
    CHECK(fs::remove(dir));
    std::cout<<"Garage checks passed\n";
} catch(const std::exception& e) { std::cerr<<e.what()<<'\n'; return 1; }
