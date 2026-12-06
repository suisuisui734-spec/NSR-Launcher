#pragma once
#include "nsr/recompiler.h"
#include "nsr/guest_memory.h"
#include <cstddef>
#include <cstdint>

namespace nsr::native {
enum class MemoryOpError : uint8_t {
    None, InvalidArgument, UnsupportedOpcode, InvalidAddressEncoding,
    MemoryAccessFailed, InvalidStackPointer
};

bool execute_mov_memory32(const uint8_t* instruction, size_t length,
                          X86Context32& context, GuestMemory32& memory,
                          MemoryOpError* error = nullptr) noexcept;

// CALL rel32 (E8), RET (C3), and RET imm16 (C2).
// State is committed only after required stack memory access succeeds.
bool execute_control_flow32(const uint8_t* instruction, size_t length,
                            X86Context32& context, GuestMemory32& memory,
                            MemoryOpError* error = nullptr) noexcept;

// PUSH/POP r32 (50-5F), PUSH imm32 (68), and sign-extended PUSH imm8 (6A).
bool execute_stack_op32(const uint8_t* instruction, size_t length,
                        X86Context32& context, GuestMemory32& memory,
                        MemoryOpError* error = nullptr) noexcept;
} // namespace nsr::native
