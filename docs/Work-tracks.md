# PistonWorks work tracks

## Full scope by track

The original six stages and 24 phases are preserved below. Each row separates simulation work from what the user sees and controls. Shared infrastructure and release work are identified explicitly. Use the [handoff](Handoff.md) for current progress and [project decisions](Project.md) for the owner's priorities. A phase appearing here does not mean it has passed acceptance.

### Stage 1 · Foundation · v0.1 technical prototype

| Phase | Physics, audio and shared engineering | UI and inspection |
| --- | --- | --- |
| 1. Development environment | Install the compiler, CMake, Git and dependencies. Establish the Windows repository and build system. | Verify the workbench starts on the target PC. |
| 2. Application architecture | Separate physics, rendering, audio, UI and resource systems. Define commands and snapshots. | Read snapshots and send user commands. |
| 3. 3D rendering engine | Shared OpenGL renderer, camera, lighting, materials and procedural meshes. | Interactive camera and engineering inspection controls. |
| 4. Performance infrastructure | Frame timing, CPU profiling and memory tracking. | Diagnostic overlays and performance charts. |

### Stage 2 · Core engine simulation · v0.2 first running engine

| Phase | Physics and shared geometry | UI and inspection |
| --- | --- | --- |
| 5. Mechanical geometry | Generate pistons, connecting rods, crankshaft, cylinders and engine block. | Inspect, isolate and reveal internal components. |
| 6. Mechanical simulation | Slider-crank kinematics, firing orders and synchronized crank, piston, cam and valve movement. | Crank position, slow motion, pause and stepping. |
| 7. Combustion simulation | Four-stroke cycles, cylinder pressure, torque generation, friction and inertia. | Cylinder strokes, pressure, volume and shaft readings. |
| 8. Engine operation | Starter motor, ignition, throttle, idle control, stalling and rev limiter. | Starting, throttle, brake load, reset and operating status. |

### Stage 3 · Acoustic simulation · v0.3 audio demonstration

| Phase | Physics and audio | UI and inspection |
| --- | --- | --- |
| 9. Audio infrastructure | Low-latency output, buffering and synchronization with simulation time. | Device availability and interruption counts. |
| 10. Combustion acoustics | Generate individual pressure pulses from each cylinder's combustion and valve flow. | Use the GT-R idle and free revs as the first listening check. |
| 11. Exhaust acoustics | Manifold interactions, resonance, reflections and muffler attenuation. | Exhaust length, diameter and muffler controls. |
| 12. Sound refinement | Intake and mechanical noise, filtering, spatial effects and audio optimization. Keep synthesis fully procedural. | Mixer, source levels and stereo balance. Compare versions at matched levels. |

### Stage 4 · Engine customization · v0.4 engine sandbox

| Phase | Physics and audio | UI and inspection |
| --- | --- | --- |
| 13. Engine configurations | Start with the GT-R V6. Include the twin-turbo LS7 V8, Aventador V12 and Chiron Super Sport W16 by v1.0. The original inline, V and boxer plan now puts additional inline and boxer layouts after v1.0, followed by rotary engines as a separate mechanical model. | Choose presets and inspect each layout. |
| 14. Component customization | Bore, stroke, compression ratio, camshafts, valves and firing order. Validate real-world component limits. | Component editor, basic and advanced modes, valve lift graph and draft comparison. |
| 15. Forced induction and ECU | Turbochargers, superchargers, boost control, fuel maps and ignition tuning. | Induction selection, boost settings and editable ECU maps. |
| 16. Thermodynamics and dyno | Cooling, temperatures, horsepower and torque measurement. Include optional realistic damage and failures. Damage persistence remains undecided. | Live health, wear and failure indicators, dyno charts and comparisons. |

### Stage 5 · Complete sandbox · v0.5 feature-complete alpha target

| Phase | Physics and shared engineering | UI and inspection |
| --- | --- | --- |
| 17. Transmission simulation | Clutch, gear ratios, final drive and automatic/manual shifting. | Clutch, gearbox and shift controls. |
| 18. Vehicle simulation | Vehicle mass, traction, aerodynamic resistance and acceleration. | Virtual vehicle setup, launch controls, speed, distance and timed milestones. |
| 19. Professional interface | Connect the engine, dyno, vehicle and renderer through consistent data and units. | Graphical engine editor, component panels, dyno interface and interactive 3D inspection. |
| 20. Garage and persistence | Engine presets, local saves, import/export and versioned shareable configuration files. | Garage, naming, loading, saving, confirmations and error feedback. |

### Stage 6 · Release engineering · v1.0 public release target

| Phase | Shared engineering and release work | UI and inspection |
| --- | --- | --- |
| 21. Performance optimization | Benchmark on the owner's PC. Optimize rendering, physics and audio. Reduce graphics quality first if needed. | Check input response, frame times and audio interruptions during live use. |
| 22. Quality assurance | Test edge cases, invalid configurations, stability, numerical accuracy and audio artifacts. | Test layouts, keyboard focus, errors, file dialogs and long sessions. |
| 23. Distribution | Portable builds, installer, clean-machine tests, documentation, tutorials and licensing notices. | Verify first launch, help and setup instructions. |
| 24. Commercial launch | Original scope includes a landing page, feedback collection, demand validation and monetization evaluation. Release channel and commercial decisions remain open. | Prepare public-facing material only when the owner decides to launch. |

## Working guidance

## Physics-heavy work • High

The initial calibration and regression pass is complete. [Results and remaining limits](Physics.md) cover the items below. Independent dyno traces and audio hardware measurements are still open.

Own the numerical model in `src/physics` and signal generation in `src/audio/Synth.cpp`. Keep tests independent of the window and audio hardware.

1. Check firing intervals, valve motion and crank geometry for all four presets. Document assumed dimensions and firing orders.
2. Calibrate airflow, boost, combustion, thermal and damage models against reference curves. Investigate the Aventador power shortfall before treating the dyno as accurate.
3. Check clutch, gearing, traction and acceleration at different frame rates. Keep the 1 ms vehicle step inside RoadTest.
4. Test pulse timing, clipping and resonance through startup, idle and limiter operation.

Run `ctest --preset release -L physics --output-on-failure` after rebuilding. The sandbox test also exercises synthesis and saved builds.

## UI-only work • Medium

Own presentation in `src/ui`. Use existing snapshots and commands. Keep units, simulation defaults, solver timing, audio math and saved file formats unchanged.

1. Check the workbench and all six Lab tabs at 1280 × 1024 and the minimum window size. Check scrolling, keyboard focus and readable units.
2. Refine the basic and advanced editor, dyno curves and vehicle result displays. Show missing measurements as pending.
3. Check garage errors, confirmation messages, mixer feedback and the optional damage indicator. Verify that changing tabs preserves the draft.

Run `ctest --preset release -L ui --output-on-failure` after rebuilding. The Lab test uses the real renderer on hidden windows at 800 × 560 and 1280 × 1024. It checks draft isolation, cam selection, scrolling through the advanced editor, sweeps, vehicle launch, text input and application of the draft. Use `out\release\lab_tests.exe out\new-lab-previews` for visual checks. The captures use a disabled mixer and leave garage files untouched. Interactive file dialogs and sustained live playback with 3D rendering still need testing.

## Integration and release

Changes to commands, snapshots, units, configuration, rendering geometry or audio output cross the boundary. Agree on the data and units first, test the model, then connect the UI. Run `build.cmd release` for the full suite including GPU checks. Check real audio playback and frame times on the target PC before distribution.

The four presets are engineering previews. The [local package checks](Release.md) cover the installer payload, portable ZIP and third-party notices. Clean-machine testing, license review, publication and feedback collection are separate release tasks.
