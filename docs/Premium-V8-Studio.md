# PistonWorks Premium Studio

The owner approved implementation of all ten stages on 28 December 2026. Track results and listening decisions in the [handoff](Handoff.md).

Build Studio around three distinct engines. A first-time user should be able to start, rev and shift each one on the owner’s PC without opening technical panels.

## In scope

- Audit the existing engine, audio, graphics and controls. Propose what to keep, improve or replace and define quality tests before implementation.
- **The flagship is the naturally aspirated 7.0 L LS7 V8.** The existing V8 supports this configuration with the turbos disabled.
- **Nissan GT-R V6.** Refine the existing VR38DETT. Compare idle, boost buildup and lift-off against the saved GT-R clips.
- **Lamborghini Aventador SVJ V12.** The [existing calibration](Physics.md) targets the LP 700-4. Verify SVJ specifications, timing, intake and exhaust separately. Preserve existing saved builds.
- **Aim for a modified street V8 with an aggressive street cam.** At idle, the engine should rock visibly in time with a deep, uneven exhaust rhythm. It should smooth out under acceleration and produce deep burbles on lift-off.
- **Studio defaults to a listening position behind the car.** Let the exhaust lead the mix, with intake and mechanical sounds in the background. Seek reference recordings from behind a car with a similar cam and exhaust.
- Build low-latency 48 kHz stereo sound from simulated combustion, intake and exhaust flow. Tie burbles and crackles to engine conditions.
- **Use a premium automotive studio.** Centre the large, synchronized 3D engine under dark showroom lighting. Use metallic grey surfaces, floating instruments and restrained orange accents against charcoal.
- Keep engine selection, starting, revving and shifting on one screen.
- **Show live performance instruments in Studio.** Display RPM, gear, speed, throttle, horsepower, torque and engine temperature. A compact second row for power, torque and temperature would keep the engine in view.
- **Deliver Studio only for the first milestone.** Tuning and Engineering remain future modes. Preserve the existing tools and saved builds during development.
- Prioritize uninterrupted sound. Test 60 FPS and a stable 30 FPS fallback on the i3-3220, GT 610 and 4 GB of RAM at 1280 × 1024 on Tiny10. Use a zero budget and commercially compatible dependencies.
- Keep physics, audio and UI changes separately testable. Compare listening impressions with waveform, spectrum, firing cadence and buffer checks. Use permitted real recordings when available.

## Starting point

The [handoff](Handoff.md) covers the live gearbox and GT-R sound experiments. Before planning began, the four-engine shift checks and hidden window tests passed. The paused manual crank control test failed. The changed dashboard has no verified release package yet. V8 realism remains unverified.

## Proposed architecture

When the driver holds R and shifts up, the clutch unloads the crank, power briefly falls and the next gear engages. The sound should follow those changes even when the display runs at 30 FPS.

```text
Studio controls → input commands → engine and gearbox at 1 ms intervals
                                      ├─ timed cylinder events → sound worker → 48 kHz stereo
                                      └─ engine state → 3D motion and instruments
```

- **Physics owns timing.** Keep the fixed clock, cylinder events and live clutch and tire model. Derive crank, piston and valve positions from the same angles. Keep the timed acceleration test separate.
- **Audio owns playback.** Retain the pressure wave model, stereo mixing and independent output worker. Feed it timestamped events and motion samples. Preallocate buffers and measure queue delay. If a frame stalls, record the gap and recover without replaying stale events.
- **Studio owns presentation.** Send commands and display the simulation state. Keep the exhaust perspective behind the car as the camera rotates. Reuse the OpenGL renderer, mesh instances and input system. Replace the default widget appearance with purpose-built controls.

### Cam and idle model

The existing High lift setting cannot model both valves opening together. Share valve timing across the simulation, sound and 3D view. Estimate how much exhaust remains in each cylinder and how it affects the next burn. This approximation needs testing against a comparable modified LS7.

## Development roadmap

**Deliver early LS7 previews, then refine the GT-R and SVJ in turn.** Share LS7 listening clips at stage 4 and a playable Studio preview at stage 7. Use the LS7 review to catch problems in the shared systems before tuning the other engines.

Each stage builds on the previous checks. Keep simulation, sound and UI edits in separate changes. Run focused tests after each change and the full Release suite at each milestone. Update the [handoff](Handoff.md) with evidence, limitations and the next step. Keep prior builds and listening clips.

| Stage | Work | Evidence needed to move on |
| --- | --- | --- |
| 1. Establish a baseline | Preserve the working tree, including untracked files. Reproduce the paused crank failure and determine whether the control or test is wrong. Capture the existing V8 and a naturally aspirated baseline with boost disabled. | Passing control test and Release suite, repeatable audio clips, frame times, memory and audio buffer counts. |
| 2. Verify the V8 | Review technical literature on valve overlap, residual gas and exhaust waves. Record sources and assumptions. Check the firing order, crank journals and both banks. Remove turbo labels and hardware from the naturally aspirated configuration. | Sweep 720 degrees. Verify shared pins, piston travel, valve timing and firing events. Reopen existing saved builds without changing their settings. |
| 3. Make the idle believable | Implement the street cam and residual gas estimate. Tune starting, idle recovery, load response and limiter behavior. Drive engine movement from simulated torque. | Compare cylinder energy and RPM through cold start, warm idle, gentle revs, full throttle, lift and restart. Check for unintended stalls and repeat at different frame rates. |
| 4. Build the exhaust sound | Trace pressure through individual runners, collectors, crossover, mufflers and outlets. Check reflections and resonance. Model intake roar, starter and mechanical detail. Limit aliasing and preserve headroom. | Compare matched-volume clips and spectra. Check pulse timing, stereo balance, silence, clipping and mixer controls. Let the owner hear the first candidate early. |
| 5. Connect the driving experience | Verify clutch load, gear changes, coasting and braking. Model residual fuel and exhaust heat before allowing burbles or crackles. | Record a pull through three gears, a downshift and a lift. Verify RPM and sound follow the same events. Check that cold or unfueled conditions suppress afterfire. |
| 6. Finish Studio | Open on the LS7. Add metallic materials, lightweight lighting, smooth camera motion and floating controls. Show the selected instruments without covering the moving parts. | Inspect 800 × 560 and 1280 × 1024. Test mouse and keyboard, focus loss, pause, reset and switching engines. Observe a first-time user starting, revving and shifting unaided. |
| 7. Validate and package | Profile the complete app with playback active. Verify dependency licenses and original implementation. Rebuild the portable ZIP and installer and test both extracted copies. | Record performance, test results and known approximations. Deliver short listening clips and collect the owner's verdict before declaring the LS7 ready. |
| 8. Refine the GT-R | Reuse the VR38DETT baseline. Tune boost, intake, idle, shifts and lift-off against saved clips. | Repeat the mechanical, audio, driving and performance checks. Collect a separate listening verdict. |
| 9. Calibrate the SVJ | Verify the V12 cylinder numbering, firing sequence, crank geometry, power and exhaust paths. Document estimates. | Check both banks and high RPM playback. Repeat the full driving and performance checks and collect a listening verdict. |
| 10. Package all three | Preserve model IDs and version 1 garage files. Keep the modified LS7 and SVJ configurations distinct from older presets. | Switch engines repeatedly, verify saved builds, run the Release suite and retest the ZIP and installer with all three engines. |

### Proposed Studio controls

| Action | Control |
| --- | --- |
| Start or stop | Click Start engine or Stop engine. S starts. |
| Rev | Hold Q, W, E or R for 1%, 10%, 20% or full throttle. Hold Space and scroll for small changes. Release to lift. |
| Drive | Up and Down shift with an assisted clutch. N selects neutral. Hold B to brake. Show a short explanation if a downshift would exceed the rev limit. |
| Inspect | Drag to rotate and scroll to zoom. P pauses. Backspace resets. F1 opens help. |

Keep gear, RPM, speed and throttle prominent. Show horsepower, torque and coolant temperature in a smaller row. Offer the live waveform on demand. Retain visible mouse controls for starting, revving, shifting and braking.

### Proposed performance budgets

These are targets to test on the owner's PC. The [earlier benchmarks](Performance.md) cover a different build and workload.

| Measure | Target and response |
| --- | --- |
| Display | Aim for 16.7 ms per frame at 60 FPS. At the 30 FPS fallback, aim for 33.3 ms with at least 99% of frames under 40 ms after warmup. Report the worst frame and startup separately. |
| Audio | At 48 kHz a 512-frame block lasts 10.67 ms. Aim to generate 99% of blocks in under 5 ms. Count underruns, overflows and clipped samples throughout the run. |
| Responsiveness | Measure command to first affected output sample and queue time. Aim for under 100 ms combined at the 95th percentile. Report physical speaker latency separately if measurable. |
| Memory | Start with a 150 MiB working set budget. Check for growth across repeated runs and allocations in the audio loop. |

Test idle, rapid revs, shifts, camera motion, pause and restore. Reduce shadows, reflections and mesh detail first. If sound still misses deadlines, profile shorter reflection paths and simpler filtering. Preserve firing timing and stereo output. Repeat the listening test after any acoustic quality change.

### Review and release

Use High thinking for combustion, acoustics and synchronization. Use Medium for Studio, packaging and routine checks. Keep catalogue expansion, Tuning and Engineering for later review. A failed check returns to the relevant stage. If the sound misses the target, identify the exact moment in a clip and compare one change at a time.

## Acceptance criteria

**The LS7 must pass technical tests and receive the owner's listening approval.** Apply the same review to the GT-R and SVJ before calling each ready. Record results separately.

- Check for 200 total firings per second at a steady 3,000 RPM under power. Each bank should fire 100 times per second with uneven spacing.
- Verify that each pair of connecting rods shares a crank pin throughout two revolutions. The initial code review flagged a possible 180° mismatch in the 3D view.
- Investigate how hot exhaust and unburned fuel could produce LS7 burbles on lift-off. The current fuel cut applies only to the GT-R.
- Give the owner short clips of startup, warm idle, revs, shifts and lift-off. Use matching real recordings at similar volume when available. A reference comparison informs tuning and is optional for acceptance.
- Verify that a first-time user can start, rev, shift and brake from Studio without instructions. Check that the instruments follow the running engine.
- Run Studio for ten minutes at 1280 × 1024 on the target PC. Check for stable 30 FPS, zero audio buffer failures and no clipping. Measure input latency separately.

- At 3,000 RPM under steady power, verify 150 firings per second for the GT-R and 300 for the SVJ. Verify each bank pattern independently.

