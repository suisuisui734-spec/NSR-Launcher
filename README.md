# NSR Launcher

Android launcher for a user-installed PC copy of Naruto Shippuden: Ultimate Ninja Storm Revolution, designed around the Official Winlator backend.

## Implemented

- Kotlin Android application foundation with Jetpack Compose.
- Storage Access Framework game-folder picker.
- Persisted read-only folder permission and restoration after app restart.
- Bounded recursive EXE discovery (maximum depth 5, 256 directories, 10,000 entries, and 100 EXE candidates).
- Background folder scanning and preferred EXE selection.
- GitHub Actions debug APK build.

## Current build

The latest CI run successfully built and uploaded a debug APK:
[GitHub Actions run 6](https://github.com/suisuisui734-spec/NSR-Launcher/actions/runs/47636205409).

A successful compile is not proof of backend integration or successful game execution.

## Official Winlator integration

The verified integration direction is to migrate NSR into the Official Winlator host application process. Winlator's container data is app-private and its X server activity is non-exported; a separate APK must not guess an Intent contract or access private data. SAF `content://` URIs must not be treated as native Wine paths.

The exact pinned upstream parent/submodule commits, Android build facts, integration strategy, and license notes are documented in [docs/UPSTREAM_BASELINE.md](docs/UPSTREAM_BASELINE.md).

## Not implemented yet

- Merged Official Winlator backend.
- Container selection and actual game launch.
- Verified game-file access/import bridge.
- Touchscreen/gamepad profile integration.
- Save backup, diagnostics, and real-device testing.

## Build

GitHub Actions builds the current standalone debug APK using JDK 17 and Gradle 8.9. This current APK is a prototype and does not yet include the Winlator runtime/backend.

## Scope and licensing

This repository does not include game binaries or copyrighted game assets. Upstream license notices must be preserved; all bundled dependencies and runtime payloads require a separate license audit before redistribution.
