# NSR Launcher

Android launcher foundation for a user-installed PC copy of Naruto Shippuden: Ultimate Ninja Storm Revolution.

## Implemented
- Kotlin Android application module with Jetpack Compose.
- Storage Access Framework folder picker.
- Persistable folder permission handling.
- Basic top-level EXE discovery (up to 100 candidates).
- GitHub Actions workflow for a debug APK build.

## Not implemented
- Winlator container discovery or game launch.
- Runtime installation and management.
- Touchscreen/gamepad mapping.
- Save backup and diagnostics.

The launcher does not invoke undocumented Winlator actions. Backend integration will be added only after the Official Winlator source contract is verified.

## Build
GitHub Actions builds the debug APK using JDK 17 and Gradle 8.9.
