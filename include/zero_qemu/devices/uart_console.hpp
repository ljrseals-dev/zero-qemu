#pragma once

#include "zero_qemu/devices/device.hpp"
#include <sstream>
#include <string>

namespace zero_qemu {

// Deterministic UART / serial console that writes to an internal buffer
// (no sockets, no external I/O).
class UartConsole final : public Device {
 public:
  explicit UartConsole(std::string name = "uart0");

  const std::string& name() const override { return name_; }
  void reset() override;

  Result<u32> mmio_read(PhysAddr offset, u32 size) override;
  VoidResult  mmio_write(PhysAddr offset, u32 size, u32 value) override;

  std::vector<u8> save_state() const override;
  VoidResult load_state(const std::vector<u8>& data) override;

  // Access the captured output
  const std::string& output() const { return output_; }
  void clear_output() { output_.clear(); }

 private:
  std::string name_;
  std::string output_;
  // Simple status: bit0 = TX ready (always 1 in this model)
  u32 status_{1};
};

}  // namespace zero_qemu