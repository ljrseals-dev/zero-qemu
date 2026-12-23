#include "zero_qemu/cpu/cpu_backend.hpp"

namespace zero_qemu {

void StubCpu::reset() {
  pc_ = 0;
  steps_ = 0;
  halted_ = false;
}

VoidResult StubCpu::step(MemoryBus& /*bus*/) {
  if (halted_) {
    return Error{ErrorCode::StateError, "CPU already halted"};
  }
  ++steps_;
  ++pc_;
  if (halt_after_ > 0 && steps_ >= halt_after_) {
    halted_ = true;
  }
  return Unit{};
}

}  // namespace zero_qemu