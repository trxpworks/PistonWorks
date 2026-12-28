#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <shellapi.h>
#include <shlobj.h>
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <string_view>

namespace fs=std::filesystem;
namespace {
void install(const fs::path& destination) {
    // Stage alongside the destination so a failed write never leaves a partial install.
    if (fs::exists(destination)) throw std::runtime_error("Destination already exists");
    fs::create_directories(destination.parent_path());
    auto stage=destination;
    stage+=L".partial-"+std::to_wstring(GetCurrentProcessId());
    if(!fs::create_directory(stage))throw std::runtime_error("Cannot create staging folder");
    constexpr const wchar_t* files[]{L"PistonWorks.exe",L"Getting started.txt",L"Third-party notices.txt"};
    try {
        for(int i=0;i<3;++i) {
            const auto item=FindResourceW(nullptr,MAKEINTRESOURCEW(101+i),RT_RCDATA);
            if(!item)throw std::runtime_error("Missing data");
            const auto data=LoadResource(nullptr,item);
            const auto bytes=data?LockResource(data):nullptr;
            const DWORD size=SizeofResource(nullptr,item);
            if(!bytes || !size)throw std::runtime_error("Empty data");
            std::ofstream out(stage/files[i],std::ios::binary);
            out.exceptions(std::ios::badbit|std::ios::failbit);
            out.write(static_cast<const char*>(bytes),size);
            out.close();
        }
        if(!MoveFileW(stage.c_str(),destination.c_str()))throw std::runtime_error("Cannot publish folder");
    } catch(...) {
        for(auto name:files)DeleteFileW((stage/name).c_str());
        RemoveDirectoryW(stage.c_str());
        throw;
    }
}
}
int WINAPI wWinMain(HINSTANCE,HINSTANCE,PWSTR,int) {
    const auto title=L"PistonWorks preview setup";
    int argc=0;
    auto args=CommandLineToArgvW(GetCommandLineW(),&argc);
    if(!args)return 1;
    const bool extract=argc==3 && std::wstring_view(args[1])==L"--extract";
    fs::path dest=extract?args[2]:L"";
    LocalFree(args);
    if(!extract && argc!=1)return 2;
    try {
        if(extract) {
            install(fs::absolute(dest));
            return 0;
        }
        wchar_t home[MAX_PATH]{};
        if(FAILED(SHGetFolderPathW(nullptr,CSIDL_LOCAL_APPDATA,nullptr,0,home)))return 1;
        dest=fs::path(home)/"Programs"/("PistonWorks Preview " PW_VERSION);
        const auto question=L"Install this local preview for your Windows account?\n\n"+dest.wstring()+
            L"\n\nExisting installations and garage files will not be replaced.";
        if(MessageBoxW(nullptr,question.c_str(),title,MB_OKCANCEL|MB_ICONQUESTION)!=IDOK)return 0;
        install(dest);
        if(reinterpret_cast<INT_PTR>(ShellExecuteW(nullptr,L"open",dest.c_str(),nullptr,nullptr,SW_SHOWNORMAL))<=32)
            MessageBoxW(nullptr,dest.c_str(),L"Installed in",MB_OK);
        return 0;
    } catch(const std::exception&) {
        if(!extract)MessageBoxW(nullptr,(L"Could not install to this folder. Check free space, permissions and whether it already exists.\n\n"+
            dest.wstring()).c_str(),title,MB_ICONERROR);
        return 1;
    }
}
