# Performance baselines

## Stage 2 • VR38DETT at idle

[Stage 2 measurements](gt610-v6.csv) were taken on the same i3-3220 and
GT 610 described below. The Release benchmark starts the six-cylinder
simulation, settles for four simulated seconds and orbits at 1080 × 720.
Each scene frame contains 689 part instances in 16 draws. The block is
at 13% opacity, with timing drives on and intake/exhaust runners hidden.
All settings use the same pressure, motion and valve calculations.

| Detail | Triangles | Mean ms | Worst ms | Uncapped FPS | Peak sampled working set |
|---|---:|---:|---:|---:|---:|
| Low | 102,449 | 3.78 | 53.56 | 264.9 | 51.59 MiB |
| Mid | 215,601 | 5.53 | 6.87 | 180.8 | 50.69 MiB |
| High | 355,377 | 8.14 | 32.13 | 122.9 | 50.93 MiB |

Mid is the default. One of the 45 sampling intervals recorded a maximum
above the 33.33 ms target. It occurred on Low, and these samples cannot
identify the cause. The result covers GPU-synchronized offscreen rendering
at idle. It does not establish visible refresh rate, full-throttle performance,
future audio cost or long-term memory stability.

## Phase 4 • historical single-cylinder preview

[Raw samples](gt610-preview.csv) from the Windows x64 Release build on the
Core i3-3220 (2 cores, 4 logical processors), GeForce GT 610, NVIDIA driver
391.35, 4 GB system RAM. Commit `327f56e` contains the original preview.
The [benchmark procedure](../README.md#performance)
uses a hidden 1080 × 720 window and a rotating camera. The clock drives one
slider-crank assembly. Each frame submits 65 instances in 9 scene draws,
including backdrop and sleeve passes.

| Detail | Triangles | Mean ms | Worst ms | Uncapped FPS | Peak sampled working set |
|---|---:|---:|---:|---:|---:|
| Low | 8,001 | 1.36 | 8.23 | 732.7 | 50.36 MiB |
| Mid | 22,209 | 1.59 | 23.15 | 628.4 | 49.41 MiB |
| High | 43,521 | 1.95 | 5.72 | 512.2 | 49.01 MiB |

All measured frames fell below the 33.33 ms budget during this run. The
monitor refreshes at 60 Hz. These rates describe offscreen work completed
with a GPU wait on each frame. They do not measure visible refresh, audio
or loaded engine physics.

Private commit started at 52.14 MiB and ended at 51.30 MiB. No sustained
growth appeared over these 45 intervals. A longer stability run is still
needed for release testing. Repeat measurements before attributing a single
slow frame to mesh detail.
