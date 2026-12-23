#include "zero_qemu/core/memory_bus.hpp"
#include <cstring>
#include <algorithm>

namespace zero_qemu {

VoidResult MemoryBus::add_region(PhysAddr base, GuestSize size, AccessPerm perm,
                                 std::string name, bool read_only) {
  if (size == 0) {
    return Error{ErrorCode::InvalidArgument, "region size must be > 0"};
  }
  // Overlap check
  for (const auto& r : regions_) {
    PhysAddr r_end = r.base + r.size;
    PhysAddr n_end = base + size;
    if (base < r_end && r.base < n_end) {
      return Error{ErrorCode::AlreadyExists,
                   "region overlaps existing region '" + r.name + "'"};
    }
  }
  MemoryRegion reg;
  reg.base = base;
  reg.size = size;
  reg.perm = perm;
  reg.name = std::move(name);
  reg.read_only = read_only;
  reg.data.assign(static_cast<usize>(size), 0);  // deterministic zero-init
  regions_.push_back(std::move(reg));
  return Unit{};
}

VoidResult MemoryBus::zero_region(PhysAddr base) {
  for (auto& r : regions_) {
    if (r.base == base) {
      std::fill(r.data.begin(), r.data.end(), u8{0});
      return Unit{};
    }
  }
  return Error{ErrorCode::NotFound, "region not found"};
}

void MemoryBus::clear() {
  regions_.clear();
}

Result<const MemoryRegion*> MemoryBus::find_region(PhysAddr addr, GuestSize len,
                                                   AccessPerm need) const {
  if (len == 0) {
    return Error{ErrorCode::InvalidArgument, "length must be > 0"};
  }
  for (const auto& r : regions_) {
    if (addr >= r.base && (addr + len) <= (r.base + r.size)) {
      if (!has_perm(r.perm, need)) {
        return Error{ErrorCode::PermissionDenied,
                     "access denied on region '" + r.name + "'"};
      }
      return &r;
    }
  }
  return Error{ErrorCode::OutOfBounds, "address out of any mapped region"};
}

Result<MemoryRegion*> MemoryBus::find_region_mut(PhysAddr addr, GuestSize len,
                                                 AccessPerm need) {
  auto r = find_region(addr, len, need);
  if (!r) return r.error();
  // const_cast is safe: we own the vector
  return const_cast<MemoryRegion*>(r.value());
}

Result<u8> MemoryBus::read8(PhysAddr addr) const {
  auto r = find_region(addr, 1, AccessPerm::Read);
  if (!r) return r.error();
  usize off = static_cast<usize>(addr - r.value()->base);
  return r.value()->data[off];
}

Result<u16> MemoryBus::read16(PhysAddr addr) const {
  auto bytes = read_bytes(addr, 2);
  if (!bytes) return bytes.error();
  u16 v = 0;
  std::memcpy(&v, bytes.value().data(), 2);
  return v;
}

Result<u32> MemoryBus::read32(PhysAddr addr) const {
  auto bytes = read_bytes(addr, 4);
  if (!bytes) return bytes.error();
  u32 v = 0;
  std::memcpy(&v, bytes.value().data(), 4);
  return v;
}

Result<u64> MemoryBus::read64(PhysAddr addr) const {
  auto bytes = read_bytes(addr, 8);
  if (!bytes) return bytes.error();
  u64 v = 0;
  std::memcpy(&v, bytes.value().data(), 8);
  return v;
}

VoidResult MemoryBus::write8(PhysAddr addr, u8 value) {
  auto r = find_region_mut(addr, 1, AccessPerm::Write);
  if (!r) return r.error();
  if (r.value()->read_only) {
    return Error{ErrorCode::PermissionDenied, "region is read-only"};
  }
  usize off = static_cast<usize>(addr - r.value()->base);
  r.value()->data[off] = value;
  return Unit{};
}

VoidResult MemoryBus::write16(PhysAddr addr, u16 value) {
  return write_bytes(addr, reinterpret_cast<const u8*>(&value), 2);
}

VoidResult MemoryBus::write32(PhysAddr addr, u32 value) {
  return write_bytes(addr, reinterpret_cast<const u8*>(&value), 4);
}

VoidResult MemoryBus::write64(PhysAddr addr, u64 value) {
  return write_bytes(addr, reinterpret_cast<const u8*>(&value), 8);
}

Result<std::vector<u8>> MemoryBus::read_bytes(PhysAddr addr, GuestSize len) const {
  auto r = find_region(addr, len, AccessPerm::Read);
  if (!r) return r.error();
  usize off = static_cast<usize>(addr - r.value()->base);
  std::vector<u8> out(r.value()->data.begin() + static_cast<std::ptrdiff_t>(off),
                      r.value()->data.begin() + static_cast<std::ptrdiff_t>(off + len));
  return out;
}

VoidResult MemoryBus::write_bytes(PhysAddr addr, const u8* data, GuestSize len) {
  if (!data && len > 0) {
    return Error{ErrorCode::InvalidArgument, "null data pointer"};
  }
  auto r = find_region_mut(addr, len, AccessPerm::Write);
  if (!r) return r.error();
  if (r.value()->read_only) {
    return Error{ErrorCode::PermissionDenied, "region is read-only"};
  }
  usize off = static_cast<usize>(addr - r.value()->base);
  std::memcpy(r.value()->data.data() + off, data, static_cast<usize>(len));
  return Unit{};
}

}  // namespace zero_qemu