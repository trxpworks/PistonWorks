# Phase 21 performance baseline

See [Studio measurements](Studio-results.md) for the later three-engine preview at 1280 × 1024.

28 December 2026 · Windows x64 Release preview 0.5 · Core i3-3220 (4 logical processors), 4 GB RAM, GeForce GT 610, OpenGL 3.3 NVIDIA 391.35. Desktop 1280 × 1024 at 60 Hz. Both checks use a hidden 1080 × 720 client. The source for the workbench, renderer, simulation and audio was unchanged throughout.

See the [benchmark commands](../README.md#performance). Local evidence is in `out/phase21-baseline/`. Retain the CSVs and logs when rerunning. These are single runs on this PC. Background work and driver scheduling can affect individual frames.

## Rendering at idle

The existing Release executable ran `--benchmark 0` through `--benchmark 3` sequentially. Each `silent-N.csv` contains 15 measured intervals per detail level after two seconds of warmup. No playback, swap interval zero, GPU completion forced every frame. FPS uses total frames divided by total recorded seconds. CPU is time-weighted across the process as a percentage of total logical CPU capacity. Working set is the largest sampled resident size. Simulation and present are frame-weighted wall times.

| Engine | Detail | FPS | Mean ms | Worst ms | Sim ms | Present ms | CPU % | Working set MiB |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| GT-R V6 | Low | 270.3 | 3.70 | 20.95 | 0.016 | 3.29 | 31.3 | 50.3 |
| GT-R V6 | Mid | 177.9 | 5.62 | 27.18 | 0.022 | 5.18 | 23.8 | 49.9 |
| GT-R V6 | High | 123.4 | 8.10 | 29.63 | 0.028 | 7.66 | 24.2 | 50.1 |
| LS7 V8 | Low | 321.6 | 3.11 | 4.64 | 0.014 | 2.82 | 24.7 | 51.9 |
| LS7 V8 | Mid | 208.7 | 4.79 | 7.27 | 0.019 | 4.49 | 24.7 | 51 |
| LS7 V8 | High | 136.6 | 7.32 | 23.94 | 0.029 | 6.94 | 24.4 | 51.4 |
| Aventador V12 | Low | 223.4 | 4.48 | 26.83 | 0.024 | 4.06 | 24.6 | 51.9 |
| Aventador V12 | Mid | 125.6 | 7.96 | 24.17 | 0.041 | 7.42 | 23.3 | 50.4 |
| Aventador V12 | High | 82.3 | 12.15 | 14.48 | 0.047 | 11.71 | 24.9 | 50.5 |
| Chiron W16 | Low | 171.4 | 5.83 | 26.81 | 0.037 | 5.30 | 24.2 | 52.1 |
| Chiron W16 | Mid | 99.4 | 10.06 | 11.55 | 0.049 | 9.59 | 24.9 | 48.2 |
| Chiron W16 | High | 61.8 | 16.18 | 17.09 | 0.074 | 15.67 | 24.9 | 48.4 |

Present includes the GPU wait and buffer swap. Together these accounted for 89–97% of average frame time. This is elapsed time, not a GPU utilization reading. The W16 went from 555,057 scene triangles at Mid to 923,313 at High. Its mean frame time rose from 10.06 to 16.18 ms, close to the 16.67 ms available per refresh at 60 Hz. Individual spikes also occurred on lighter scenes. The idle simulation averaged under 0.08 ms per frame in all twelve cases.

## Simultaneous 3D and Windows playback

The separate `playback_profile` tool ran with Mid detail and the default simulation step. The live 48 kHz stereo worker submitted buffers at zero final mix volume. The tool requested swap interval 1 without forcing GPU completion. Rates exceeded 60 FPS, so the hidden window did not reproduce desktop refresh pacing. Do not compare its FPS directly with the synchronized GPU waits in the silent benchmark.

The first run (`live.csv`) used four seconds of startup and ten seconds each of idle, repeated blips and unloaded full throttle per engine. The CPU column covers the process including the worker. Memory is the working set at the phase boundary. P95 is the frame time within which 95% of frames completed.

| Engine | Phase | FPS | P95 ms | Worst ms | CPU % | MiB | Peak rpm | Recycled blocks | Interruptions |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| GT-R V6 | startup | 206.1 | 5.04 | 44.44 | 46.4 | 93.8 | 854 | 360 | 0 |
| GT-R V6 | idle | 206.3 | 5.03 | 5.21 | 25.6 | 92.9 | 837 | 938 | 0 |
| GT-R V6 | blips | 206.2 | 5.06 | 17.86 | 25.2 | 92.9 | 5490 | 919 | 1 |
| GT-R V6 | full | 206.8 | 5.04 | 5.35 | 25.5 | 92.4 | 7048 | 938 | 0 |
| LS7 V8 | startup | 234.0 | 4.35 | 10.01 | 25.4 | 74.8 | 886 | 360 | 0 |
| LS7 V8 | idle | 232.4 | 4.41 | 5.04 | 25.8 | 74.8 | 849 | 938 | 0 |
| LS7 V8 | blips | 232.9 | 4.40 | 4.80 | 25.8 | 74.8 | 6229 | 938 | 0 |
| LS7 V8 | full | 232.9 | 4.39 | 4.68 | 25.7 | 74.8 | 7041 | 938 | 0 |
| Aventador V12 | startup | 142.4 | 7.09 | 9.79 | 26.1 | 75.0 | 1015 | 360 | 0 |
| Aventador V12 | idle | 142.8 | 7.09 | 7.47 | 25.4 | 75.0 | 967 | 938 | 0 |
| Aventador V12 | blips | 142.5 | 7.12 | 18.66 | 24.7 | 75.0 | 6441 | 937 | 0 |
| Aventador V12 | full | 142.6 | 7.10 | 7.57 | 26.4 | 75.0 | 8524 | 938 | 0 |
| Chiron W16 | startup | 106.3 | 9.53 | 9.88 | 26.3 | 75.1 | 845 | 360 | 0 |
| Chiron W16 | idle | 106.9 | 9.52 | 9.78 | 25.8 | 75.1 | 831 | 938 | 0 |
| Chiron W16 | blips | 106.9 | 9.52 | 9.63 | 25.8 | 75.1 | 5416 | 938 | 0 |
| Chiron W16 | full | 106.6 | 9.53 | 9.96 | 26.0 | 75.1 | 7135 | 938 | 0 |

The only frame over 33.33 ms was at GT-R startup. The single reported interruption came later during GT-R blips, where the worst frame was 17.86 ms. The counter combines device queue starvation and pending packet overflow. It is sampled on push and can lag by a frame. These measurements cannot identify which condition occurred or establish whether an interruption would have been audible.

Two isolated GT-R repeats (`gtr-1.csv`, `gtr-2.csv`) logged zero interruptions across 68 more seconds. Worst blip frames were 5.64 and 5.70 ms. Both runs had startup spikes (41.87 and 55.95 ms), and the first had a 45.31 ms frame at full throttle. The interruption remains unexplained. The initial four-preset run averaged 26.3% process CPU with a largest phase-end working set of 93.8 MiB. Neither run length nor sampling frequency is sufficient to rule out long-session memory growth.

## Visible desktop and frame timing

The next two runs used a visible 1080 × 720 workbench and muted stereo playback. Each setting included four seconds of startup, four of idle, seven of free blips and four at full throttle. The profiler requests swap interval 1 in both runs. The original default relied on that alone. Its optional F4 setting used a separate sleep after each frame. The new timer waits only for the time still available after swapping buffers, carries small timing errors forward and resets after long stalls. The simulation still advances in 1 ms steps.

The table compares `out/phase21-desktop/desktop.csv` with `out/phase21-paced/desktop.csv`. The first run's default rows have cap 0. The new default uses the primary display refresh rate at startup. FPS and CPU cover each 19-second run, including startup. The last three columns show the highest phase P95, worst frame and total empty playback queue events with the new timer.

| Engine | Detail | Target | Old FPS | New FPS | Old CPU % | New CPU % | P95 ms | Worst ms | Underruns |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| GT-R V6 | Mid | 60 | 169.22 | 59.91 | 25.97 | 1.91 | 17.54 | 43.35 | 0 |
| GT-R V6 | Mid | 30 | 21.4 | 30.00 | 0.78 | 1.51 | 34.32 | 34.35 | 0 |
| Chiron W16 | Mid | 60 | 94.13 | 59.84 | 25.58 | 4.16 | 17.64 | 34.08 | 0 |
| Chiron W16 | Mid | 30 | 21.57 | 30.00 | 1.86 | 2.77 | 34.15 | 36.42 | 1 |
| Chiron W16 | High | 60 | 59.44 | 59.38 | 25.74 | 34.87 | 17.49 | 33.00 | 0 |
| Chiron W16 | High | 30 | 21.48 | 30.00 | 1.56 | 1.11 | 34.18 | 34.32 | 0 |

The earlier visible test showed no interruptions. Both runs had zero pending packet overflows. The new timer improved the 30 FPS setting and reduced CPU use at Mid. High detail on the W16 left little headroom at 60 Hz and CPU use increased. Keep the default at Mid. A single run cannot establish a precise CPU saving. Frame counts measure application submissions, not physical scanout or input latency.

The paced W16 Mid run showed one empty device queue at full throttle with F4 on. Three 512-frame buffers at 48 kHz span 32 ms, less than one 30 FPS update. This is a plausible risk, not a confirmed explanation for the earlier GT-R event. The audio worker and device were exercised at zero mix volume throughout.

## Playback follow-up

The worker now waits for a fourth 512-frame block when starting or recovering on packets longer than 1,024 frames. This gives 42.7 ms of queued data and can add one update of startup delay at 30 FPS. The steady 60 FPS path still starts with three blocks. The new device test feeds 45 W16 updates over 1.5 seconds and checks the 1,500 simulation ticks, block recycling and packet overflows. It reports underruns separately so scheduling noise is visible.

The next desktop run (`out/phase21-preroll/desktop.csv`) used the GT-R fuel-cut model and preceded the subsequent exhaust mixing change. The three 30 FPS cases averaged 30.00 FPS each. Across 57 seconds at this setting there were zero underruns and zero overflows. The worst frame was 34.35 ms. This short run cannot establish long-session reliability.

At 60 Hz the W16 averaged 59.93 FPS at Mid and 59.33 at High. The GT-R averaged 56.74 including a 975.80 ms startup frame. One underrun was observed in that startup phase. Idle and both throttle phases had no interruptions. The 60 Hz GT-R idle, blips and full-throttle averages were 59.45, 60.00 and 60.00 FPS. All six cases had zero pending packet overflows.

## Repeated GT-R startup checks

After the exhaust mixing change, four fresh `playback_profile.exe --startup` processes ran the visible GT-R Mid scene for four seconds each. See `out/phase21-startup/launch-1.csv` through `launch-4.csv`. Timing begins after window, renderer and audio device initialization. All four recycled 359–360 blocks without any underruns or overflows. Their averages were 59.59–59.69 FPS. None reproduced the 975.80 ms frame.

Frame 2 was the slowest in all four runs. Total frame times were 42.89, 37.29, 43.49 and 43.08 ms. The draw call, including GL submission and error checking, accounted for 36.83–43.04 ms. Each simulation plus audio push took under 0.13 ms on those frames. A stall inside a driver call can include scheduling or GPU waits. The larger outlier was measured before section timing was available and remains unexplained. Avoid increasing audio latency for ordinary frames to cover a stall of this length.

## Phase 22 transition check

The app now resets the playback worker once on minimize and resets the wall clock on restore. This keeps minimized wall time out of simulation updates. The visible `--transitions` test used a single muted audio device for GT-R, LS7, Aventador, Chiron and GT-R in sequence. Each engine used Mid detail. The profiler switched between 60 and 30 FPS twice per engine and minimized its own window for at least 350 ms before each GT-R blip phase. It invoked the same reset operation directly, without sending keys or invoking Lab controls.

`out/phase22-switch/run.csv` contains 20 phases covering about 95 seconds of active rendering. The 60 Hz portions averaged 59.95 FPS, and the capped portions averaged 30.00 FPS. The driver recycled 8,797 blocks. No underruns or packet overflows were reported. The process working set rose from 44.86 MiB at the first GT-R startup to 54.27 MiB on the W16 and ended at 54.28 MiB after returning to the GT-R. Repeat the complete sequence within one process before drawing conclusions about memory growth. This run did not measure speaker latency, user input or long-session stability.

### Three sequences with one device

`playback_profile.exe --soak` repeats the transition test three times without minimizing. The initial run (`out/phase22-soak/run.csv`) includes 60 phases and 285.61 seconds. All three passes used one window, one renderer and one playback worker. Each sequence started at the display rate, switched to 30 for idle and blips, then returned to the display rate for full throttle on each engine.

| Sequence | Final working set MiB | Final private commit MiB | Recycled blocks | Underruns | Overflows |
| --- | ---: | ---: | ---: | ---: | ---: |
| 1 | 50.40 | 51.61 | 8,845 | 1 | 0 |
| 2 | 50.36 | 51.52 | 8,845 | 0 | 0 |
| 3 | 50.36 | 53.52 | 8,843 | 1 | 0 |

Resident memory stabilized after the first pass. The last private commit increased by 2 MiB, so this check cannot rule out a slow leak. The W16 at 60 FPS had one underrun at full throttle and the V12 at 30 FPS had one at idle. The slowest frames in those phases were 22.41 and 39.11 ms. The old startup logic could leave only 32 ms in the device when switching to slower updates.

### Packaged preview retest

The packaged version starts or recovers with four buffers at all frame rates. That raises minimum queued audio at the 60 FPS setting from 32 to 42.67 ms. It can cost one extra update at startup and leaves room to switch to 30 FPS. Actual input-to-speaker latency has not been measured.

The same visible test was repeated with the revised GT-R synthesis and buffering in `out/phase23-soak/run.csv`. All 60 phases completed. The worker recycled 26,518 blocks over 285.44 seconds and reported zero underruns and zero overflows. The slowest single frame took 75.81 ms. The end-of-pass working sets were 50.047, 50.047 and 50.043 MiB. Private commit ended each pass at 53.20, 52.66 and 52.65 MiB. These results show no sustained growth over three passes. One clean run with muted output cannot guarantee uninterrupted speaker playback, establish which change was responsible, or rule out longer-term issues.
