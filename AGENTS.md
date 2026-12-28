# PistonWorks project memory

The owner approved the [three-engine Studio roadmap](docs/Premium-V8-Studio.md). Read the [Studio results](docs/Studio-results.md) before using the older baselines below. Studio opens on the naturally aspirated LS7 with a street cam. Keep the GT-R and SVJ, live shifting, performance instruments and behind-car sound. The older tools remain accessible via `--workbench`. Preserve `out/studio` including the candidate audio. All three engines need owner listening approval.

Use [the complete 24-phase scope](docs/Work-tracks.md) when planning the next milestone. Keep physics-heavy and UI-only changes separate and account for shared engineering and release work.

Start with [the latest handoff](docs/Handoff.md) and [the project goals](docs/Project.md) when resuming work. Check the working tree and latest test evidence before describing what works. Update the handoff after each milestone with verified progress, open issues and the next recommended step.

PistonWorks is a Windows-only, real-time, physics-based engine workbench. The GT-R V6 is the first reference. The owner wants a convincing engine sound from the simulation, including at idle. A buzz, a motorcycle-like putter and a lack of crispness have kept previous audio previews from meeting that goal. Keep physics and sound work separate from UI polish. See [work tracks](docs/Work-tracks.md), [calibration](docs/Physics.md) and the current user request.

Prefer plain explanations and short listening comparisons. Distinguish implemented features, tests, listening impressions and measurements against real engines. Mention important assumptions. Do not mark realism as verified just because the build passes. The owner is usage-conscious and wants to know when it makes sense to switch to a lower thinking level.

Build with `build.cmd release`. Run `out\release\sound_check.exe out\a-new-folder` to generate fresh audio. Keep previous comparisons until the owner has had a chance to listen. Review these notes when the goals or evidence change.

The continuous-flow rebuild uses `src/physics/ExhaustGas.cpp` and the stereo synth. The owner heard an improvement in `out/PistonWorks-Audio/GT-R-before-after.wav` and still considers the sound short of the target. The current pair is `out/phase23-sound/compare/GT-R-idle-AB.wav` (switch at 2.25 s) and `GT-R-revs-AB.wav` (switch at 8 s). They start with the phase 21 mixing preview and switch to the revised GT-R idle and exhaust sound. Listen to pulse texture and the return of combustion after lift. Owner approval and real-engine validation remain open. Keep `out/R35-listening`, `out/PistonWorks-Audio`, `out/phase21-mixing/audio/GT-R-lift-AB.wav` and later listening checks.
