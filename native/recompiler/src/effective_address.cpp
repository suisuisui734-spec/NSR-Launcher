#include "nsr/effective_address.h"
#include <cstring>

namespace nsr::native {
namespace {
void set_error(AddressDecodeError* out, AddressDecodeError value) noexcept {
    if (out) *out = value;
}
bool read_u8(const uint8_t* bytes, size_t length, size_t& at,
             uint8_t& value) noexcept {
    if (at >= length) return false;
    value = bytes[at++];
    return true;
}
bool read_u32(const uint8_t* bytes, size_t length, size_t& at,
              uint32_t& value) noexcept {
    if (at > length || length - at < 4) return false;
    value = uint32_t(bytes[at]) |
            (uint32_t(bytes[at + 1]) << 8) |
            (uint32_t(bytes[at + 2]) << 16) |
            (uint32_t(bytes[at + 3]) << 24);
    at += 4;
    return true;
}
int32_t signed_disp32(uint32_t raw) noexcept {
    int32_t value = 0;
    std::memcpy(&value, &raw, sizeof(value));
    return value;
}
} // namespace

bool decode_effective_address32(const uint8_t* bytes, size_t length,
                                size_t offset, EffectiveAddress32& result,
                                AddressDecodeError* error) noexcept {
    set_error(error, AddressDecodeError::None);
    result = {};
    if (!bytes || offset > length) {
        set_error(error, AddressDecodeError::InvalidArgument);
        return false;
    }
    if (offset == length) {
        set_error(error, AddressDecodeError::Truncated);
        return false;
    }

    size_t at = offset;
    uint8_t modrm = 0;
    if (!read_u8(bytes, length, at, modrm)) {
        set_error(error, AddressDecodeError::Truncated);
        return false;
    }
    const uint8_t mod = modrm >> 6;
    const uint8_t rm = modrm & 7u;
    if (mod == 3) {
        set_error(error, AddressDecodeError::RegisterOperand);
        return false;
    }

    if (rm == 4) {
        uint8_t sib = 0;
        if (!read_u8(bytes, length, at, sib)) {
            set_error(error, AddressDecodeError::Truncated);
            return false;
        }
        const uint8_t scale_bits = sib >> 6;
        const uint8_t index = (sib >> 3) & 7u;
        const uint8_t base = sib & 7u;
        result.scale = uint8_t(1u << scale_bits);
        if (index != 4) {
            result.has_index = true;
            result.index_register = index;
        }
        if (mod != 0 || base != 5) {
            result.has_base = true;
            result.base_register = base;
        } else {
            uint32_t raw = 0;
            if (!read_u32(bytes, length, at, raw)) {
                set_error(error, AddressDecodeError::Truncated);
                result = {};
                return false;
            }
            result.displacement = signed_disp32(raw);
        }
    } else if (mod == 0 && rm == 5) {
        uint32_t raw = 0;
        if (!read_u32(bytes, length, at, raw)) {
            set_error(error, AddressDecodeError::Truncated);
            result = {};
            return false;
        }
        result.displacement = signed_disp32(raw);
    } else {
        result.has_base = true;
        result.base_register = rm;
    }

    if (mod == 1) {
        uint8_t raw = 0;
        if (!read_u8(bytes, length, at, raw)) {
            set_error(error, AddressDecodeError::Truncated);
            result = {};
            return false;
        }
        result.displacement = raw < 0x80u ? int32_t(raw) : int32_t(raw) - 256;
    } else if (mod == 2) {
        uint32_t raw = 0;
        if (!read_u32(bytes, length, at, raw)) {
            set_error(error, AddressDecodeError::Truncated);
            result = {};
            return false;
        }
        result.displacement = signed_disp32(raw);
    }

    result.encoded_size = at - offset;
    return true;
}

uint32_t evaluate_effective_address32(const EffectiveAddress32& address,
                                      const uint32_t gpr[8]) noexcept {
    if (!gpr) return 0;
    uint32_t value = static_cast<uint32_t>(address.displacement);
    if (address.has_base) value += gpr[address.base_register & 7u];
    if (address.has_index) {
        value += gpr[address.index_register & 7u] * uint32_t(address.scale);
    }
    return value;
}
} // namespace nsr::native
