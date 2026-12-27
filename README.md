# PistonWorks

Windows x64 engine simulator in development. Phase 1 provides a C++20 build,
startup test and graphics check. The executable runs in a console and exits
after testing a hidden window. There is no interactive simulator yet.

## Build and test

Install Visual Studio 2022 or Build Tools with Desktop development with C++,
MSVC, the Windows SDK and C++ CMake tools for Windows. The build uses CMake
3.21 or newer and Ninja. From PowerShell in the project folder run

```powershell
.\build.cmd debug
.\build.cmd release
.\out\release\PistonWorks.exe --probe
```

Each build script invocation sets up the x64 compiler for that process,
configures the matching preset, builds with two jobs and runs CTest.
The first configuration downloads GLFW 3.4 from GitHub unless the archive
is cached locally. CMake verifies its SHA-256 in either case. To cache it
for both builds before configuring, run

```powershell
New-Item -ItemType Directory -Force out | Out-Null
curl.exe -fL https://codeload.github.com/glfw/glfw/zip/refs/tags/3.4 -o out/glfw-3.4.zip
```

Generated files are under `out/`. Use a fresh checkout to repeat a clean
build. In a Visual Studio x64 developer prompt you can also run
`cmake --preset debug`, `cmake --build --preset debug` and
`ctest --preset debug --output-on-failure`.

## Checks

- **startup** runs `--version` without graphics.
- **graphics** runs `--probe` (also the default). It needs a Windows desktop
  session with an OpenGL 3.3 Core driver. It prints the active renderer and
  driver version, then checks framebuffer readback. A pass confirms basic
  rendering only. Frame rate and memory use still need benchmarks.

If graphics initialization fails, check the GPU driver and try a local desktop
session. To isolate startup in a developer prompt, use
`ctest --preset debug -LE gpu`.

## Dependencies

OpenGL is linked through the Windows SDK. [GLFW 3.4](https://github.com/glfw/glfw/tree/3.4)
uses the [zlib/libpng license](https://github.com/glfw/glfw/blob/3.4/LICENSE.md).
Keep its notice with future distributions. Add further dependencies as their
modules are introduced.
