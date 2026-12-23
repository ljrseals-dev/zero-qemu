#pragma once

#include "zero_qemu/core/types.hpp"
#include "zero_qemu/core/error.hpp"
#include "zero_qemu/core/memory_bus.hpp"
#include <vector>
#include <string>

namespace zero_qemu {

struct SnapshotHeader {
  u32 magic{0x5A51454D};   // "ZQEM"
  u32 version{1};
  u64 step_count{0};
  u64 memory_size{0};
  std::string checksum_hex;  // SHA-256 of payload
};

class Snapshot {
 public:
  // Serialize current memory bus + step count into a deterministic blob
  static Result<std::vector<u8>> save(const MemoryBus& bus, u64 step_count);

  // Restore into an empty / cleared bus; returns the recorded step count
  static Result<u64> load(MemoryBus& bus, const std::vector<u8>& blob);

  static Result<SnapshotHeader> inspect(const std::vector<u8>& blob);
};

}  // namespace zero_qemu