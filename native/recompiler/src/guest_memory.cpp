#include "nsr/guest_memory.h"
#include <algorithm>
#include <cstring>
#include <limits>
#include <mutex>
#include <new>

namespace nsr::native {
namespace {
constexpr uint8_t kAllPermissions =
    permission(MemoryPermission::Read) |
    permission(MemoryPermission::Write) |
    permission(MemoryPermission::Execute);
}
GuestMemory32::GuestMemory32(size_t capacity_limit) noexcept
    : capacity_limit_(capacity_limit) {}

void GuestMemory32::set_error(MemoryError* out, MemoryError value) noexcept {
    if (out) *out = value;
}
bool GuestMemory32::valid_permissions(uint8_t p) noexcept {
    return p != 0 && (p & ~kAllPermissions) == 0;
}
auto GuestMemory32::find_region(uint32_t address) const noexcept
    -> std::vector<Region>::const_iterator {
    auto it = std::upper_bound(regions_.begin(), regions_.end(), address,
        [](uint32_t a, const Region& r) { return a < r.base; });
    if (it == regions_.begin()) return regions_.end();
    --it;
    return uint64_t(address) < it->end ? it : regions_.end();
}
auto GuestMemory32::find_region(uint32_t address) noexcept
    -> std::vector<Region>::iterator {
    auto it = std::upper_bound(regions_.begin(), regions_.end(), address,
        [](uint32_t a, const Region& r) { return a < r.base; });
    if (it == regions_.begin()) return regions_.end();
    --it;
    return uint64_t(address) < it->end ? it : regions_.end();
}

bool GuestMemory32::map(uint32_t base, size_t size, uint8_t perms, MemoryError* error) {
    set_error(error, MemoryError::None);
    if (size == 0 || !valid_permissions(perms)) {
        set_error(error, MemoryError::InvalidArgument); return false;
    }
    if (uint64_t(size) > (uint64_t{1} << 32) - uint64_t(base)) {
        set_error(error, MemoryError::AddressOverflow); return false;
    }
    std::unique_lock lock(mutex_);
    if (size > capacity_limit_ - std::min(capacity_limit_, mapped_bytes_)) {
        set_error(error, MemoryError::OutOfMemory); return false;
    }
    auto next = std::lower_bound(regions_.begin(), regions_.end(), base,
        [](const Region& r, uint32_t a) { return r.base < a; });
    const uint64_t end = uint64_t(base) + uint64_t(size);
    if ((next != regions_.end() && uint64_t(next->base) < end) ||
        (next != regions_.begin() && std::prev(next)->end > uint64_t(base))) {
        set_error(error, MemoryError::Overlap); return false;
    }
    try {
        Region region{base, end, perms, std::vector<uint8_t>(size, 0)};
        regions_.insert(next, std::move(region));
    } catch (const std::bad_alloc&) {
        set_error(error, MemoryError::OutOfMemory); return false;
    } catch (...) {
        set_error(error, MemoryError::InvalidArgument); return false;
    }
    mapped_bytes_ += size;
    return true;
}

bool GuestMemory32::unmap(uint32_t base, MemoryError* error) {
    set_error(error, MemoryError::None);
    std::unique_lock lock(mutex_);
    auto it = std::lower_bound(regions_.begin(), regions_.end(), base,
        [](const Region& r, uint32_t a) { return r.base < a; });
    if (it == regions_.end() || it->base != base) {
        set_error(error, MemoryError::Unmapped); return false;
    }
    mapped_bytes_ -= it->bytes.size();
    regions_.erase(it);
    return true;
}

bool GuestMemory32::protect(uint32_t base, uint8_t perms, MemoryError* error) {
    set_error(error, MemoryError::None);
    if (!valid_permissions(perms)) {
        set_error(error, MemoryError::InvalidArgument); return false;
    }
    std::unique_lock lock(mutex_);
    auto it = std::lower_bound(regions_.begin(), regions_.end(), base,
        [](const Region& r, uint32_t a) { return r.base < a; });
    if (it == regions_.end() || it->base != base) {
        set_error(error, MemoryError::Unmapped); return false;
    }
    it->permissions = perms;
    return true;
}

bool GuestMemory32::read_impl(uint32_t address, void* dst, size_t size,
                              uint8_t required, MemoryError* error) const {
    set_error(error, MemoryError::None);
    if (size == 0 || dst == nullptr) {
        set_error(error, MemoryError::InvalidArgument); return false;
    }
    if (uint64_t(size) > (uint64_t{1} << 32) - uint64_t(address)) {
        set_error(error, MemoryError::AddressOverflow); return false;
    }
    std::shared_lock lock(mutex_);
    auto it = find_region(address);
    if (it == regions_.end()) {
        set_error(error, MemoryError::Unmapped); return false;
    }
    const uint64_t end = uint64_t(address) + uint64_t(size);
    if (end > it->end) {
        set_error(error, MemoryError::CrossRegionAccess); return false;
    }
    if ((it->permissions & required) != required) {
        set_error(error, MemoryError::PermissionDenied); return false;
    }
    const size_t offset = size_t(uint64_t(address) - uint64_t(it->base));
    std::memcpy(dst, it->bytes.data() + offset, size);
    return true;
}

bool GuestMemory32::write_impl(uint32_t address, const void* src, size_t size,
                               MemoryError* error) {
    set_error(error, MemoryError::None);
    if (size == 0 || src == nullptr) {
        set_error(error, MemoryError::InvalidArgument); return false;
    }
    if (uint64_t(size) > (uint64_t{1} << 32) - uint64_t(address)) {
        set_error(error, MemoryError::AddressOverflow); return false;
    }
    std::unique_lock lock(mutex_);
    auto it = find_region(address);
    if (it == regions_.end()) {
        set_error(error, MemoryError::Unmapped); return false;
    }
    const uint64_t end = uint64_t(address) + uint64_t(size);
    if (end > it->end) {
        set_error(error, MemoryError::CrossRegionAccess); return false;
    }
    if ((it->permissions & permission(MemoryPermission::Write)) == 0) {
        set_error(error, MemoryError::PermissionDenied); return false;
    }
    const size_t offset = size_t(uint64_t(address) - uint64_t(it->base));
    std::memcpy(it->bytes.data() + offset, src, size);
    return true;
}

bool GuestMemory32::read_bytes(uint32_t a, void* d, size_t n, MemoryError* e) const {
    return read_impl(a, d, n, permission(MemoryPermission::Read), e);
}
bool GuestMemory32::fetch(uint32_t a, void* d, size_t n, MemoryError* e) const {
    return read_impl(a, d, n, permission(MemoryPermission::Execute), e);
}
bool GuestMemory32::write_bytes(uint32_t a, const void* s, size_t n, MemoryError* e) {
    return write_impl(a, s, n, e);
}
bool GuestMemory32::read8(uint32_t a, uint8_t& v, MemoryError* e) const {
    return read_bytes(a, &v, sizeof(v), e);
}
bool GuestMemory32::read16(uint32_t a, uint16_t& v, MemoryError* e) const {
    uint8_t b[2]; if (!read_bytes(a, b, sizeof(b), e)) return false;
    v = uint16_t(b[0]) | (uint16_t(b[1]) << 8); return true;
}
bool GuestMemory32::read32(uint32_t a, uint32_t& v, MemoryError* e) const {
    uint8_t b[4]; if (!read_bytes(a, b, sizeof(b), e)) return false;
    v = uint32_t(b[0]) | (uint32_t(b[1]) << 8) |
        (uint32_t(b[2]) << 16) | (uint32_t(b[3]) << 24); return true;
}
bool GuestMemory32::write8(uint32_t a, uint8_t v, MemoryError* e) {
    return write_bytes(a, &v, sizeof(v), e);
}
bool GuestMemory32::write16(uint32_t a, uint16_t v, MemoryError* e) {
    const uint8_t b[2]={uint8_t(v),uint8_t(v>>8)}; return write_bytes(a,b,sizeof(b),e);
}
bool GuestMemory32::write32(uint32_t a, uint32_t v, MemoryError* e) {
    const uint8_t b[4]={uint8_t(v),uint8_t(v>>8),uint8_t(v>>16),uint8_t(v>>24)};
    return write_bytes(a,b,sizeof(b),e);
}
size_t GuestMemory32::mapped_bytes() const noexcept {
    std::shared_lock lock(mutex_); return mapped_bytes_;
}
size_t GuestMemory32::region_count() const noexcept {
    std::shared_lock lock(mutex_); return regions_.size();
}
} // namespace nsr::native
