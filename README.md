# NSR Winlator

A single-app modification of Official Winlator dedicated to launching a user-installed PC copy of Naruto Shippuden: Ultimate Ninja Storm Revolution.

**Architecture rule:** NSR functionality belongs inside the Official Winlator Android host application and its process. This project is not intended to ship a separate launcher APK that calls another Winlator installation.

## Target

- Android ARM64.
- MediaTek/Mali device validation target.
- Touchscreen and gamepad support through Winlator's existing input stack.
- User selects an already-installed game; no game binaries or copyrighted game assets are included.
- Reuse Official Winlator's container, Wine, Box64, graphics, audio, X server, and input subsystems.
- Keep optional runtime payloads separate from the APK where the upstream installation model supports it.

## Source of truth

The pinned upstream is Official Winlator: `brunodev85/winlator`, with its Android app source in the nested `app` submodule. The exact parent and nested submodule commits are recorded in [docs/UPSTREAM_BASELINE.md](docs/UPSTREAM_BASELINE.md).

The small root-level Kotlin/Compose app is an early folder-scanning prototype only. It is not the product APK and is not used by the current CI build. Its folder-scanning logic is a reference for migration, not a second app to install.

## Current implementation state

- Official Winlator parent and nested sources are pinned as recursive Git submodules.
- CI now assembles the Official Winlator Android host project at `vendor/official-winlator/app`, rather than packaging the standalone prototype.
- NSR-specific in-process screen, game-folder bridge, container selection, and verified launch flow are **not implemented yet**.
- The current CI artifact is an unmodified upstream host baseline; it must not be described as a completed NSR game launcher.

## Build

GitHub Actions checks the pinned submodules, installs JDK 17, Android NDK 24.0.8215888 and CMake 3.22.1, then runs `gradle :app:assembleDebug` from `vendor/official-winlator/app` using Gradle 8.6.

## Engineering sequence

1. Establish a reproducible build of the single Official Winlator host app.
2. Add NSR-specific UI inside `com.winlator` and the existing MainActivity/navigation flow.
3. Implement a safe game-folder access/import bridge. A SAF `content://` URI must never be passed directly as a Wine/POSIX path.
4. Select an existing Winlator container and launch through verified in-process Winlator classes.
5. Connect touchscreen/gamepad configuration using the upstream input system.
6. Add tests, diagnostics, and real-device validation before claiming compatibility or performance.

## Licensing

Preserve all upstream copyright and license notices. The upstream baseline and inspected license notes are documented in [docs/UPSTREAM_BASELINE.md](docs/UPSTREAM_BASELINE.md). Bundled dependencies and runtime payloads require a complete distribution audit.
