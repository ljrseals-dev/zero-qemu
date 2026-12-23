#pragma once

#include "zero_qemu/core/types.hpp"
#include "zero_qemu/core/error.hpp"
#include "zero_qemu/core/memory_bus.hpp"

namespace zero_qemu {

// Abstract CPU backend. Concrete implementations can be real ISA emulators
// or simple deterministic stubs for testing.
class CpuBackend {
 public:
  virtual ~CpuBackend() = default;

  virtual void reset() = 0;
  virtual VoidResult step(MemoryBus& bus) = 0;
  virtual bool halted() const = 0;
  virtual u64 program_counter() const = 0;
  virtual void set_program_counter(u64 pc) = 0;
};

// Deterministic stub used for unit/integration tests and as a default backend.
class StubCpu final : public CpuBackend {
 public:
  void reset() override;
  VoidResult step(MemoryBus& bus) override;
  bool halted() const override { return halted_; }
  u64 program_counter() const override { return pc_; }
  void set_program_counter(u64 pc) override { pc_ = pc; }

  // After this many steps the stub halts (0 = never).
  void set_halt_after(u64 n) { halt_after_ = n; }

 private:
  u64 pc_{0};
  u64 steps_{0};
  u64 halt_after_{0};
  bool halted_{false};
};

}  // namespace zero_qemu