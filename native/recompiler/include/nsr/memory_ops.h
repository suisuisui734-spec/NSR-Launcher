#pragma once
#include "nsr/recompiler.h"
#include "nsr/guest_memory.h"
#include <cstddef>
#include <cstdint>

namespace nsr::native {
enum class MemoryOpError : uint8_t {
    None, InvalidArgument, UnsupportedOpcode, InvalidAddressEncoding,
    MemoryAccessFailed
};

// Executes one x86-32 MOV r32,[r/m32] (8B) or MOV [r/m32],r32 (89).
// Context and EIP are committed only after the complete memory operation succeeds.
bool execute_mov_memory32(const uint8_t* instruction, size_t length,
                          X86Context32& context, GuestMemory32& memory,
                          MemoryOpError* error = nullptr) noexcept;
} // namespace nsr::native
