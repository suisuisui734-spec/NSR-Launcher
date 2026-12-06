#pragma once
#include "nsr/memory_ops.h"

namespace nsr::native {

// One-instruction interpreter dispatcher. It never advances EIP on failure.
bool execute_instruction32(const uint8_t* instruction, size_t length,
                           X86Context32& context, GuestMemory32& memory,
                           MemoryOpError* error = nullptr) noexcept;

} // namespace nsr::native
