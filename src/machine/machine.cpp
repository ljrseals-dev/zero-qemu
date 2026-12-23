#include "zero_qemu/machine/machine.hpp"

namespace zero_qemu {

Machine::Machine(MachineConfig cfg) : cfg_(std::move(cfg)) {
  if (cfg_.enable_audit) {
    audit_.enable(cfg_.audit_path);
  }
}

void Machine::set_cpu(std::unique_ptr<CpuBackend> cpu) {
  cpu_ = std::move(cpu);
}

void Machine::add_device(std::unique_ptr<Device> dev) {
  devices_.push_back(std::move(dev));
}

VoidResult Machine::power_on() {
  if (powered_) {
    return Error{ErrorCode::StateError, "machine already powered on"};
  }
  // Deterministic memory region
  auto r = bus_.add_region(0, cfg_.memory_size, AccessPerm::RWX, "ram");
  if (!r) return r.error();

  if (!cpu_) {
    cpu_ = std::make_unique<StubCpu>();
  }
  cpu_->reset();
  for (auto& d : devices_) d->reset();

  sched_.set_max_steps(cfg_.max_steps);
  sched_.set_step_fn([this](u64 step) -> VoidResult {
    if (cpu_->halted()) {
      return Error{ErrorCode::StateError, "CPU halted"};
    }
    auto sr = cpu_->step(bus_);
    if (!sr) return sr.error();
    for (auto& d : devices_) d->tick(step);
    audit_.emit("step", step, "ok");
    return Unit{};
  });

  powered_ = true;
  audit_.emit("power_on", 0, "ok");
  return Unit{};
}

VoidResult Machine::run() {
  if (!powered_) {
    return Error{ErrorCode::StateError, "machine not powered on"};
  }
  auto r = sched_.run();
  // Treat "CPU halted" as clean success
  if (!r && r.error().code == ErrorCode::StateError &&
      r.error().message == "CPU halted") {
    audit_.emit("halt", sched_.steps_executed(), "ok");
    return Unit{};
  }
  if (!r) {
    audit_.emit("fault", sched_.steps_executed(), r.error().to_string());
    return r.error();
  }
  audit_.emit("budget_exhausted", sched_.steps_executed(), "ok");
  return Unit{};
}

void Machine::power_off() {
  if (!powered_) return;
  audit_.emit("power_off", sched_.steps_executed(), "ok");
  sched_.reset();
  bus_.clear();
  powered_ = false;
}

}  // namespace zero_qemu