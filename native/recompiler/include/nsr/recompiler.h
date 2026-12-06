#pragma once
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace nsr::native {
struct X86Context32 {
    uint32_t gpr[8]; // EAX, ECX, EDX, EBX, ESP, EBP, ESI, EDI
    uint32_t eip;
    uint32_t eflags;
    uint32_t flags_valid;
    uint32_t nzcv; // AArch64 NZCV snapshot; dispatcher restores before condition evaluation
};
static_assert(offsetof(X86Context32, eip) == 32);
static_assert(offsetof(X86Context32, flags_valid) == 40);

struct CompileResult {
    bool ok = false;
    std::string error;
    uint32_t guest_start = 0;
    uint32_t guest_end = 0;
    size_t instruction_count = 0;
    bool invalidates_flags = false;
    std::vector<uint32_t> aarch64_words;
    std::vector<uint8_t> machine_code() const;
};

// Conservative straight-line x86-32 subset. Rejects memory, branches, calls,
// stack operations, prefixes, and all opcodes outside the documented subset.
CompileResult compile_block(const uint8_t* bytes, size_t length,
                            uint32_t guest_start, size_t max_instructions = 256);
} // namespace nsr::native
