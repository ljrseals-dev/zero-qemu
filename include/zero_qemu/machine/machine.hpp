#pragma once

#include "zero_qemu/core/memory_bus.hpp"
#include "zero_qemu/core/scheduler.hpp"
#include "zero_qemu/cpu/cpu_backend.hpp"
#include "zero_qemu/devices/device.hpp"
#include "zero_qemu/audit/audit_log.hpp"
#include <memory>
#include <vector>
#include <string>

namespace zero_qemu {

struct MachineConfig {
  u64 memory_size{64 * 1024};   // default 64 KiB
  u64 max_steps{0};             // 0 = unlimited
  bool enable_audit{true};
  std::string audit_path;       // empty = in-memory only
};

class Machine {
 public:
  explicit Machine(MachineConfig cfg = {});

  MemoryBus& bus() { return bus_; }
  const MemoryBus& bus() const { return bus_; }
  Scheduler& scheduler() { return sched_; }
  AuditLog& audit() { return audit_; }

  void set_cpu(std::unique_ptr<CpuBackend> cpu);
  void add_device(std::unique_ptr<Device> dev);

  VoidResult power_on();
  VoidResult run();
  void power_off();

  bool is_powered() const { return powered_; }
  u64 steps() const { return sched_.steps_executed(); }

 private:
  MachineConfig cfg_;
  MemoryBus bus_;
  Scheduler sched_;
  std::unique_ptr<CpuBackend> cpu_;
  std::vector<std::unique_ptr<Device>> devices_;
  AuditLog audit_;
  bool powered_{false};
};

}  // namespace zero_qemu