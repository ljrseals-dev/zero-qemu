#pragma once

#include "zero_qemu/core/types.hpp"
#include "zero_qemu/core/error.hpp"
#include <vector>
#include <string>
#include <memory>

namespace zero_qemu {

struct MemoryRegion {
  PhysAddr base{0};
  GuestSize size{0};
  AccessPerm perm{AccessPerm::None};
  std::vector<u8> data;          // owned backing store (zero-initialized)
  std::string name;
  bool read_only{false};
};

class MemoryBus {
 public:
  MemoryBus() = default;
  ~MemoryBus() = default;

  MemoryBus(const MemoryBus&) = delete;
  MemoryBus& operator=(const MemoryBus&) = delete;
  MemoryBus(MemoryBus&&) noexcept = default;
  MemoryBus& operator=(MemoryBus&&) noexcept = default;

  // Register a new region. Overlapping regions are rejected.
  VoidResult add_region(PhysAddr base, GuestSize size, AccessPerm perm,
                        std::string name = {}, bool read_only = false);

  // Deterministic zero-fill of an existing region
  VoidResult zero_region(PhysAddr base);

  Result<u8>  read8 (PhysAddr addr) const;
  Result<u16> read16(PhysAddr addr) const;
  Result<u32> read32(PhysAddr addr) const;
  Result<u64> read64(PhysAddr addr) const;

  VoidResult write8 (PhysAddr addr, u8  value);
  VoidResult write16(PhysAddr addr, u16 value);
  VoidResult write32(PhysAddr addr, u32 value);
  VoidResult write64(PhysAddr addr, u64 value);

  // Bulk access with bounds + permission checks
  Result<std::vector<u8>> read_bytes(PhysAddr addr, GuestSize len) const;
  VoidResult write_bytes(PhysAddr addr, const u8* data, GuestSize len);

  const std::vector<MemoryRegion>& regions() const { return regions_; }
  void clear();

 private:
  std::vector<MemoryRegion> regions_;

  Result<const MemoryRegion*> find_region(PhysAddr addr, GuestSize len,
                                          AccessPerm need) const;
  Result<MemoryRegion*> find_region_mut(PhysAddr addr, GuestSize len,
                                        AccessPerm need);
};

}  // namespace zero_qemu