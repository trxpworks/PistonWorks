#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <shlobj.h>
#include <commdlg.h>
#include "garage/Garage.h"
#include <json.hpp>
#include <fstream>
#include <set>

namespace pw {
using Json=nlohmann::json;
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(Build,model,induction,bore,stroke,rod,compression,inertia,
    limit,idle,lift,cam,boost,spool,cooling,pipe,diameter,muffler,fuel,advance,valve,
    fuelMap,timingMap,boostMap,order,damage)

Build loadBuild(const fs::path& file) {
    if(!fs::is_regular_file(file)||fs::file_size(file)>65536) throw std::runtime_error("Invalid file size");
    std::ifstream in(file,std::ios::binary);
    std::string text(65537,'\0');
    in.read(text.data(),text.size());
    text.resize(static_cast<size_t>(in.gcount()));
    if(text.empty()||text.size()>65536||text.find('\0')!=std::string::npos) throw std::runtime_error("Invalid build data");
    std::array<std::set<std::string>,6> keys;
    const auto root=Json::parse(text,[&](int depth,Json::parse_event_t event,Json& value){
        if(depth>5)throw std::runtime_error("Invalid nesting");
        if(event==Json::parse_event_t::object_start)keys.at(depth).clear();
        if(event==Json::parse_event_t::key && !keys.at(depth-1).insert(value.get<std::string>()).second)
            throw std::runtime_error("Duplicate field in build");
        return true;
    });
    if(!root.at("version").is_number_integer() || root.at("version")!=1)
        throw std::runtime_error("Unsupported .piston version");
    const auto& obj=root.at("engine");
    const Json schema=Build{};
    for(auto& [key,example]:schema.items()) {
        const auto& v=obj.at(key);
        if(example.is_array() && (!v.is_array() || v.size()!=example.size()))
            throw std::runtime_error("Invalid map dimensions");
        if(example.is_boolean() && !v.is_boolean()) throw std::runtime_error("Expected true or false");
        for(auto& number:v) {
            if(example.is_boolean())continue;
            if(!number.is_number() || !(std::abs(number.get<double>())<=10000))
                throw std::runtime_error("Invalid numeric value");
            if((example.is_number_integer()||key=="order")&&!number.is_number_integer())
                throw std::runtime_error("Expected integer");
        }
        if(example.is_number() && !v.is_number()) throw std::runtime_error("Expected number");
    }
    auto build=obj.get<Build>();
    build.studio=root.value("studio",false);
    build.validate();
    return build;
}
bool buildFile(const fs::path& file) {
    return _wcsicmp(file.extension().c_str(),L".piston")==0;
}
void moveBuild(const fs::path& from,const fs::path& to) {
    // MoveFile never replaces an existing destination, even if another
    // instance saved it after the UI checked the name.
    if(!MoveFileW(from.c_str(),to.c_str()))throw std::runtime_error("Cannot move build. Check the name and folder.");
}
void saveBuild(const fs::path& file,const Build& build,SaveMode mode) {
    build.validate();
    if(!buildFile(file)) throw std::runtime_error("Use a .piston filename");
    auto temp=file;
    temp+=L".tmp."+std::to_wstring(GetCurrentProcessId());
    Json root={{"version",1},{"engine",build}};
    if(build.studio)root["studio"]=true;
    const auto data=root.dump(2);
    HANDLE f=CreateFileW(temp.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(f==INVALID_HANDLE_VALUE) throw std::runtime_error("Unable to create temporary file");
    DWORD written=0;
    bool ok=WriteFile(f,data.data(),static_cast<DWORD>(data.size()),&written,nullptr)&&
            written==data.size()&&FlushFileBuffers(f);
    CloseHandle(f);
    const DWORD flags=MOVEFILE_WRITE_THROUGH|(mode==SaveMode::replace?MOVEFILE_REPLACE_EXISTING:0);
    if(!ok || !MoveFileExW(temp.c_str(),file.c_str(),flags)) {
        DeleteFileW(temp.c_str());
        throw std::runtime_error("Save failed");
    }
}
fs::path garageFolder() {
    wchar_t path[MAX_PATH]{};
    if(FAILED(SHGetFolderPathW(nullptr,CSIDL_LOCAL_APPDATA,nullptr,0,path))) throw std::runtime_error("No local app folder");
    auto dir=fs::path(path)/"PistonWorks"/"Garage";
    fs::create_directories(dir);
    return dir;
}
void validateLocalName(const std::string& name) {
    if(name.empty()||name.size()>48||name.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 _-")!=std::string::npos||
       name.front()==' '||name.back()==' ') throw std::runtime_error("Use 1-48 letters, digits, spaces, - or _");
    std::string upper=name;
    for(auto& c:upper)if(c>='a' && c<='z')c=static_cast<char>(c-'a'+'A');
    if(upper=="CON" || upper=="AUX" || upper=="PRN" || upper=="NUL" ||
       (upper.size()==4 && (upper.starts_with("COM") || upper.starts_with("LPT")) &&
        upper.back()>='0' && upper.back()<='9'))
        throw std::runtime_error("Windows reserves this name. Choose another build name.");
}
fs::path localFile(const std::string& name) {
    validateLocalName(name);
    return garageFolder()/(name+".piston");
}
fs::path selectFile(bool save) {
    wchar_t path[1024]{};
    OPENFILENAMEW dlg{};
    dlg.lStructSize=sizeof(dlg);dlg.hwndOwner=GetActiveWindow();
    dlg.lpstrFilter=L"PistonWorks\0*.piston\0\0";
    dlg.lpstrFile=path;dlg.nMaxFile=1024;dlg.lpstrDefExt=L"piston";
    dlg.Flags=OFN_NOCHANGEDIR|OFN_PATHMUSTEXIST|OFN_EXPLORER|OFN_DONTADDTORECENT|
              (save?OFN_OVERWRITEPROMPT:OFN_FILEMUSTEXIST);
    if(save?GetSaveFileNameW(&dlg):GetOpenFileNameW(&dlg))return path;
    if(CommDlgExtendedError()!=0)throw std::runtime_error("Windows file dialog failed");
    return {};
}
}
