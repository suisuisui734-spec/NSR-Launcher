#include "nsr/memory_ops.h"
#include "nsr/effective_address.h"

namespace nsr::native {
namespace {
void set_error(MemoryOpError* out, MemoryOpError value) noexcept {
    if (out) *out = value;
}
} // namespace

bool execute_mov_memory32(const uint8_t* instruction, size_t length,
                          X86Context32& context, GuestMemory32& memory,
                          MemoryOpError* error) noexcept {
    set_error(error, MemoryOpError::None);
    if (!instruction || length < 2) {
        set_error(error, MemoryOpError::InvalidArgument);
        return false;
    }
    const uint8_t opcode = instruction[0];
    if (opcode != 0x8B && opcode != 0x89) {
        set_error(error, MemoryOpError::UnsupportedOpcode);
        return false;
    }

    EffectiveAddress32 ea{};
    AddressDecodeError decode_error{};
    if (!decode_effective_address32(instruction, length, 1, ea, &decode_error)) {
        set_error(error, MemoryOpError::InvalidAddressEncoding);
        return false;
    }

    const uint8_t modrm = instruction[1];
    const uint8_t reg = (modrm >> 3) & 7u;
    const uint32_t address = evaluate_effective_address32(ea, context.gpr);
    const uint32_t next_eip = context.eip + uint32_t(1u + ea.encoded_size);

    if (opcode == 0x8B) {
        uint32_t value = 0;
        if (!memory.read32(address, value)) {
            set_error(error, MemoryOpError::MemoryAccessFailed);
            return false;
        }
        context.gpr[reg] = value;
    } else {
        if (!memory.write32(address, context.gpr[reg])) {
            set_error(error, MemoryOpError::MemoryAccessFailed);
            return false;
        }
    }
    context.eip = next_eip;
    return true;
}
} // namespace nsr::native
