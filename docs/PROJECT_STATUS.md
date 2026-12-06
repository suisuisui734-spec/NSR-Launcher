# NSR Launcher — Project Status

## Product definition

One standalone Android APK and one application process. NSR-specific screens are integrated into the Official Winlator Android host; no separately installed Winlator app or wrapper APK is required.

## Target and constraints

- Android ARM64.
- MediaTek/Mali device is the validation target, not a guaranteed compatibility or performance claim.
- Touchscreen and physical gamepad use Winlator's existing input stack.
- The user supplies their own installed PC game; this repository does not distribute game binaries or copyrighted game assets.
- Reuse upstream container/runtime/graphics/audio/X server/input components.
- Keep optional runtime payloads separate from the APK where the upstream installation model supports it.

## Implemented in source

- Recursive pinning of Official Winlator source and nested submodules.
- CI verifies that submodules are checked out at the pinned commits.
- CI applies `integration/apply.py` to the pinned upstream app before compiling its single APK.
- NSR screen is the default screen inside the existing MainActivity.
- User can choose a game folder using SAF and persist the URI permission.
- For folders under Android shared internal storage (primary volume), the app resolves and validates the native path, then adds it as an additional drive in a selected Winlator container. No game data is copied.
- User can open that folder in the existing in-process Winlator file manager.
- Launcher detects a readable, non-empty `NSUNSR.exe` in the selected folder root and validates that it remains inside the mapped drive before launch.
- Launch is handed to Winlator's existing in-process `XServerDisplayActivity`; no separate Winlator app is started.
- A bundled NSR-labelled virtual-control profile (`controls-9001.icp`) is installed into Winlator's existing profile store.
- Launching from the NSR screen requests profile ID `9001`. Existing user profiles with a conflicting ID but a different name are not overwritten.
- The profile contains a generic Xbox-style touch overlay (D-pad, sticks/trackpad, face buttons, shoulder/trigger buttons, Start/Select, L3/R3). It is not yet verified against the game's actual control prompts or layout.
- The feature deliberately rejects non-primary providers and SD-card volumes rather than guessing a POSIX path.

## Known limitations and risks

- SD-card and non-primary SAF mapping is not implemented.
- The current folder mapping relies on Android shared-storage path access; scoped-storage behavior must be checked on target Android builds.
- The virtual-control profile is a first-pass generic layout. Its button placement, right-stick behavior, and game-specific bindings need on-device adjustment.
- Physical gamepad behavior relies on upstream Winlator input handling and has not been validated with this game.
- No real-device game boot, graphics compatibility, audio, stability, or performance test has been completed.
- No FPS, stability, or compatibility improvement is claimed without measurements on hardware.
- Debug APK is not a signed release build. Runtime payload distribution and complete license/dependency review remain release gates.

## Build status

Latest build: GitHub Actions [run #42](https://github.com/suisuisui734-spec/NSR-Launcher/actions/runs/47640473386), commit `5cdd788978a26953313734018ed17c4fb143d98c`, completed successfully. All workflow steps passed, including integration patch application, standalone APK compilation, and artifact upload.

Artifact: `nsr-launcher-debug`, 156,665,053 bytes (about 149.4 MiB). Artifact SHA-256: `1e65fe924d0963a6af8b355681afd46ac38d2d53aa1a47d05a9d5adf58df6571`. It is a debug APK, not a signed release build.

## Next engineering gates

1. Audit the APK contents and source integration for accidental packaging or launch-flow errors.
2. Install and test on the target Android/MediaTek device: startup, SAF folder selection, drive mapping, executable detection, and game launch.
3. Add a diagnostics screen for RootFS, container, mapped drive, executable, and selected controls profile.
4. Tune the touch profile and validate physical gamepad input with the game.
5. Evaluate graphics/runtime settings only after collecting repeatable device measurements.
6. Prepare a signed release build and complete license/dependency review only after the preceding gates pass.
