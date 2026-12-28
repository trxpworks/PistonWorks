#pragma once
#include "physics/Build.h"
#include <filesystem>
namespace pw {
namespace fs=std::filesystem;
Build loadBuild(const fs::path&);
enum class SaveMode { create, replace };
void saveBuild(const fs::path&,const Build&,SaveMode mode=SaveMode::create);
bool buildFile(const fs::path&);
void moveBuild(const fs::path& from,const fs::path& to);
fs::path garageFolder();
void validateLocalName(const std::string&);
fs::path localFile(const std::string&);
fs::path selectFile(bool save);
}
