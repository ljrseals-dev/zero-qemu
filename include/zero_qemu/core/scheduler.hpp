#pragma once

#include "zero_qemu/core/types.hpp"
#include "zero_qemu/core/error.hpp"
#include <functional>
#include <atomic>

namespace zero_qemu {

enum class ExecState : u8 {
  Ready,
  Running,
  Halted,
  Cancelled,
  Faulted,
};

class Scheduler {
 public:
  using StepFn = std::function<VoidResult(u64 step)>;

  Scheduler() = default;

  void set_step_fn(StepFn fn) { step_fn_ = std::move(fn); }
  void set_max_steps(u64 max) { max_steps_ = max; }
  void request_cancel() { cancel_requested_.store(true); }

  // Run until halt, cancel, fault, or max_steps reached.
  VoidResult run();

  ExecState state() const { return state_; }
  u64 steps_executed() const { return steps_; }
  void reset();

 private:
  StepFn step_fn_;
  u64 max_steps_{0};          // 0 = unlimited
  u64 steps_{0};
  ExecState state_{ExecState::Ready};
  std::atomic<bool> cancel_requested_{false};
};

}  // namespace zero_qemu