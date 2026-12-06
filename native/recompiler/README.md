# NSR Native ARM64 recompiler core — stage 1

C++17 AArch64 code generator for a deliberately small x86-32 straight-line block subset.

Supported: NOP (90), MOV r32,imm32 (B8-BF), register-only MOV (89/8B), ADD (01/03), SUB (29/2B), XOR (31/33), CMP (39/3B), TEST (85). ModRM must use mod=3.

The generated function ABI takes X86Context32* in x0, keeps it in x8, maps EAX..EDI to w9..w16, writes the guest GPRs and continuation EIP back, and returns to the dispatcher. Arithmetic and compare/test operations use AArch64 NZCV-producing instructions. The generated block snapshots NZCV into X86Context32::nzcv and sets flags_valid=1. This is an internal NZCV snapshot, not yet a complete x86 EFLAGS representation; parity and auxiliary-carry semantics and Jcc dispatch are still pending.

Memory operands, prefixes, branches, calls, stack operations, RET, x87, SSE, and every unsupported opcode are rejected. The backend does not allocate executable memory or execute generated code. The caller must later implement W^X allocation and instruction-cache synchronization.

Build/test: cmake -S . -B build -DNSR_BUILD_TESTS=ON && cmake --build build && ctest --test-dir build --output-on-failure

This is not yet capable of running NSUNSR.exe. Further work is required for x86 instruction coverage, flags, memory/stack semantics, control flow, exceptions, Windows APIs, Direct3D 9, audio, and input.
