# NSR Launcher

Android launcher for a user-installed copy of Naruto Shippuden: Ultimate Ninja Storm Revolution (PC).

## Scope
- Android ARM64 application.
- Touchscreen and gamepad-oriented interface.
- User selects the existing game folder through Android's Storage Access Framework.
- Winlator integration is isolated behind a backend adapter.
- Runtime and container payloads are kept separate from the launcher APK.

## Safety and compatibility
- This project does not include game binaries or copyrighted game assets.
- No launch command is enabled until the Official Winlator integration contract is verified from source.
- Runtime, graphics-driver, and container compatibility must be detected rather than assumed.
- MediaTek/Mali compatibility is a test target, not a guaranteed performance claim.

## Current status
- Repository bootstrap documentation only.
- Android application source and CI build have not yet been committed.
- Backend integration is pending source/API verification.

## Planned milestones
1. Android project skeleton and CI build.
2. SAF game-folder selection and validation.
3. Backend capability detection and adapter.
4. Touch/gamepad configuration.
5. Diagnostics, save backup, and device testing.
