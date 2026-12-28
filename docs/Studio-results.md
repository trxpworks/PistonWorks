# Studio development checks

The first Studio preview runs a modified 7.0 L LS7 without turbos, the GT-R V6 and an Aventador SVJ V12. Each uses the same live simulation for sound, moving parts, shifting and instruments. The [approved roadmap](Premium-V8-Studio.md) sets the goals. This record distinguishes simulated values from independent measurements.

## Listening

Start with `out/studio/compare/Studio-three-engines.wav`. The LS7 starts at 0 seconds, the GT-R at 6.25 seconds and the SVJ at 12.5 seconds. Each excerpt keeps the first six seconds of the driving simulation and fades for the last 50 ms. Both channels receive the same gain adjustment. No pitch or timing changes were applied.

For longer pulls use the three `-drive.wav` files in `out/studio/driving`. Each file includes startup, first gear, two upshifts, lift at 6 seconds, braking, a downshift to second at 7.85 seconds and neutral at 9.5 seconds. Listen to the `-rev.wav` files for two free revs. The names for Studio are LS7-Street, GT-R and SVJ. The earlier drives in `out/studio/audio` hold third longer and skip the downshift.

| Engine | Idle at 2.5 s | Free rev peaks | Upshifts in driving clip | Driving peak |
| --- | ---: | ---: | ---: | ---: |
| LS7 Street | 872 rpm | 2,325 and 4,471 rpm | 3.37 and 4.79 s | −10.1 dBFS |
| GT-R | 805 rpm | 2,276 and 4,421 rpm | 3.72 and 5.09 s | −4.4 dBFS |
| SVJ | 961 rpm | 2,678 and 5,320 rpm | 3.34 and 4.48 s | −4.2 dBFS |

On the downshift the LS7 rose from 1,801 to 2,896 rpm, the GT-R from 2,253 to 2,903 rpm and the SVJ from 2,397 to 3,528 rpm. These are readings just before and 600 ms after the command. See `out/studio/driving.log`. The six A/B files passed the WAV read-back and 0.01 dB RMS matching checks. Selected frequency levels are in `out/studio/compare/levels.json`.

Listening impression from the short review copy, downmixed to mono at 16 kHz, is that the LS7 has the lowest, roughest idle and the SVJ rises to the brightest note. The GT-R still has a synthetic sustained tone at higher speed. Shift cuts are easy to hear. Review the original stereo files for balance and detail.

For short comparisons use the commands below with unused directories. Python 3 needs only its standard library. The first half of each A/B clip is the previous configuration. The LS7 reference has turbos disabled, the GT-R uses the continuous exhaust preview and the V12 uses the LP 700-4. These are simulated comparisons. The new sound starts at 2.25 seconds in idle clips and 8 seconds in rev clips.

```powershell
.\out\release\sound_check.exe out\studio-new
python tools\StudioCompare.py out\studio-new out\studio-listening
```

The level check reports peak, RMS and selected frequency levels during a steady 3,000 rpm run. It checks stereo file integrity and headroom. Differences in the shape of the spectrum or the number of firing events cannot establish how closely the sound resembles the real car. No matching, rights-cleared rear recordings with known components were available in the project. Owner listening approval remains open for all three engines.

## Mechanics and sound model

- **LS7.** The street cam is an illustrative profile with 36 crank degrees of overlap at the default phase. The intake opens at 342° and closes at 568°. Exhaust opens at 156° and closes at 378°. Angles start at firing top dead centre. The valve motion, exhaust control volume and solver use the same schedule. The controller targets 900 rpm. Simulated idle varied from 847 to 910 rpm between 2 and 4 seconds. The bank orientation now places adjacent pairs on shared journals.
- **Residual gas.** The overlap calculation blends intake and exhaust pressure and estimates dilution from valve opening, time, pressure and previous burn energy. It does not solve a complete reacting flow network. [Sandquist et al. on idle overlap](https://doi.org/10.4271/972936) and [residual gas measurements](https://doi.org/10.4271/2004-32-0029) informed which effects to consider. The coefficients are original estimates.
- **Exhaust.** The existing valve flow calculation, delay lines, impedance junctions and muffler losses feed bank-specific filtering. The new Studio LS7 and SVJ mix delayed pressure between banks. A small energy reservoir estimated from recent injection evaporates into a hot exhaust on lift. A threshold produces short expansion pulses. The reservoir is an acoustic estimate, with no chemical kinetics or feedback into shaft power. Related methods include [linear acoustics with nonlinear sources](https://doi.org/10.4271/2005-01-2358) and [exhaust boundary reflections](https://doi.org/10.4271/970504).
- **GT-R.** Retains the turbo, fuel cut and bank interaction model. Adds load-sensitive port sound and the lift model. Earlier comparison files remain available. Further calibration needs evidence for boost transients, bypass noise and exhaust geometry.
- **SVJ.** The previous Aventador remains a separate configuration. The SVJ uses a 95 × 76.4 mm cylinder, 11.8 compression, a shorter effective outlet, separate intake filling estimates and an assumed 8,700 rpm limiter. The model uses alternating banks with paired crank journals. Factory cylinder numbering, actual firing order, valve timing and pipe lengths are unverified. The schematic valve gear and housing are for inspection, not engineering drawings.
- **Vehicle.** The three cars share an illustrative six-speed vehicle and automatic clutch. Shift time is 140 ms. The simulation reduces throttle during shifts and restores it over the last 35 ms. Clutch torque feeds back into the running engine. Road noise follows vehicle speed. The gear ratios, road performance and drivetrain sounds are generic estimates.

## Calibration and verification

| Simulated candidate | Peak mechanical hp | Peak Nm | Firing events per second at 3,000 rpm |
| --- | ---: | ---: | ---: |
| LS7 Street | 498.8 | 628.5 | 200 |
| GT-R | 547.3 | 635.8 | 150 |
| SVJ | 760.8 | 719.0 | 300 |

The [SVJ specifications](https://new.lamborghinigeneve.ch/en/models/aventador/aventador-svj/) give 566 kW at 8,500 rpm and 720 Nm at 6,750 rpm. Those two points guided the filling correction. The simulated values at those speeds were about 567 kW and 719 Nm. This fits two targets and requires independent checks elsewhere. See [earlier calibration](Physics.md) for the GT-R and base LS7.

- `out/studio/baseline.log` records 14 passing tests after moving the paused crank test click inside the resized slider. The old source archive in `out/studio/before.zip` includes untracked sources.
- `out/studio/release.log` records 14 passing Release tests after the Studio changes. Additional checks cover crank pin alignment over 720°, counts per bank, gear load, hot lift and recovery, old and new garage files and UI switching. The existing 1 ms simulation step remains in place.
- `out/studio/final-ui` contains real OpenGL captures on hidden 800 × 560 and 1280 × 1024 windows. First-time usability still needs observation with a person. No physical keyboard latency measurement was made.
- `out/studio/packages.log` records portable and installer extraction, byte matching, existing-directory refusal, launch, graphics and smoke checks. Both packages use the existing dependency notices. No third-party library was added. Clean-account installation, licensing review for distribution and signing are open.

## Windows playback and responsiveness

The profiler uses hidden 1280 × 1024 OpenGL windows on the GT 610, medium detail, camera motion, a real 48 kHz Windows output device and zero final volume. Each engine starts with a fresh output device. The 30 FPS run spends 5 seconds on startup and 65 seconds each at idle, on repeated blips and on driving, shifting, lifting and braking. At 60 FPS the phases last 4, 4, 7 and 4 seconds. All logs below are in `out/studio`. No test changed the Windows volume setting.

The initial ten-minute run in `profile.csv` had 26 interruptions, including a frame lasting 3.71 seconds while other work ran. Its visible column incorrectly indicated a visible window. The profiler now reads the GLFW attribute. The initial short run in `profile60.csv` had three interruptions. With no concurrent development work, `studio60-repeat.csv` had none and `studio-repeat.csv` still had one GT-R underrun during a pull. Its worst frame took 76.83 ms with 72.79 ms spent waiting.

The revised loop submits a second simulation update during the 30 FPS wait when there is time. The audio worker starts with five 512-frame blocks and skips the expired beginning of a long catch-up packet when playback drains. The simulation still processes all events. The release test deliberately stopped submissions for 250 ms. The device recorded one underrun and recycled 41 blocks on recovery. `timing-build.log` records all 14 tests passing and `timing-packages.log` verifies both rebuilt packages. The synth and engine configuration used for the WAVs are unchanged.

| Final build | Audio interruptions | Worst startup frame | Worst later frame | Highest phase p99 frame | Highest phase p95 queue |
| --- | ---: | ---: | ---: | ---: | ---: |
| 30 FPS, 600 s, `studio-timing.csv` | 0 | 44.10 ms | 43.32 ms | 33.82 ms | 96.50 ms |
| 60 FPS, 57 s, `studio60-timing.csv` | 0 | 70.64 ms | 17.27 ms | 32.81 ms | 128.68 ms |
| 60 FPS, 57 s, `studio60-final.csv` | 0 | 31.55 ms | 23.50 ms | 17.19 ms | 75.41 ms |

The 30 FPS run met the 99% frame budget in every phase. The phase-end working sets stayed below 46 MiB. The highest phase p99 for time to synthesize the equivalent of 512 frames was 0.68 ms or less across the three final runs. This estimate samples packet timings once per frame. The muted runs detect buffer failures. Check the full-volume signal for clipping separately using the offline WAVs at the default mix. These runs cannot establish stability during severe system stalls.

The queue estimate includes worker time and full buffers flagged in Windows. It excludes keyboard polling, partial blocks, downstream device processing and speaker delay. One 60 FPS LS7 run exceeded the 100 ms goal in the queue alone. The same build reached 75.42 ms or less on repeat. The combined delay target remains open.

`response.csv` measures the offset within generated PCM from a full throttle step. The profiler copies the complete idling simulation and synth at 60 different starting instants per engine per batch rate. It compares continued idle against the first different stereo sample at default volume. At 30 and 60 batches per second the worst offset across 360 trials was 0.292 ms. This detects even a one-count difference and says nothing about when a person hears a change. In the revised 30 FPS loop, the extra update usually produces closer to 60 batches per second.

Reproduce with `out\release\playback_profile.exe --studio`, `--studio60` and `--response` separately. Save stdout to a fresh CSV and stderr to a separate log for each run. Check individual phases and the interruption columns even when the process succeeds. Repeat with a visible window and measure input through physical output before making latency claims.
