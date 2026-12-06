# Official Winlator upstream baseline

This document records the reproducible upstream source snapshot used by NSR Launcher. The parent repository is now attached to this repository as a Git submodule at `vendor/official-winlator`.

## Selected upstream snapshot

- Parent repository: https://github.com/brunodev85/winlator
- Parent commit: `30aafbdb9eea47b92669201621e03cd2cf04540d`
- Parent commit date: 2026-11-02
- Parent tree: `30b8c9541fc53b2ac5b8de3e110a70083f8fc6cc`
- NSR submodule path: `vendor/official-winlator`

The parent tree records these Git submodule commits:

| Submodule | Repository | Pinned commit |
|---|---|---|
| `app` | https://github.com/brunodev85/winlator-app | `a030f552f452158a2db64fdb32b490fa19c0b48d` |
| `vortek` | https://github.com/brunodev85/vortek | `b1730c5def9b575672e671aee11d79ae7adc63d1` |
| `gladio` | https://github.com/brunodev85/gladio | `116c0d14dedbea3bd057f98f1db138bb1efe225e` |

These IDs come from the parent commit's Git tree (mode `160000`). The upstream `.gitmodules` file names the repositories and tracks their `main` branches, but the parent tree—not branch names—is the reproducible source snapshot. The nested submodules must be initialized recursively when building or inspecting the complete upstream source.

## Verified Android integration facts

At the pinned `winlator-app` source revision:

- Android application namespace/package: `com.winlator`.
- Minimum Android SDK: 26.
- Native build uses CMake 3.22.1 and NDK 24.0.8215888.
- The app targets `arm64-v8a` in its debug build configuration.
- `XServerDisplayActivity` is declared `android:exported="false"`.
- The activity consumes internal container/launch state. It is not a supported external-app launch API.

Therefore NSR must not launch Winlator through a guessed external Intent, assume access to Winlator's private container directory, or pass a SAF `content://` URI as a Wine filesystem path.

## Integration decision

Use the Official Winlator application as the host process and add NSR as an in-process launcher screen/module. Reuse the existing container manager, shortcut representation, guest program launcher, Wine/Box64 setup, X server lifecycle, and input configuration. Do not reimplement those subsystems in a second APK.

The upstream source is attached at `vendor/official-winlator`; the current NSR standalone `app/` module is deliberately kept separate. Do not place a Git submodule on top of the existing app directory. The next migration must reconcile the standalone Gradle project with the upstream app module and preserve upstream native build configuration.

For game files selected through SAF, design an explicit access strategy:
1. Keep the persisted read grant and validate it when the app resumes.
2. Resolve access through a verified bridge/import flow supported by the host app.
3. If importing is required, show the required space estimate and ask before copying; handle cancellation, partial copies, and insufficient storage.
4. Never silently duplicate a large game folder.

## License and redistribution check

The LICENSE files inspected in the parent Winlator repository and the pinned app, Vortek, and Gladio repositories identify GNU LGPL 2.1. This is not a complete license audit of every bundled dependency, native component, runtime payload, or asset. Before publishing an APK, preserve upstream copyright/license notices, provide corresponding source and modification notices where required, and separately audit all bundled dependencies and payloads.

## Next engineering gates

- Initialize the exact pinned parent and nested submodule snapshot in CI.
- Preserve a clean upstream-to-NSR patch boundary.
- Move NSR UI/domain code into the host app without duplicate application IDs or manifests.
- Add a typed in-process launch coordinator that accepts a validated game selection and selected container.
- Add tests for URI permission revocation, missing executable, stale container, duplicate launch, cancellation, and storage exhaustion.
- Build the merged app in CI before attempting a real device launch.
- Validate the selected graphics path and controller behavior on the target MediaTek/Mali device. No performance guarantee is implied by a successful compile.
