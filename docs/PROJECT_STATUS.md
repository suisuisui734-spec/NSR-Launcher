# NSR Native ARM64 — Project Status

## Direction
This branch replaces the previous Winlator-based approach with an independent Android ARM64 research track. No Winlator, Wine, Box64, or Windows container is part of this branch.

## Implemented
- Root Android launcher remains a standalone Kotlin/Compose app with SAF folder scanning.
- Gradle config targets arm64-v8a and builds native code through Android NDK/CMake.
- C++17 AArch64 backend translates a conservative x86-32 straight-line subset: NOP, MOV immediate, register-only MOV/ADD/SUB/XOR.
- JNI bridge exposes native backend version.
- Host tests validate selected AArch64 instruction encodings and fail-closed behavior for unsupported inputs.
- CI builds/tests the host backend, builds the Android APK, and checks the packaged arm64-v8a shared library.

## Explicit limitations
- Not a complete x86 recompiler and cannot execute NSUNSR.exe.
- No memory operands, branches, calls, stack instructions, RET, EFLAGS semantics, x87, or SSE yet.
- No Windows API compatibility layer.
- No Direct3D 9 renderer, audio backend, or game-specific input implementation.
- No game boot or device performance test has been completed.
- APK compilation does not prove game compatibility.

## Next
1. Complete instruction decoding and x86 flags semantics.
2. Implement guest memory/stack and control-flow dispatch.
3. Add exception and calling-convention handling.
4. Build Windows API replacements and D3D9/audio/input layers.
5. Validate each subsystem on the target ARM64 MediaTek/Mali device.
