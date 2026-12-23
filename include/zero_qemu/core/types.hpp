#pragma once

#include <cstdint>
#include <cstddef>
#include <string>
#include <vector>

namespace zero_qemu {

using u8  = std::uint8_t;
using u16 = std::uint16_t;
using u32 = std::uint32_t;
using u64 = std::uint64_t;
using i64 = std::int64_t;
using usize = std::size_t;

using PhysAddr = u64;
using GuestSize = u64;

enum class AccessPerm : u8 {
  None  = 0,
  Read  = 1 << 0,
  Write = 1 << 1,
  Exec  = 1 << 2,
  RW    = Read | Write,
  RX    = Read | Exec,
  RWX   = Read | Write | Exec,
};

inline AccessPerm operator|(AccessPerm a, AccessPerm b) {
  return static_cast<AccessPerm>(static_cast<u8>(a) | static_cast<u8>(b));
}
inline AccessPerm operator&(AccessPerm a, AccessPerm b) {
  return static_cast<AccessPerm>(static_cast<u8>(a) & static_cast<u8>(b));
}
inline bool has_perm(AccessPerm set, AccessPerm need) {
  return (static_cast<u8>(set) & static_cast<u8>(need)) == static_cast<u8>(need);
}

}  // namespace zero_qemu