#pragma once
#include <cstddef>
#include <cstdint>
#include <shared_mutex>
#include <vector>

namespace nsr::native {
enum class MemoryPermission : uint8_t { Read=1u, Write=2u, Execute=4u };
enum class MemoryError : uint8_t {
    None, InvalidArgument, AddressOverflow, OutOfMemory, Overlap,
    Unmapped, PermissionDenied, CrossRegionAccess
};

constexpr uint8_t permission(MemoryPermission p) noexcept {
    return static_cast<uint8_t>(p);
}
constexpr uint8_t operator|(MemoryPermission a, MemoryPermission b) noexcept {
    return permission(a) | permission(b);
}

// Sparse 32-bit guest address space. Mappings are non-overlapping and each
// access must fit wholly inside one mapped region. No host pointer escapes.
class GuestMemory32 final {
public:
    explicit GuestMemory32(size_t capacity_limit = 256u * 1024u * 1024u) noexcept;
    GuestMemory32(const GuestMemory32&) = delete;
    GuestMemory32& operator=(const GuestMemory32&) = delete;

    bool map(uint32_t base, size_t size, uint8_t permissions,
             MemoryError* error = nullptr);
    bool unmap(uint32_t base, MemoryError* error = nullptr);
    bool protect(uint32_t base, uint8_t permissions,
                 MemoryError* error = nullptr);

    bool read8(uint32_t address, uint8_t& value,
               MemoryError* error = nullptr) const;
    bool read16(uint32_t address, uint16_t& value,
                MemoryError* error = nullptr) const;
    bool read32(uint32_t address, uint32_t& value,
                MemoryError* error = nullptr) const;
    bool write8(uint32_t address, uint8_t value,
                MemoryError* error = nullptr);
    bool write16(uint32_t address, uint16_t value,
                 MemoryError* error = nullptr);
    bool write32(uint32_t address, uint32_t value,
                 MemoryError* error = nullptr);
    bool read_bytes(uint32_t address, void* destination, size_t size,
                    MemoryError* error = nullptr) const;
    bool write_bytes(uint32_t address, const void* source, size_t size,
                     MemoryError* error = nullptr);
    bool fetch(uint32_t address, void* destination, size_t size,
               MemoryError* error = nullptr) const;

    size_t mapped_bytes() const noexcept;
    size_t region_count() const noexcept;

private:
    struct Region {
        uint32_t base;
        uint64_t end;
        uint8_t permissions;
        std::vector<uint8_t> bytes;
    };

    static bool valid_permissions(uint8_t permissions) noexcept;
    static void set_error(MemoryError* out, MemoryError value) noexcept;
    std::vector<Region>::const_iterator find_region(uint32_t address) const noexcept;
    std::vector<Region>::iterator find_region(uint32_t address) noexcept;
    bool read_impl(uint32_t address, void* destination, size_t size,
                   uint8_t required, MemoryError* error) const;
    bool write_impl(uint32_t address, const void* source, size_t size,
                    MemoryError* error);

    const size_t capacity_limit_;
    mutable std::shared_mutex mutex_;
    std::vector<Region> regions_;
    size_t mapped_bytes_ = 0;
};
} // namespace nsr::native
