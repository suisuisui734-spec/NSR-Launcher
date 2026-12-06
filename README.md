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
- The NSR-specific start screen is the default screen and is registered in the existing navigation drawer.
- The user can select an existing game folder through Android's Storage Access Framework. The URI and persistable permission are saved by the app.
- The screen exposes existing Winlator container and shortcut screens without installing or launching another app.
- **Not complete:** the SAF URI is not yet bridged into a Wine-visible drive; automatic executable detection, NSR launch coordination, and dedicated controller profile are not implemented. Folder selection alone does not mean the game is launch-ready.

## Build

GitHub Actions checks the pinned submodules, installs JDK 17, Android NDK 24.0.8215888 and CMake 3.22.1, applies the integration overlay, then runs `gradle :app:assembleDebug` from `vendor/official-winlator/app` using Gradle 8.6.

The artifact is a debug APK. It is not a signed release build.

## Next engineering gates

1. Implement a safe SAF-to-Wine filesystem bridge; never pass a `content://` URI as a POSIX path.
2. Detect and validate the game's executable inside the accessible game directory.
3. Bind the selected executable to a chosen container and launch through verified in-process Winlator APIs.
4. Add an NSR-specific touchscreen/gamepad profile and persistent settings.
5. Add tests, diagnostics, and real-device validation before claiming compatibility or performance.

## Licensing

Preserve all upstream copyright and license notices. The upstream baseline and inspected license notes are documented in [docs/UPSTREAM_BASELINE.md](docs/UPSTREAM_BASELINE.md). Bundled dependencies and runtime payloads require a complete distribution audit.
