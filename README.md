# NSR Launcher

Android launcher foundation for a user-installed PC copy of Naruto Shippuden: Ultimate Ninja Storm Revolution.

## Implemented

- Kotlin Android application with Jetpack Compose.
- Storage Access Framework game-folder picker.
- Persisted read-only folder permission and restoration after app restart.
- Bounded recursive EXE discovery (maximum depth 5, 256 directories, 10,000 entries, and 100 EXE candidates).
- Background folder scanning to keep the UI responsive.
- Selection and persistence of the preferred EXE candidate.
- GitHub Actions workflow for a debug APK build.

## Not implemented

- Official Winlator source integration.
- Container discovery or game launch.
- Runtime installation and management.
- Touchscreen/gamepad mapping.
- Save backup and diagnostics.

## Backend integration constraint

This repository is currently a standalone launcher prototype. Official Winlator's container and launch implementation uses app-private data and internal, non-exported activities. A separate APK must not guess internal Intent contracts or attempt to access another app's private container files.

The intended next architecture step is to integrate the NSR launcher UI into a pinned Official Winlator source revision, in the same application process. That integration must preserve upstream container management, shortcut handling, Wine/Box64 setup, and input handling. The upstream revision and submodule commits must be pinned before integration.

A Storage Access Framework `content://` URI is not a native filesystem path and must not be passed to Wine as if it were one. A future import/bridge workflow must explicitly check available storage and obtain user consent before copying game data.

## Build

GitHub Actions builds the debug APK using JDK 17 and Gradle 8.9.
