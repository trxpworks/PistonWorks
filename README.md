# PistonWorks

Windows x64 engine simulator in development. Phase 4 opens a 3D slider-crank
preview. A one-second reference clock drives this single-cylinder fixture.
It has no GT-R dimensions, combustion dynamics or audible output yet.

## Run

After building, open `out/release/PistonWorks.exe`. In **3D view**, drag with
the left button to orbit or the right button to pan. Scroll to zoom. Press F,
double-click the viewport or choose **Reset view** to restore the camera.
Use **Assembly** to hide individual groups, adjust sleeve opacity and switch
between 16, 48 and 96 segments per revolution. Start with Low if the preview
feels sluggish. **Timing** retains the dial and signal display.

Use Space to pause or
resume, Right Arrow to advance 1 ms while paused, R to reset time and Escape
to exit. Click a rate button for quarter, half or normal speed. Reset keeps
the selected speed and pause state. Minimizing suspends the clock.

To override the defaults, run `.\out\release\PistonWorks.exe --config workbench.cfg`
with a plain text file like this one.

```text
width 1080
height 720
paused 0
```

Width accepts 800–3840, height accepts 560–2160 and paused accepts 0 or 1.
Missing settings use defaults. Errors and lifecycle messages go to the console.
For a repeatable preview, `--capture` optionally takes the same settings file,
renders offscreen and writes or replaces `workbench.bmp` in the current folder.

## Performance

Click the FPS readout or press **F3** to show a movable performance panel.
Press **F4** to toggle a 30 FPS ceiling in addition to display synchronization.
The ceiling does not change the simulation step. The frame-time graph covers
120 frames on a 0–50 ms scale. Values refresh about once per second.

To measure rendering throughput, run the Release executable from PowerShell.

```powershell
.\out\release\PistonWorks.exe --benchmark | Set-Content -Encoding ascii out\benchmark.csv
```

Keep other workloads quiet. The hidden 1080 × 720 workbench orbits the preview
with swap synchronization off and waits for GPU completion every frame.
Each of Low, Mid and High warms up for two seconds and produces 15 CSV rows.
Each row covers at least a second. Divide total frames by total seconds to
combine rows. A complete run has 45 data rows. Compare runs on the same
hardware, driver and build. This does not benchmark a full engine or audio.

- Frame duration includes polling and bookkeeping. Section times are elapsed
  milliseconds on the main thread. Render includes GL submission. Present
  includes swap, GPU synchronization in benchmarks and any interactive cap wait.
- CPU uses Windows process time divided by elapsed time and logical processor
  count. RAM is the working set in MiB. The CSV also includes private commit.
- Scene draws and triangles include the backdrop and both sleeve passes,
  excluding UI. Part instances count each component once.
- `--capture-stats` warms up, samples and writes a diagnostic `workbench.bmp`
  in the current directory. It replaces any previous capture.

## Build and test

Install Visual Studio 2022 or Build Tools with Desktop development with C++,
MSVC, the Windows SDK and C++ CMake tools for Windows. The build uses CMake
3.21 or newer and Ninja. From PowerShell in the project folder run

```powershell
.\build.cmd debug
.\build.cmd release
.\out\release\PistonWorks.exe
```

Each build script invocation sets up the x64 compiler for that process,
configures the matching preset, builds with two jobs and runs CTest.
The first configuration downloads GLFW 3.4, GLM 1.0.1 and Dear ImGui 1.91.9b
from GitHub unless cached locally. CMake verifies SHA-256 hashes. To cache them
for both builds before configuring, run

```powershell
New-Item -ItemType Directory -Force out | Out-Null
curl.exe -fL https://codeload.github.com/glfw/glfw/zip/refs/tags/3.4 -o out/glfw-3.4.zip
curl.exe -fL https://codeload.github.com/ocornut/imgui/zip/refs/tags/v1.91.9b -o out/imgui-1.91.9b.zip
curl.exe -fL https://codeload.github.com/g-truc/glm/zip/refs/tags/1.0.1 -o out/glm-1.0.1.zip
```

Generated files are under `out/`. Use a fresh checkout to repeat a clean
build. In a Visual Studio x64 developer prompt you can also run
`cmake --preset debug`, `cmake --build --preset debug` and
`ctest --preset debug --output-on-failure`.

## Checks

- **startup** runs `--version` without graphics.
- **performance** checks sampling windows, averages, peak frame times, memory
  counters, chart wraparound, reset and CSV output.
- **runtime** tests clock behavior at different frame rates, pulse delivery,
  timing controls and settings validation with no UI or graphics dependency.
- **controls** exercises keyboard shortcuts and mouse clicks in a headless UI.
- **geometry** checks indexed triangle winding, normals, assembly transforms,
  group visibility and camera limits independently of OpenGL.
- **workbench** runs `--smoke` to draw, switch detail, resize to 800 × 560
  and shut down. It checks for depth samples from the assembly in both frames.
- **graphics** runs `--probe`. It needs a Windows desktop
  session with an OpenGL 3.3 Core driver. It prints the active renderer and
  driver version, then checks framebuffer readback. A pass confirms basic
  rendering only. Frame rate and memory use still need benchmarks.

If graphics initialization fails, check the GPU driver and try a local desktop
session. To run all non-GPU checks in a developer prompt, use
`ctest --preset debug -LE gpu`.

## Runtime boundaries

- `core/Application` owns the event loop. `Window` owns the GLFW context.
  The renderer releases the UI, fonts and graphics resources before the window.
- `physics/Simulation` owns the integer clock. It carries fractional time
  between frames and limits catch-up to 100 ms per update after a stall.
- `ui/Workbench` reads a snapshot and sends commands back to the clock.
- `rendering/Geometry` builds indexed surfaces from radial profiles.
  `rendering/Assembly` groups transforms by mesh. `rendering/Scene` reuses
  the meshes until detail changes, draws instances with OpenGL 3.3 and
  blends the transparent sleeve after opaque geometry.
- `audio/PulseMonitor` counts timestamped test pulses every 250 simulated ms.
  The current synchronous handoff is for testing. Engine sound will need its
  own buffered event transport.

## Dependencies

OpenGL is linked through the Windows SDK. [GLFW 3.4](https://github.com/glfw/glfw/tree/3.4)
uses the [zlib/libpng license](https://github.com/glfw/glfw/blob/3.4/LICENSE.md).
The GLAD 3.3 loader comes from GLFW's pinned deps directory.
[GLM 1.0.1](https://github.com/g-truc/glm/blob/1.0.1/copying.txt) supplies matrix math.
[Dear ImGui](https://github.com/ocornut/imgui/blob/v1.91.9b/LICENSE.txt)
uses the MIT license. Keep dependency notices with future distributions. The
workbench loads fonts from Windows at runtime and falls back to the built-in
ImGui font when a face is missing.
