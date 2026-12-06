# NSR Winlator — Project Status

## Product definition

One modified Official Winlator Android application, with NSR-specific functionality integrated in the same host process. A separate APK wrapper is explicitly out of scope.

## Target and constraints

- Android ARM64.
- MediaTek/Mali device is the validation target, not a guaranteed compatibility or performance claim.
- Touchscreen and gamepad use Winlator's existing input stack.
- The game is already installed by the user; this repository does not distribute game binaries/assets.
- Reuse upstream container/runtime/graphics/audio/X server components.
- Keep optional runtime payloads separate from the APK when supported by the upstream installation model.

## Source baseline

- Official Winlator parent is pinned as `vendor/official-winlator`.
- Its nested Android application source is the `app` submodule.
- Nested upstream dependencies are initialized recursively in CI.
- Exact SHAs and verified build facts: [UPSTREAM_BASELINE.md](UPSTREAM_BASELINE.md).

## Implemented

- Recursive pinning of Official Winlator source and nested submodules.
- CI verifies that submodules are checked out at the pinned commits.
- CI workflow has been changed to build `vendor/official-winlator/app` (the Official Winlator host project) instead of the root standalone prototype.
- Root-level Kotlin/Compose folder scanner remains as migration reference only.

## Not yet implemented

- NSR UI integrated into the Official Winlator MainActivity/navigation.
- Verified SAF-to-private-filesystem import/access bridge.
- NSR game executable selection inside a Winlator container.
- In-process launch coordinator using existing Winlator APIs.
- NSR touchscreen/gamepad profile.
- Save backup, diagnostics, and real-device testing.

## Build status

The workflow was updated in commit `c8df6447dcd5fc9aeae8353399a7c10fe9577c5e`. Its build result is pending verification. Do not treat the previous standalone prototype CI success as proof that the Official Winlator host builds, and do not treat an upstream-baseline APK as a completed NSR build.

## Next gates

1. Verify the new host-app CI build and fix reproducible build issues.
2. Integrate NSR UI in-process without adding a second application ID or package.
3. Implement and test the game-file bridge and container launch flow.
4. Add controller configuration and automated tests.
5. Validate on the target MediaTek/Mali device; report actual observations only.

No FPS, stability, or game compatibility improvement is claimed until measured on-device.
