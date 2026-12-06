# NSR Launcher

A standalone Android APK built by integrating a Naruto Shippuden: Ultimate Ninja Storm Revolution launcher screen directly into the Official Winlator Android host application.

**Architecture rule:** one application and one process. This is not a wrapper around a separately installed Winlator APK. The Official Winlator source is the base; its existing container, Wine, Box64, graphics, audio, X server, and input subsystems are reused.

## Target and constraints

- Android ARM64.
- MediaTek/Mali device is the validation target; compatibility and performance are not guaranteed until tested on-device.
- Touchscreen and physical gamepad use Winlator's existing input stack.
- The user supplies their own installed PC game. No game binaries or copyrighted game assets are included.
- Optional runtime payloads should remain separate from the APK where the upstream installation model supports it.

## Source of truth

The pinned upstream is Official Winlator: `brunodev85/winlator`, with its Android app source in the nested `app` submodule. Exact parent and nested submodule commits are recorded in [docs/UPSTREAM_BASELINE.md](docs/UPSTREAM_BASELINE.md).

The root-level Kotlin/Compose folder scanner is an early prototype and is not packaged. The `integration/` directory contains the source overlay and deterministic patch script applied to the pinned upstream Android app during CI.

## Current implementation

- CI recursively checks out and verifies the pinned Official Winlator source.
- CI applies the integration overlay and builds one standalone APK from the upstream Android app.
- The NSR-specific screen is the default screen inside the existing MainActivity.
- On the first configured cold start, the NSR screen validates the persisted SAF read grant, container selection, drive mapping, system files, and `NSUNSR.exe`, then launches the existing XServer/Wine path automatically. First-time setup remains interactive; a failed validation falls back to the launcher screen.
- A session guard prevents the launcher from starting a second game instance when the XServer activity returns to the foreground.
- The user selects the installed game folder through Android's Storage Access Framework.
- For supported shared internal-storage folders (primary volume), the launcher validates the native path and maps it as an additional drive in a selected Winlator container without copying game files.
- The launcher detects `NSUNSR.exe` in the selected folder root and passes its validated path to the existing in-process `XServerDisplayActivity`.
- A bundled generic Xbox-style touch-control profile is installed into Winlator's own profile store and selected when launching from the NSR screen. Its actual layout and game-specific behavior still require device testing.
- Existing physical gamepad handling is provided by Winlator's upstream input stack and remains unverified with this game.
- Non-primary SAF providers and SD-card mapping are intentionally rejected rather than mapped to guessed filesystem paths.

## Latest build

GitHub Actions [run #42](https://github.com/suisuisui734-spec/NSR-Launcher/actions/runs/47640473386) completed successfully for commit `5cdd788978a26953313734018ed17c4fb143d98c`.

Artifact: `nsr-launcher-debug` — 156,665,053 bytes (about 149.4 MiB). SHA-256: `1e65fe924d0963a6af8b355681afd46ac38d2d53aa1a47d05a9d5adf58df6571`.

This is a debug APK, not a signed release build. Successful compilation does not prove that the game boots or performs acceptably on a physical device.

## Next engineering gates

1. Audit APK packaging and the integration/launch flow.
2. Test installation, folder permission, drive mapping, executable detection, and game launch on physical Android hardware.
3. Add diagnostics and tune the virtual controls after observing actual behavior.
4. Measure graphics/runtime behavior on the target MediaTek/Mali device before making performance claims.
5. Complete release signing and license/dependency review before distribution.

## Licensing

Preserve all upstream copyright and license notices. The upstream baseline and inspected license notes are documented in [docs/UPSTREAM_BASELINE.md](docs/UPSTREAM_BASELINE.md). Bundled dependencies and runtime payloads require a complete distribution audit.
