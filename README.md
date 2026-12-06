# NSR Launcher

A standalone Android APK built by integrating a Naruto Shippuden: Ultimate Ninja Storm Revolution launcher screen directly into the Official Winlator Android host application.

**Architecture rule:** this is one application and one process. It is not a wrapper around a separately installed Winlator APK. The Official Winlator source is the backend/base and its existing container, Wine, Box64, graphics, audio, X server, and input subsystems are reused.

## Target

- Android ARM64.
- MediaTek/Mali device validation target; compatibility and performance are not guaranteed until tested on-device.
- Touchscreen and gamepad support through Winlator's existing input stack.
- User supplies their own installed PC game; no game binaries or copyrighted game assets are included.
- Optional runtime payloads should remain separate from the APK where the upstream installation model supports it.

## Source of truth

The pinned upstream is Official Winlator: `brunodev85/winlator`, with its Android app source in the nested `app` submodule. Exact parent and nested submodule commits are recorded in [docs/UPSTREAM_BASELINE.md](docs/UPSTREAM_BASELINE.md).

The root-level Kotlin/Compose folder scanner is an early prototype and is not packaged. The `integration/` directory contains the source overlay and deterministic patch script applied to the pinned upstream Android app during CI.

## Current implementation

- CI recursively checks out and verifies the pinned Official Winlator source.
- CI applies `integration/apply.py` to the upstream Android app, then builds that app's single APK.
- The NSR-specific start screen is the default screen inside the existing MainActivity navigation.
- The user can select a game folder through Android's Storage Access Framework and persist the read permission.
- For folders under shared internal storage (primary volume), the app validates the native path and maps it as an additional drive in a selected Winlator container. It does not copy the game files.
- The user can open the mapped folder in the existing in-process Winlator file manager. The launcher detects `NSUNSR.exe` at the selected folder root and passes it to Winlator's existing internal `XServerDisplayActivity` launch flow.
- The launcher detects the main `NSUNSR.exe` file in the selected game folder and starts it through Winlator's existing internal `XServerDisplayActivity` flow.
- **Not complete:** SD-card/non-primary SAF mapping, a dedicated controller profile, and real-device launch validation. The launch handoff compiles, but the current build does not prove the game boots successfully on the target phone.

## Build

The latest standalone APK build succeeded in [GitHub Actions run #31](https://github.com/suisuisui734-spec/NSR-Launcher/actions/runs/47638739105). The `nsr-launcher-debug` artifact is 156,664,066 bytes (SHA-256 `c74cc9a6cee82ad6976b04877d5f95313df789c4b8a8d6b1a23a10de668192e1`). It is a debug APK, not a signed release build.

GitHub Actions checks the pinned submodules, installs JDK 17, Android NDK 24.0.8215888 and CMake 3.22.1, applies the integration overlay, then runs `gradle :app:assembleDebug` from `vendor/official-winlator/app` using Gradle 8.6.

The artifact is a debug APK. It is not a signed release build.

## Next engineering gates

1. Verify the primary-volume drive mapping on physical Android hardware and improve support for non-primary storage safely.
2. Verify the executable launch handoff on physical Android hardware.
3. Add an NSR-specific touchscreen/gamepad profile and persistent settings.
4. Add tests, diagnostics, and real-device validation before claiming compatibility or performance.

## Licensing

Preserve all upstream copyright and license notices. The upstream baseline and inspected license notes are documented in [docs/UPSTREAM_BASELINE.md](docs/UPSTREAM_BASELINE.md). Bundled dependencies and runtime payloads require a complete distribution audit.
