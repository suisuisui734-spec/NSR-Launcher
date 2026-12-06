#pragma once
#include <cstddef>
#include <cstdint>

namespace nsr::native {
enum class AddressDecodeError : uint8_t {
    None, InvalidArgument, Truncated, RegisterOperand
};
struct EffectiveAddress32 {
    bool has_base = false;
    bool has_index = false;
    uint8_t base_register = 0;
    uint8_t index_register = 0;
    uint8_t scale = 1;
    int32_t displacement = 0;
    size_t encoded_size = 0;
};
bool decode_effective_address32(const uint8_t* bytes, size_t length,
                                size_t offset, EffectiveAddress32& result,
                                AddressDecodeError* error = nullptr) noexcept;
uint32_t evaluate_effective_address32(const EffectiveAddress32& address,
                                      const uint32_t gpr[8]) noexcept;
} // namespace nsr::native
