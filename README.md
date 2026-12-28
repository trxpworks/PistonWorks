# PistonWorks

Windows x64 Studio opens on a naturally aspirated Corvette LS7 with a street
cam. Use **Change engine** for the Nissan GT-R or Lamborghini Aventador SVJ.
The moving internals and 48 kHz stereo sound follow the running simulation.
Read the [Studio roadmap](docs/Premium-V8-Studio.md) and
[measurements](docs/Studio-results.md). See the [project goals](docs/Project.md), [work tracks](docs/Work-tracks.md)
and [physics and listening checks](docs/Physics.md) for scope and limitations.

## Run

For the local Windows preview, extract `out/release/PistonWorks-portable.zip`
or run `out/release/PistonWorksSetup.exe`. Both include the same workbench,
quick-start guide and dependency notices. The [release checks](docs/Release.md)
describe the installer and remaining test gaps.

After building, open `out/release/PistonWorks.exe`. The engine starts switched off.
Start at a low listening volume. To hear the presets without opening a window,
run `out\release\sound_check.exe out\my-preview` with a new output folder.
Start with `LS7-Street-rev.wav` for idle and throttle blips. The three
`-drive.wav` files include a launch and two shifts.

1. Click **Start engine** or press **S**. Wait for a steady idle.
2. Hold **W** briefly and release it. The engine speeds up and then slows down.
   Try **Q** for 1%, **W** for 10%, **E** for 20% or **R** for full throttle.
   You can also hold a matching button or drag the throttle bar with the mouse.
3. To keep a setting, hold **Space** before letting go of the key or mouse.
   While holding Space, scroll to adjust it. Release all throttle controls to
   slow down. Click **Stop engine** to switch off. Press **F1** for the guide.

4. Press **Up** for first gear, then hold **R**. Shift with **Up** and
   **Down** while the engine runs. The clutch is automatic. Hold **B** to brake
   and press **N** for neutral. A downshift that would overrev is blocked.
5. Open **More** to see the sound waveform or change the mixer.

The key layout follows [AngeTheGreat's public Engine Simulator controls](https://github.com/ange-yaghi/engine-sim/blob/master/src/engine_sim_application.cpp#L706-L728).
PistonWorks releases the pedal on focus loss, pause, reset or entry to Engine Lab.
**I** still toggles ignition manually.

## Inspect the engine

1. Choose **More → See cylinders** for each chamber's stroke, volume and absolute
   pressure. The marker spans two crank revolutions. At taller sizes the
   reading under pressure is valve lift. Stroke names indicate crank position
   even when ignition is off. The spark count records actual combustion events.
2. Choose **Speed → Inspect 0.01x** for an inspection at idle. Press **P** to pause or resume,
   Right Arrow to step a paused simulation by 1 ms, **I** to switch off and
   **Backspace** to reset. With the engine stopped and paused, drag **Crank**
   to pose the mechanism. Reset preserves speed and pause. Minimizing suspends
   the clock. Press Escape to quit.

In **3D view**, drag with
the left button to orbit or the right button to pan. Scroll to zoom. Press F,
double-click the viewport or choose **Reset view** to restore the camera.
Use **More → Show or hide parts** to hide individual groups, show intake and exhaust runners,
adjust block opacity and switch
between 16, 48 and 96 segments per revolution. Start with Low if the preview
feels sluggish. The timing drives and camshafts follow the crank even when
other groups are hidden.

## Legacy workbench

Run `out\release\PistonWorks.exe --workbench` for the previous GT-R, twin-turbo LS7,
LP 700-4 and Chiron presets. **More → Brake load** adds resistance in neutral.
**More → Tune engine** edits a separate draft that survives tool changes. Choosing a preset replaces the draft. **Advanced** opens the geometry, valve timing, ECU maps and firing order controls. Ctrl-click a slider for numeric entry. Compare the draft with the active settings before using **Apply & reset**. This stops the engine and clears the vehicle run. Press **S** to start the new build.

- **Power test** runs a separate full-throttle sweep of the active build. Hover over a curve to inspect a sample. The next run can overlay the last complete sweep. An interrupted sweep keeps its samples and has no final peak comparison. Save the CSV before changing builds.
- **Acceleration test** runs a separate straight-line test of the active build. Times stay pending until the car reaches each threshold. Leaving the tab suspends the test until you return.
- **My garage** saves a draft locally or exports it as a shareable `.piston` file. Loading a file replaces the draft. Archiving renames a file with a `.bak` suffix. Local builds and dyno CSV files are under `%LOCALAPPDATA%\PistonWorks\Garage`.
- **Engine health** reports live engine condition and optional wear. **Sound mixer** controls the live mix and shows buffer interruptions. Neither tab reports the independent dyno or vehicle simulation.

Use **Back to engine** or Escape to leave the Lab. Escape also cancels text entry or closes an open menu first.

To override the defaults, run `.\out\release\PistonWorks.exe --config workbench.cfg`
with a plain text file like this one.

```text
width 1080
height 720
paused 0
```

Width accepts 800–3840, height accepts 560–2160 and paused accepts 0 or 1.
Missing settings use defaults. Errors and lifecycle messages go to the console.
For a repeatable preview, `--capture`, `--capture-cylinders` and `--capture-parts`
optionally take the same settings file. They start the engine offscreen, advance
four simulated seconds and write or replace `workbench.bmp` in the current folder.

## Performance

Press **F3** to show a movable performance panel.
The workbench requests display synchronization and paces frames at the primary
display's refresh rate at startup (60 Hz fallback). Press **F4** for a 30 FPS ceiling.
The ceiling does not change the simulation step. The frame-time graph covers
120 frames on a 0–50 ms scale. Values refresh about once per second.

To measure rendering throughput, run the Release executable from PowerShell.

```powershell
foreach ($model in 0..3) {
    .\out\release\PistonWorks.exe --benchmark $model | Set-Content -Encoding ascii "out\benchmark-$model.csv"
}
```

Keep other workloads quiet. Models 0–3 are the GT-R, LS7, Aventador and Chiron.
Omitting the model selects the GT-R. The hidden 1080 × 720 workbench orbits the idling engine
with swap synchronization off and waits for GPU completion every frame.
Each of Low, Mid and High warms up for two seconds and produces 15 CSV rows.
Each row covers at least a second. Divide total frames by total seconds to
combine rows. A complete run has 45 data rows. Compare runs on the same
hardware, driver and build. This does not benchmark high RPM or audio.

- Frame duration includes polling and bookkeeping. Section times are elapsed
  milliseconds on the main thread. Render includes GL submission. Present
  includes swap, GPU synchronization in benchmarks and any interactive cap wait.
- CPU uses Windows process time divided by elapsed time and logical processor
  count. RAM is the working set in MiB. The CSV also includes private commit.
- Scene draws and triangles include the backdrop and both cutaway passes,
  excluding UI. Part instances count each component once.
- `--capture-stats` warms up, samples and writes a diagnostic `workbench.bmp`
  in the current directory. It replaces any previous capture.

### Playback with 3D rendering

Run this separately after the throughput tests. Use new output names to keep previous runs.

```powershell
.\out\release\playback_profile.exe | Set-Content -Encoding ascii out\playback.csv
```

This manual check needs a working Windows playback device. It runs all four
presets in sequence at Mid detail in a hidden 1080 × 720 window. Pass a
single model number to repeat just one preset, for example
`playback_profile.exe 0` for the GT-R. The tool requests
swap interval 1 as in interactive mode, with no forced GPU completion. Hidden
windows may present differently from a visible desktop. The real synthesis
worker feeds the driver at zero mix volume. System volume stays unchanged.

Each preset gets four seconds of startup, then ten seconds each of idle,
repeated 0.5 s throttle blips at 80% every three seconds, and full throttle
without external load. Each row reports one phase. The 95th percentile and
worst frame are in milliseconds. `over_33ms` counts frames over 1/30 second.
CPU is averaged over the phase and memory is sampled at its end. Recycled
blocks confirm device activity. Interruptions sum the empty device queue
count (`underruns`) and pending batch overflow count (`overflows`).
The profiler samples these counters at phase boundaries. A worker event near a
boundary can appear in the next phase. They cannot measure speaker output or latency. Check for four
rows per preset and a zero exit code. A nonzero interruption count is reported even when
the tool completes successfully.

For the visible test, leave the test window open and unminimized for about two minutes.

```powershell
.\out\release\playback_profile.exe --desktop | Set-Content -Encoding ascii out\desktop.csv
```

This tests GT-R Mid, W16 Mid and W16 High, each at the normal display rate
and the 30 FPS setting. It uses the interactive frame timer. The four phases
last 4, 4, 7 and 4 seconds respectively. Expect 24 rows, with `detail` 1 for
Mid or 2 for High, `cap` in FPS and `visible` set to 1. In the hidden check
both `cap` and `visible` are zero. At 30 FPS a frame just over 33.33 ms is
normal. Use the duration percentiles and interruption counts to assess stalls.

Use `playback_profile.exe --startup` for a single visible four-second GT-R
startup at the primary display rate. Each invocation starts a fresh process.
All profiles report the slowest frame's one-based index within the phase and
its breakdown from `poll_ms` through `wait_ms`. These are elapsed main thread
times for that one frame. Poll includes loop bookkeeping. The timer starts
after the window, renderer and device have been created.

Use `playback_profile.exe --transitions` to keep a single muted device open
across GT-R, LS7, Aventador, Chiron and GT-R runs at Mid detail. Expect
20 rows over about 96 seconds. Each run starts at display rate, switches
to 30 FPS for idle and blips, then returns to display rate at full throttle.
The test minimizes and restores its own window between idle and blips on
both GT-R runs. It exercises the engine reset and frame pacing code directly.
Keyboard input, file dialogs and speaker output require separate checks.

Use `playback_profile.exe --soak` for three consecutive runs in the same
process without minimizing. Expect 60 rows over about 286 seconds.
Compare working set and private commit at the end of each 20-row sequence.
Keep the window open and leave the scene controls untouched.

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
The first configuration downloads JSON for Modern C++ 3.11.3, GLFW 3.4,
GLM 1.0.1 and Dear ImGui 1.91.9b
from GitHub unless cached locally. CMake verifies SHA-256 hashes. To cache them
for both builds before configuring, run

```powershell
New-Item -ItemType Directory -Force out | Out-Null
curl.exe -fL https://codeload.github.com/glfw/glfw/zip/refs/tags/3.4 -o out/glfw-3.4.zip
curl.exe -fL https://codeload.github.com/ocornut/imgui/zip/refs/tags/v1.91.9b -o out/imgui-1.91.9b.zip
curl.exe -fL https://codeload.github.com/g-truc/glm/zip/refs/tags/1.0.1 -o out/glm-1.0.1.zip
curl.exe -fL https://raw.githubusercontent.com/nlohmann/json/v3.11.3/single_include/nlohmann/json.hpp -o out/json.hpp
```

Generated files are under `out/`. A clean build needs the complete source
tree, including local files pending Git tracking. In a Visual Studio x64 developer prompt you can also run
`cmake --preset debug`, `cmake --build --preset debug` and
`ctest --preset debug --output-on-failure`.

## Checks

- **startup** runs `--version` without graphics.
- **performance** checks sampling windows, averages, peak frame times, memory
  counters, chart wraparound, reset and CSV output.
- **runtime** tests clock behavior at different frame rates, pulse delivery,
  timing controls and settings validation with no UI or graphics dependency.
- **engine** exercises four-stroke motion, clearances, combustion timing,
  pressure, starting, idle, throttle, limiter, stalling and restarting.
- **sandbox** checks presets, dyno runs, synthesis and garage files.
- **garage** uses a temporary folder to check file collisions, malformed
  imports, Windows names, Unicode CSV paths and archive recovery. Run
  `out\release\garage_tests.exe --dialogs` separately on an interactive
  desktop. It opens and cancels native dialogs, selects a temporary export
  name, then reopens the same build. Leave the dialogs alone during the test.
- **physics** checks gas flow, reflections, mixer timing, engine and vehicle models.
- **sound** renders and measures the four dyno sweeps and free revs.
- **audio_device** submits muted audio to Windows across an engine change.
  It skips if a compatible device cannot be opened.
- **controls** exercises keyboard shortcuts and mouse clicks in a headless UI.
- **lab** clicks through all six tools on hidden OpenGL windows at 800 × 560
  and 1280 × 1024. Run `out\release\lab_tests.exe out\lab-previews` with
  a new output directory to capture the tested layouts.
- **geometry** checks indexed triangle winding, normals, assembly transforms,
  group visibility and camera limits independently of OpenGL.
- **workbench** runs `--smoke` to draw, switch detail, resize to 800 × 560
  and shut down. It checks for depth samples from the assembly in both frames.
- **graphics** runs `--probe`. It needs a Windows desktop
  session with an OpenGL 3.3 Core driver. It prints the active renderer and
  driver version, then checks framebuffer readback. A pass confirms basic
  rendering only. Use the benchmark for performance measurements.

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
  blends the transparent housings after opaque geometry.
- `audio/PulseMonitor` counts combustion events. `physics/ExhaustGas` models
  valve flow and runner waves. `audio/Synth` renders the stereo mix, and
  `audio/Output` owns the playback worker and Windows audio buffers.

## Dependencies

OpenGL is linked through the Windows SDK. [GLFW 3.4](https://github.com/glfw/glfw/tree/3.4)
uses the [zlib/libpng license](https://github.com/glfw/glfw/blob/3.4/LICENSE.md).
The GLAD 3.3 loader comes from GLFW's pinned deps directory.
[GLM 1.0.1](https://github.com/g-truc/glm/blob/1.0.1/copying.txt) supplies matrix math.
[Dear ImGui](https://github.com/ocornut/imgui/blob/v1.91.9b/LICENSE.txt)
uses the MIT license. JSON for Modern C++ 3.11.3 handles garage files.
The local packages include third-party notices. The
workbench loads fonts from Windows at runtime and falls back to the built-in
ImGui font when a face is missing.
