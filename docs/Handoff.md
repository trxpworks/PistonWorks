# PistonWorks Studio handoff

Review the [24-phase scope](Work-tracks.md), [goals](Project.md), and local changes before editing. This Windows x64 preview spans multiple stages. Many sources remain untracked. Do not rely on Git history alone.

## Studio preview

Follow the [approved ten-stage roadmap](Premium-V8-Studio.md) and [Studio results](Studio-results.md). The owner chose the street-cam LS7, GT-R and Aventador SVJ, with early LS7 listening previews. Each engine requires passing technical checks and the owner's listening approval. The existing stage numbers below refer to the broader 24-phase project.

- **Baseline and mechanics, stages 1–3.** Preserved the source tree, reproduced the manual crank test failure and fixed its click location. All 14 baseline tests passed. New LS7 valve overlap drives a residual gas estimate. Paired crank pins are checked across the V8 and Studio V12 cycles.
- **Audio and driving, stages 4–5.** Earlier LS7 candidates are in `out/studio/listen1` and `listen2`. Keep the final candidate WAVs in `out/studio/audio`. The shared live six-speed uses an assisted clutch. The hot lift model is an acoustic estimate.
- **Studio, stages 6–7.** Run `out/release/PistonWorks.exe` for Studio or add `--workbench` for older tools. Press S, hold W to rev, or press Up for first gear and hold R. Shift with Up and Down. B brakes, N selects neutral. The three Studio presets share one screen. More opens parts, cylinders, waveform or sound. F1 opens the guide.
- **GT-R, SVJ and packaging, stages 8–10.** Separate configurations preserve original version 1 garage presets. The GT-R reuses the previous boost model. The SVJ uses a paired crank and two new power calibration points. Its factory firing order and exhaust are unverified. Release passed 14/14, including repeated changes at 800 × 560 and 1280 × 1024. Both packages passed extraction and smoke checks. Logs and captures are in `out/studio`.
- **Final listening files.** Start with `out/studio/compare/Studio-three-engines.wav` in LS7, GT-R, SVJ order. Each has an idle and rev A/B in the same folder. The newer `out/studio/driving/*-drive.wav` files add braking and a verified downshift at 7.85 seconds. Keep the earlier versions for comparison.
- **Playback follow-up.** After 26 interruptions under system load and one in a quieter repeat, added an intermediate simulation update at 30 FPS, a fifth startup buffer and bounded catch-up after a drain. The new build passed 14/14, including forced recovery. The ZIP and installer passed again. See `out/studio/timing-build.log` and `timing-packages.log`. The 600-second 30 FPS run and two 57-second 60 FPS runs at 1280 × 1024 had zero interruptions on the new build. These used a hidden window and muted device. One 60 FPS run showed a 129 ms LS7 queue estimate, dropping to 76 ms on repeat.
- **Still open.** Collect a separate listening verdict for each engine and observe first use. Measure physical input to sound and investigate startup queue variation. Verify model assumptions against independent measurements. Keep physics and UI changes in separate passes. Use Medium for QA and UI and High for acoustics or drivetrain changes.

## Previous workbench build

- Build with `build.cmd release`. All 14 tests passed in `out/easy-ui/release.log`. Run the updated `out/release/PistonWorks.exe`. Click Start engine or press S, wait for idle, then hold W briefly and release. F1 opens the guide.
- [Local release checks](Release.md) cover `out/release/PistonWorks-portable.zip` and `out/release/PistonWorksSetup.exe`. The ZIP and extracted installer matched the original files and passed startup, graphics and workbench smoke tests on the development PC. No public release, signing or licensing decision has been made.
- The four preset engines, 3D mechanism, tuning, dyno, vehicle and garage are previews. The six Lab tabs, Start button, W and help were exercised on hidden 800 × 560 and 1280 × 1024 windows. See `out/easy-ui/checked` for captures and `out/easy-ui/verify.log` for both package checks.

## Live gearbox and audio (phases 8–12 and 17–18)

- Live shifts now use the existing vehicle clutch, wheel and tire calculations with the running engine. The assisted clutch, default six ratios and 140 ms shifts are estimates. The separate timed vehicle test retains its own settings. Physics checks for all four presets passed in `out/drive/physics-final.log`. GT-R first to second went from 5180 to 4472 rpm at about 45 km/h in the test.
- The GT-R sound now blends delayed bank pressure, flow texture and load-dependent resonances. Rolling noise follows speed. `out/drive/audio/GT-R-drive.wav` has two shifts at 3.715 and 5.085 seconds. The new version plays second in `out/drive/compare/GT-R-idle-AB.wav` and `GT-R-revs-AB.wav` at 2.25 and 8 seconds. The six other free-rev and dyno files matched the previous render byte for byte. See `out/drive/audio.log` and `compare.log`. Idle sounds rougher in a downsampled check, and the sustained note still sounds synthetic. No independent validation or owner approval yet.

## First run and controls (phases 8, 19, 22 and 23)

- The owner found the controls confusing and requested [AngeTheGreat's throttle behavior](https://github.com/ange-yaghi/engine-sim/blob/master/src/engine_sim_application.cpp#L706-L728). The workbench now uses Q/W/E/R for 1/10/20/100% throttle. Hold Space to keep the setting while releasing a key. Scroll while holding Space to adjust. Let go of all controls to lift. The mouse buttons and bar are momentary too. The wheel uses 1.2 percentage points per GLFW notch, assuming a Windows delta of 120. Smoothing uses elapsed time to keep the feel consistent at 30 and 60 FPS.
- P pauses, Backspace resets and I still switches ignition. Starting enables ignition and engages the starter. Restarting after a stall clears brake load. Run shows prompts and Load holds the brake controls. Engine Lab has tab and tuning hints. Vehicle retains its own test throttle and brake, now shown as percentages. No engine solver or sound changes in this milestone.
- Simulated input covered press, hold, release, drag, wheel limits, focus loss, pause, help, Lab entry and restart. The GT-R at 1x measured 824 rpm at idle, 1,071 after 0.792 s of W and 806 after 2.97 s of release (`out/easy-ui/controls.log`). These are simulated values. Physical keyboard and wheel feel, first-time user feedback and real-engine measurements remain open.

## Physics and sound

- The GT-R uses continuous exhaust flow, closed-throttle fuel cut and a speed-dependent hot-gas response. The new synthesis pass adjusts midrange resonance, pulse attack and mechanical and flow noise. The engine solver and non-GT-R WAV files are unchanged in that pass. [Calibration notes](Physics.md) distinguish estimates, measurements and listening impressions.
- Listen to `out/phase23-sound/compare/GT-R-idle-AB.wav` and `GT-R-revs-AB.wav`. The new sound begins at 2.25 and 8 seconds respectively. Free-rev idle measured 805.4 rpm. Background hiss seems reduced in the downsampled check. Lift still sounds smooth. Neither the owner nor independent engine measurements have validated this version.

## Shared engineering and QA

- [Phase 21 and 22 measurements](Performance.md) support Mid detail on the GT 610. The app paces frames at the primary display's startup rate or 30 FPS with F4. It resets playback on minimize. A 976 ms startup frame was not reproduced in four further launches. Frame 2 consistently cost 37–43 ms, mostly in drawing.
- The initial 95-second transition test reported no interruptions. Repeating the sequence three times left resident memory near 50.4 MiB and showed two underruns. The worker now waits for four 512-frame blocks before playback or recovery even at 60 FPS to cover rate changes. The device test uses the frame timer to avoid bursts after stalls. An early device run failed while another desktop test was in progress. Subsequent sequential Release runs passed.
- The final `--soak` run completed all 60 phases over 285.44 seconds. It recycled 26,518 muted audio blocks with zero underruns and zero overflows. Resident memory ended each pass near 50.05 MiB. See `out/phase23-soak/run.csv` and [performance notes](Performance.md).
- Garage creation, rename and archive now refuse collisions at the filesystem operation. Unsupported local names, duplicate JSON keys, invalid settings and damaged files are checked. Dyno CSV export accepts Unicode folder paths. The separate Windows dialog test passed Open and Save selection and cancellation with a temporary build. The UI still needs end-to-end input and focus testing through real Lab buttons.

## Remaining work

The older preview bundle and source snapshot in `out/PistonWorks-0.5.0-local` predate these controls. Keep UI changes separate from simulation work. Next, try S, W, E and Space with the physical mouse wheel at 30 and 60 FPS. A possible follow-up is adjustable RPM hold for repeatable listening comparisons. Also check installation on a clean Windows account, physical input latency, startup under memory pressure and longer playback. Compare the GT-R sound with the owner's listening feedback before further tuning. Independent dyno and acoustic validation are still outstanding. Publication, monetization and damage persistence remain undecided.

Use Medium for routine QA, UI and packaging. Reserve High for simulation changes and difficult playback issues.
