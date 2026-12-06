#include "nsr/memory_ops.h"
#include "nsr/effective_address.h"

namespace nsr::native {
namespace {
void set_error(MemoryOpError* out, MemoryOpError value) noexcept {
    if (out) *out = value;
}
uint32_t read_le32(const uint8_t* p) noexcept {
    return uint32_t(p[0]) | (uint32_t(p[1]) << 8) |
           (uint32_t(p[2]) << 16) | (uint32_t(p[3]) << 24);
}
}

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
    const uint8_t reg = (instruction[1] >> 3) & 7u;
    const uint32_t address = evaluate_effective_address32(ea, context.gpr);
    const uint32_t next_eip = context.eip + uint32_t(1u + ea.encoded_size);
    if (opcode == 0x8B) {
        uint32_t value = 0;
        if (!memory.read32(address, value)) {
            set_error(error, MemoryOpError::MemoryAccessFailed);
            return false;
        }
        context.gpr[reg] = value;
    } else if (!memory.write32(address, context.gpr[reg])) {
        set_error(error, MemoryOpError::MemoryAccessFailed);
        return false;
    }
    context.eip = next_eip;
    return true;
}

bool execute_stack_op32(const uint8_t* instruction, size_t length,
                        X86Context32& context, GuestMemory32& memory,
                        MemoryOpError* error) noexcept {
    set_error(error, MemoryOpError::None);
    if (!instruction || length == 0) {
        set_error(error, MemoryOpError::InvalidArgument);
        return false;
    }
    const uint8_t opcode = instruction[0];
    const bool push_register = opcode >= 0x50 && opcode <= 0x57;
    const bool pop_register = opcode >= 0x58 && opcode <= 0x5F;
    const bool push_imm32 = opcode == 0x68;
    const bool push_imm8 = opcode == 0x6A;
    if (!push_register && !pop_register && !push_imm32 && !push_imm8) {
        set_error(error, MemoryOpError::UnsupportedOpcode);
        return false;
    }

    uint32_t value = 0;
    size_t size = 1;
    uint8_t reg = 0;
    if (push_register || pop_register) {
        reg = opcode & 7u;
        if (push_register) value = context.gpr[reg];
    } else if (push_imm32) {
        if (length < 5) {
            set_error(error, MemoryOpError::InvalidArgument);
            return false;
        }
        value = read_le32(instruction + 1);
        size = 5;
    } else {
        if (length < 2) {
            set_error(error, MemoryOpError::InvalidArgument);
            return false;
        }
        const uint8_t imm = instruction[1];
        value = imm < 0x80u ? uint32_t(imm) : (0xFFFFFF00u | uint32_t(imm));
        size = 2;
    }

    const uint32_t old_esp = context.gpr[4];
    if (push_register || push_imm32 || push_imm8) {
        const uint32_t new_esp = old_esp - 4u;
        if (!memory.write32(new_esp, value)) {
            set_error(error, MemoryOpError::MemoryAccessFailed);
            return false;
        }
        context.gpr[4] = new_esp;
    } else {
        uint32_t popped = 0;
        if (!memory.read32(old_esp, popped)) {
            set_error(error, MemoryOpError::MemoryAccessFailed);
            return false;
        }
        const uint32_t new_esp = old_esp + 4u;
        if (reg == 4) context.gpr[4] = popped;
        else {
            context.gpr[reg] = popped;
            context.gpr[4] = new_esp;
        }
    }
    context.eip += uint32_t(size);
    return true;
}

bool execute_control_flow32(const uint8_t* instruction, size_t length,
                            X86Context32& context, GuestMemory32& memory,
                            MemoryOpError* error) noexcept {
    set_error(error, MemoryOpError::None);
    if (!instruction || length == 0) {
        set_error(error, MemoryOpError::InvalidArgument);
        return false;
    }
    const uint8_t opcode = instruction[0];
    if (opcode == 0xE8) {
        if (length < 5) {
            set_error(error, MemoryOpError::InvalidArgument);
            return false;
        }
        const uint32_t return_eip = context.eip + 5u;
        const uint32_t target = return_eip +
            static_cast<uint32_t>(static_cast<int32_t>(read_le32(instruction + 1)));
        const uint32_t new_esp = context.gpr[4] - 4u;
        if (!memory.write32(new_esp, return_eip)) {
            set_error(error, MemoryOpError::MemoryAccessFailed);
            return false;
        }
        context.gpr[4] = new_esp;
        context.eip = target;
        return true;
    }
    if (opcode == 0xC3 || opcode == 0xC2) {
        uint32_t extra = 0;
        if (opcode == 0xC2) {
            if (length < 3) {
                set_error(error, MemoryOpError::InvalidArgument);
                return false;
            }
            extra = uint32_t(instruction[1]) | (uint32_t(instruction[2]) << 8);
        }
        uint32_t target = 0;
        const uint32_t old_esp = context.gpr[4];
        if (!memory.read32(old_esp, target)) {
            set_error(error, MemoryOpError::MemoryAccessFailed);
            return false;
        }
        context.gpr[4] = old_esp + 4u + extra;
        context.eip = target;
        return true;
    }
    set_error(error, MemoryOpError::UnsupportedOpcode);
    return false;
}
} // namespace nsr::native
