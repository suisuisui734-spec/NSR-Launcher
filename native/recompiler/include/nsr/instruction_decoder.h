#pragma once
#include <cstddef>
#include <cstdint>
namespace nsr::native {
enum class InstructionKind32 : uint8_t { MovMemory, Stack, ControlFlow };
enum class InstructionDecodeError32 : uint8_t { None, InvalidArgument, Truncated, UnsupportedOpcode, InvalidEncoding, InstructionTooLong };
struct DecodedInstruction32 { InstructionKind32 kind = InstructionKind32::MovMemory; size_t length = 0; };
bool decode_instruction32(const uint8_t* bytes, size_t available, DecodedInstruction32& decoded, InstructionDecodeError32* error = nullptr) noexcept;
} // namespace nsr::native
