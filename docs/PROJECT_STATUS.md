# NSR Launcher

Android launcher for a user-installed copy of Naruto Shippuden: Ultimate Ninja Storm Revolution (PC), intended to run through Official Winlator.

## Scope
- Android ARM64 target.
- Touchscreen and gamepad-oriented interface.
- User selects an existing game folder through Android Storage Access Framework (SAF).
- Winlator integration runs in the host application process.
- Runtime and container payloads remain separate from the launcher APK.
- MediaTek/Mali is a validation target, not a guaranteed performance claim.

## Implemented
- Kotlin Android application foundation with Jetpack Compose.
- SAF folder selection and persisted read-only permission.
- Restoration of the selected folder when permission remains valid.
- Bounded recursive EXE discovery on an IO dispatcher.
- Candidate EXE selection and persistence.
- GitHub Actions debug APK build.

## Current build status
- Latest source commit: `03bc45036528a0e7f0191c9992b4fc2d4e6388de`.
- Latest Android CI run: [run 6](https://github.com/suisuisui734-spec/NSR-Launcher/actions/runs/47636205409).
- CI result: successful debug APK build and artifact upload.
- This confirms compilation only; it does not confirm Winlator integration, game launch, graphics compatibility, controller behavior, or device stability.

## Backend integration findings
- Official Winlator's container state is private to its application sandbox.
- Its X server display activity is internal and non-exported.
- SAF `content://` URIs are not native filesystem paths and cannot be passed directly to Wine.
- NSR will be integrated into the Official Winlator host app, reusing its existing container, shortcut, Wine/Box64, X server, and input subsystems. No guessed external Intent API will be used.

## Upstream baseline
The exact upstream parent and submodule commit IDs, verified Android build facts, integration decision, and license notes are recorded in [UPSTREAM_BASELINE.md](UPSTREAM_BASELINE.md). These revisions must remain pinned for reproducible integration.

## Not implemented yet
- Merged Official Winlator host application.
- Container selection and launch coordinator.
- Verified SAF-to-guest file access/import workflow.
- Touchscreen/gamepad profile integration.
- Save backup and diagnostics.
- Real-device compatibility testing.

## Engineering gates
1. Import the pinned Official Winlator source and preserve its submodule revisions.
2. Migrate the NSR UI into the host app without duplicate package/application identifiers.
3. Implement the in-process launch flow using verified upstream classes.
4. Add automated tests and build the merged application in CI.
5. Test on the target MediaTek/Mali device and report actual results.

The launcher does not include game binaries or copyrighted game assets. It does not claim to increase FPS or guarantee that the game runs on every device.
