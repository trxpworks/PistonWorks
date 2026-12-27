@echo off
setlocal
cd /d "%~dp0"
set "preset=%~1"
if not defined preset set "preset=debug"
if not "%preset%"=="debug" if not "%preset%"=="release" (
  echo Usage: build.cmd [debug^|release]
  exit /b 2
)
set "vs="
for /f "usebackq delims=" %%i in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 Microsoft.VisualStudio.Component.VC.CMake.Project -property installationPath`) do set "vs=%%i"
if not defined vs (
  echo Install the Visual Studio C++ desktop workload with CMake tools.
  exit /b 1
)
call "%vs%\Common7\Tools\VsDevCmd.bat" -no_logo -arch=x64 -host_arch=x64 || exit /b 1
cmake --preset "%preset%" || exit /b 1
cmake --build --preset "%preset%" || exit /b 1
ctest --preset "%preset%" --output-on-failure || exit /b 1
