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

// Supports PUSH/POP r32 (50-5F), PUSH imm32 (68), and PUSH sign-extended
// imm8 (6A). Stack pointer and destination are committed only on success.
bool execute_stack_op32(const uint8_t* instruction, size_t length,
                        X86Context32& context, GuestMemory32& memory,
                        MemoryOpError* error = nullptr) noexcept;
} // namespace nsr::native
