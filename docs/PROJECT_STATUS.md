# NSR Launcher — Project Status

## Product definition

One standalone Android APK and one application process. NSR-specific screens are integrated into the Official Winlator Android host; no separately installed Winlator app or wrapper APK is required.

## Target and constraints

- Android ARM64.
- MediaTek/Mali device is the validation target, not a guaranteed compatibility or performance claim.
- Touchscreen and gamepad use Winlator's existing input stack.
- The user supplies their own installed PC game; this repository does not distribute game binaries/assets.
- Reuse upstream container/runtime/graphics/audio/X server components.
- Keep optional runtime payloads separate from the APK when supported by the upstream installation model.

## Implemented in source

- Recursive pinning of Official Winlator source and nested submodules.
- CI verifies that submodules are checked out at the pinned commits.
- CI applies `integration/apply.py` to the pinned upstream app before compiling its one APK.
- NSR screen is the default screen inside the existing MainActivity.
- User can choose a game folder using SAF and persist the read permission.
- For folders under Android shared internal storage (primary volume), the app resolves the verified storage path and adds it as an additional drive in a selected Winlator container. No game data is copied.
- User can open that folder in the selected container's existing Winlator file manager.
- Launcher detects `NSUNSR.exe` in the selected folder root and passes its validated path to Winlator's existing in-process `XServerDisplayActivity` launch flow.
- The feature deliberately rejects non-primary providers and SD-card volumes rather than guessing a POSIX path.

## Not yet implemented

- SD-card and non-primary SAF mapping.
- Dedicated touchscreen/gamepad profile.
- Robust support for SD cards and non-filesystem SAF document providers.
- Save backup, diagnostics, and real-device testing.

The game folder mapping is source-integrated but must still be verified on a physical Android device. Android storage permissions and scoped-storage behavior can differ by OS/device. The launch request is wired to Winlator's existing flow, but successful game boot has not been verified on a physical device.

## Build status

The standalone APK build succeeded in GitHub Actions run [47638739105](https://github.com/suisuisui734-spec/NSR-Launcher/actions/runs/47638739105), commit `4db8c9422919e01c7cb6c1fe2c97c0c3b8d16a58`. Artifact `nsr-launcher-debug`: 156,664,066 bytes; SHA-256 `c74cc9a6cee82ad6976b04877d5f95313df789c4b8a8d6b1a23a10de668192e1`. This is a debug APK, not a signed release build.

The launch handoff compiles, but successful game startup, controller behavior, graphics compatibility, and performance remain unverified on physical hardware.

## Next gates

1. Verify compilation of the folder-to-drive integration.
2. Verify drive visibility on Android/MediaTek hardware.
3. Detect and validate the game's executable.
4. Implement the launch action through the existing Winlator in-process flow.
5. Add controller configuration and automated tests.

No FPS, stability, or game compatibility improvement is claimed until measured on-device.
