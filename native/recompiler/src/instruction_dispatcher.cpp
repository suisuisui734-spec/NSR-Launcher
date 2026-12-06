#include "nsr/instruction_dispatcher.h"

namespace nsr::native {

bool execute_instruction32(const uint8_t* instruction, size_t length,
                           X86Context32& context, GuestMemory32& memory,
                           MemoryOpError* error) noexcept {
    if (error) *error = MemoryOpError::None;
    if (!instruction || length == 0) {
        if (error) *error = MemoryOpError::InvalidArgument;
        return false;
    }

    const uint8_t opcode = instruction[0];
    if (opcode == 0x8B || opcode == 0x89) {
        return execute_mov_memory32(instruction, length, context, memory, error);
    }
    if ((opcode >= 0x50 && opcode <= 0x5F) ||
        opcode == 0x68 || opcode == 0x6A) {
        return execute_stack_op32(instruction, length, context, memory, error);
    }
    if (opcode == 0xE8 || opcode == 0xC2 || opcode == 0xC3) {
        return execute_control_flow32(instruction, length, context, memory, error);
    }

    if (error) *error = MemoryOpError::UnsupportedOpcode;
    return false;
}

} // namespace nsr::native
