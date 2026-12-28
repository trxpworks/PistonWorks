# What PistonWorks should become

A Windows x64 engineering workbench for building, inspecting, hearing and testing engines in real time. The owner wants to understand what a component change does by seeing the mechanism move, hearing the difference and measuring the result on the dyno and in a vehicle.

## Decisions from the project owner

The [approved Studio plan](Premium-V8-Studio.md) sets the current delivery order. Studio starts with a naturally aspirated LS7 street build, then the GT-R and Aventador SVJ. The earlier configurations below remain available through the legacy workbench. The first Studio release focuses on listening, inspection and driving. The owner will judge each engine after the technical checks.

- Start with the Nissan GT-R VR38DETT V6. The first library also includes a Chevrolet 7.0 L LS7 with aftermarket twin turbos, a Lamborghini Aventador 6.5 L V12 and a Bugatti Chiron Super Sport 8.0 L W16. Additional engine layouts come after 1.0.
- Target the owner's PC first. The working baseline is a Core i3-3220, 4 GB RAM, GeForce GT 610 and 1280 × 1024 display. Verify performance on the machine. Reduce graphics detail first if resources run short.
- Keep mechanical internals synchronized with crank position, valve motion, firing order and combustion. Expose plausible real-world component choices with basic and advanced tuning, forced induction, fuel and ignition maps, cooling and optional damage.
- Generate engine audio from simulation data. Changes to firing order, load, valve flow, turbo hardware, exhaust dimensions and muffling should be audible. No loops of recorded engines. Recordings can support comparison. Preserve each engine's identity from starter through idle, throttle blips, sustained runs, limiter and lift-off.
- Provide realistic 3D inspection, a component editor, comparative dyno and virtual vehicle tests, clutch and shifting controls, a local garage and versioned shareable builds.
- Make starting and revving easy for a first-time user. Follow AngeTheGreat's Engine Simulator throttle controls and keep advanced settings out of the way during a first run.
- Damage persistence, licensing, release channel, monetization and publication remain undecided. Keep local previews distinct from a public release.

## Roadmap and evidence

The [full project scope](Work-tracks.md) maps all 24 original phases to physics and UI work, including shared engineering and later scope decisions.

| Version | Scope |
| --- | --- |
| 0.1 | C++20, CMake, OpenGL, modular runtime, profiling and diagnostics |
| 0.2 | Moving internals, four-stroke gas cycle, torque, starter, idle, stalling and limiter |
| 0.3 | Stereo output, continuous runner pressure and flow, exhaust, intake and moving parts |
| 0.4 | Engine library, component tuning, boost, thermal model and dyno |
| 0.5 | Transmission, vehicle, workbench, editor and garage |
| 1.0 | Target-PC profiling, stress tests, portable build, installer, help and notices. Public launch and feedback collection depend on the owner's release decision. |

This is a roadmap, not a completion checklist. The current Windows preview spans multiple stages. Outstanding work includes listening approval, independent calibration, UI refinement, complete target-hardware checks and release engineering.

## Sound acceptance

Use GT-R idle and a pair of free throttle blips as the first listening check. Compare versions at matched level, then test high load, rapid changes, custom builds and the other three engines. The owner described earlier versions as buzzy, dull and motorcycle-like at idle. A single frequency ratio cannot establish realism. Check transients, pitch, body, exhaust texture and differences between engines. Keep the sound tied to engine state across render rates. Report dropouts, clipping, device availability and CPU costs separately from listening impressions.
