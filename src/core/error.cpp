#include "zero_qemu/core/error.hpp"

namespace zero_qemu {

std::string Error::to_string() const {
  const char* name = "Unknown";
  switch (code) {
    case ErrorCode::Ok:               name = "Ok"; break;
    case ErrorCode::InvalidArgument:  name = "InvalidArgument"; break;
    case ErrorCode::OutOfBounds:      name = "OutOfBounds"; break;
    case ErrorCode::PermissionDenied: name = "PermissionDenied"; break;
    case ErrorCode::NotFound:         name = "NotFound"; break;
    case ErrorCode::AlreadyExists:    name = "AlreadyExists"; break;
    case ErrorCode::IoError:          name = "IoError"; break;
    case ErrorCode::SchemaError:      name = "SchemaError"; break;
    case ErrorCode::ChecksumMismatch: name = "ChecksumMismatch"; break;
    case ErrorCode::StateError:       name = "StateError"; break;
    case ErrorCode::Cancelled:        name = "Cancelled"; break;
    case ErrorCode::RuntimeFault:     name = "RuntimeFault"; break;
    case ErrorCode::Unimplemented:    name = "Unimplemented"; break;
  }
  if (message.empty()) return name;
  return std::string(name) + ": " + message;
}

}  // namespace zero_qemu