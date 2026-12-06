#include "nsr/instruction_dispatcher.h"
#include "nsr/instruction_decoder.h"

namespace nsr::native {

bool execute_instruction32(const uint8_t* instruction, size_t length,
                           X86Context32& context, GuestMemory32& memory,
                           MemoryOpError* error) noexcept {
    if (error) *error = MemoryOpError::None;

    if (!instruction || length == 0) {
        if (error) *error = MemoryOpError::InvalidArgument;
        return false;
    }

    DecodedInstruction32 decoded{};
    InstructionDecodeError32 decode_error{};
    if (!decode_instruction32(instruction, length, decoded, &decode_error)) {
        if (error) {
            *error = decode_error == InstructionDecodeError32::InvalidArgument
                         ? MemoryOpError::InvalidArgument
                     : decode_error == InstructionDecodeError32::UnsupportedOpcode
                         ? MemoryOpError::UnsupportedOpcode
                         : MemoryOpError::InvalidAddressEncoding;
        }
        return false;
    }

    switch (decoded.kind) {
        case InstructionKind32::MovMemory:
            return execute_mov_memory32(instruction, decoded.length, context, memory, error);
        case InstructionKind32::Stack:
            return execute_stack_op32(instruction, decoded.length, context, memory, error);
        case InstructionKind32::ControlFlow:
            return execute_control_flow32(instruction, decoded.length, context, memory, error);
    }

    if (error) *error = MemoryOpError::UnsupportedOpcode;
    return false;
}

} // namespace nsr::native
