# Phase 4 preview baseline

[Raw samples](gt610-preview.csv) from the Windows x64 Release build on the
Core i3-3220 (2 cores, 4 logical processors), GeForce GT 610, NVIDIA driver
391.35, 4 GB system RAM. The [benchmark procedure](../README.md#performance)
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
