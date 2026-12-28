# Local Windows preview

This is the 0.5.0 engineering preview for Windows x64. It has no public release channel. The builds are unsigned. The setup program installs only for the current user. Neither package includes personal garage files, recordings, generated audio or the test tools.

## Running the preview

For the portable build, extract all files from `out/release/PistonWorks-portable.zip` into a new folder. Open `PistonWorks.exe`. The [quick-start guide](../packaging/Getting%20started.txt) covers engine controls, the Lab, saving and removal.

Alternatively, open `out/release/PistonWorksSetup.exe`. Confirm the destination under `%LOCALAPPDATA%\Programs\PistonWorks Preview 0.5.0`. Setup extracts the same three files into a new directory and opens it. It refuses an existing directory. There is no automatic update, registration or Start menu entry. To remove the preview, close the app and delete only that installation folder. Keep `%LOCALAPPDATA%\PistonWorks\Garage`.

## Reproducing the local checks

Use the complete source tree in a Visual Studio 2022 Windows environment. Build and run these checks sequentially so that the graphics and playback tests do not compete with the installer or file dialogs. Use a new output folder on each run.

```powershell
.\build.cmd release
if ($LASTEXITCODE) { throw 'Release checks failed' }
.\out\release\garage_tests.exe --dialogs
if ($LASTEXITCODE) { throw 'Dialog checks failed' }
.\packaging\Verify.ps1 -Output out\package-validation
```

Release builds generate the ZIP and installer from an explicit file list. The verification script extracts the ZIP and invokes the installer with `--extract` in a separate directory. It tests refusal to overwrite the destination, compares file hashes against the original inputs, and runs `--version`, `--probe` and `--smoke` from each directory.

## Evidence and open checks

- `out/phase23-sound/build.log` recorded 14 passing Release tests. An earlier device test failed during simultaneous desktop testing. The test now paces submissions using the same timer as the workbench. See the [playback checks](Performance.md).
- `out/phase23-sound/dialogs.log` records successful Open and Save cancellation, export selection and import selection. A temporary LS7 build was saved, loaded and removed. This exercised the native dialogs directly. The Lab button wiring, keyboard focus with a screen reader and unusual filesystem permissions still need manual checks.
- `out/phase23-sound/verify2.log` records matching package contents and passing startup, GPU and workbench checks on the development PC. The installer extraction test did not install the preview into the user's Programs folder.
- The direct imports reported by the local Visual Studio `dumpbin /dependents` check for both executables were Windows libraries. No separate Visual C++ runtime or project DLL appeared in those lists. Driver and clean-machine checks remain necessary.
- Before wider distribution, test the actual installer confirmation, cancellation, launch and removal on a clean Windows account without developer tools. Verify behavior without audio and with other display drivers. Verify author and third-party notices, sign the binaries if appropriate, and agree on ownership, licensing and a distribution channel. Publication remains an owner decision.
