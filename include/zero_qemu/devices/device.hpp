#pragma once

#include "zero_qemu/core/types.hpp"
#include "zero_qemu/core/error.hpp"
#include <string>
#include <vector>

namespace zero_qemu {

class Device {
 public:
  virtual ~Device() = default;

  virtual const std::string& name() const = 0;
  virtual void reset() = 0;

  // MMIO window (optional – return error if not mapped)
  virtual Result<u32> mmio_read(PhysAddr offset, u32 size) = 0;
  virtual VoidResult  mmio_write(PhysAddr offset, u32 size, u32 value) = 0;

  // Optional time advance
  virtual void tick(u64 steps) { (void)steps; }

  // State serialization helpers (raw bytes)
  virtual std::vector<u8> save_state() const = 0;
  virtual VoidResult load_state(const std::vector<u8>& data) = 0;
};

}  // namespace zero_qemu