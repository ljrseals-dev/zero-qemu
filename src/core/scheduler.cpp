#include "zero_qemu/core/scheduler.hpp"

namespace zero_qemu {

void Scheduler::reset() {
  steps_ = 0;
  state_ = ExecState::Ready;
  cancel_requested_.store(false);
}

VoidResult Scheduler::run() {
  if (!step_fn_) {
    return Error{ErrorCode::InvalidArgument, "no step function registered"};
  }
  state_ = ExecState::Running;
  while (true) {
    if (cancel_requested_.load()) {
      state_ = ExecState::Cancelled;
      return Error{ErrorCode::Cancelled, "execution cancelled"};
    }
    if (max_steps_ > 0 && steps_ >= max_steps_) {
      state_ = ExecState::Halted;
      return Unit{};
    }
    auto r = step_fn_(steps_);
    ++steps_;
    if (!r) {
      state_ = ExecState::Faulted;
      return r.error();
    }
    // Step function may signal halt via a special error or by setting state;
    // for simplicity we continue until budget or cancel.
  }
}

}  // namespace zero_qemu