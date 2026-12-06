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

## Source baseline

- Official Winlator parent is pinned as `vendor/official-winlator`.
- Its nested Android application source is the `app` submodule.
- Nested upstream dependencies are initialized recursively in CI.
- Exact SHAs and verified build facts: [UPSTREAM_BASELINE.md](UPSTREAM_BASELINE.md).

## Implemented in source

- Recursive pinning of Official Winlator source and nested submodules.
- CI verifies that submodules are checked out at their pinned commits.
- `integration/apply.py` applies the NSR source overlay to the pinned upstream Android app and fails closed if expected source anchors change.
- `NSRLauncherFragment` is integrated into the existing MainActivity navigation as the default screen.
- App display name and navigation label are changed to NSR Launcher.
- Game folder selection uses Android SAF, requests persistable access, stores the tree URI, and checks that the read permission remains available.
- Existing Winlator container and shortcut screens are accessible from the NSR screen within the same app process.

## Not yet implemented

- SAF-to-Wine filesystem bridge or safe import mechanism.
- Automatic NSR executable discovery and validation.
- NSR launch coordinator that selects a container and invokes the existing in-process Winlator launch flow.
- Dedicated NSR touchscreen/gamepad profile.
- Save backup, diagnostics, and real-device testing.

The folder picker currently stores a URI only. It does not convert that URI into a filesystem path, import game files, or launch the game.

## Build status

The previous upstream-only baseline build succeeded in GitHub Actions run [47637259709](https://github.com/suisuisui734-spec/NSR-Launcher/actions/runs/47637259709). That artifact was an unmodified upstream baseline. A new CI run is triggered by the integration commits and must pass before the modified APK is considered build-verified.

## Next gates

1. Verify the integration build and fix compile/runtime issues.
2. Implement and test the game-file bridge.
3. Add executable selection and in-process container launch.
4. Add controller configuration and automated tests.
5. Validate on the target MediaTek/Mali device; report actual observations only.

No FPS, stability, or game compatibility improvement is claimed until measured on-device.
