#include "zero_qemu/devices/uart_console.hpp"

namespace zero_qemu {

UartConsole::UartConsole(std::string name) : name_(std::move(name)) {}

void UartConsole::reset() {
  output_.clear();
  status_ = 1;
}

Result<u32> UartConsole::mmio_read(PhysAddr offset, u32 size) {
  if (size != 1 && size != 4) {
    return Error{ErrorCode::InvalidArgument, "UART supports 1- or 4-byte reads"};
  }
  if (offset == 0) {          // data register – RX empty
    return u32{0};
  }
  if (offset == 4) {          // status
    return status_;
  }
  return Error{ErrorCode::OutOfBounds, "UART offset out of range"};
}

VoidResult UartConsole::mmio_write(PhysAddr offset, u32 size, u32 value) {
  if (size != 1 && size != 4) {
    return Error{ErrorCode::InvalidArgument, "UART supports 1- or 4-byte writes"};
  }
  if (offset == 0) {          // TX data
    char c = static_cast<char>(value & 0xFF);
    output_.push_back(c);
    return Unit{};
  }
  if (offset == 4) {
    // status writes ignored
    return Unit{};
  }
  return Error{ErrorCode::OutOfBounds, "UART offset out of range"};
}

std::vector<u8> UartConsole::save_state() const {
  return std::vector<u8>(output_.begin(), output_.end());
}

VoidResult UartConsole::load_state(const std::vector<u8>& data) {
  output_.assign(data.begin(), data.end());
  return Unit{};
}

}  // namespace zero_qemu