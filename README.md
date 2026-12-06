# NSR Native ARM64

Standalone Android application research project for a native ARM64 porting path for Naruto Shippuden: Ultimate Ninja Storm Revolution.

## Architecture direction

This branch is the native ARM64 track. It does not use Winlator, Wine, Box64, or a Windows compatibility container. The APK builds an Android ARM64 JNI library containing the first x86-32-to-AArch64 recompiler backend slice.

The game has no source code available in this project. A native port therefore requires binary analysis, instruction translation/recompilation, reconstruction of required platform APIs, and replacement graphics/audio/input backends. There is no claim that the current prototype can boot the game.

## Current implementation

- Android launcher prototype with Storage Access Framework game-folder selection.
- Android NDK/CMake integration restricted to arm64-v8a.
- C++17 AArch64 code generator for a conservative x86-32 straight-line instruction subset.
- JNI entry point reports the loaded native backend version.
- Host CI tests the encoder and Android CI builds the standalone APK and verifies that libnsr_native.so is packaged.

## Recompiler subset

Supported: NOP, MOV r32,imm32, register-only MOV, ADD, SUB, XOR. Memory operands, branches, calls, stack operations, RET, flags semantics, x87, SSE, and unknown instructions are rejected. Arithmetic marks EFLAGS invalid; the backend does not yet implement a complete guest execution model.

## Build

Host tests:

```sh
cmake -S native/recompiler -B build/host -DNSR_BUILD_TESTS=ON
cmake --build build/host --parallel
ctest --test-dir build/host --output-on-failure
```

Android APK:

```sh
gradle :app:assembleDebug
```

## Next engineering gates

1. Complete x86 decoding and precise EFLAGS semantics.
2. Add guest memory, stack, and calling-convention support.
3. Build basic-block/control-flow handling and a dispatcher.
4. Add a safe executable code cache and instruction-cache synchronization.
5. Reconstruct the required Windows API surface.
6. Implement Direct3D 9, audio, and input compatibility on Android/Mali.
7. Test incrementally on ARM64 hardware before attempting the full game.

The user supplies their own game files. This repository does not include game binaries or copyrighted assets.
