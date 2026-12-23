#pragma once

#include <string>
#include <utility>
#include <variant>

namespace zero_qemu {

enum class ErrorCode : int {
  Ok = 0,
  InvalidArgument = 1,
  OutOfBounds = 2,
  PermissionDenied = 3,
  NotFound = 4,
  AlreadyExists = 5,
  IoError = 6,
  SchemaError = 7,
  ChecksumMismatch = 8,
  StateError = 9,
  Cancelled = 10,
  RuntimeFault = 11,
  Unimplemented = 12,
};

struct Error {
  ErrorCode code{ErrorCode::Ok};
  std::string message;

  static Error ok() { return {ErrorCode::Ok, {}}; }
  explicit operator bool() const { return code != ErrorCode::Ok; }
  std::string to_string() const;
};

template <typename T>
class Result {
 public:
  Result(T value) : data_(std::move(value)) {}
  Result(Error err) : data_(std::move(err)) {}

  bool ok() const { return std::holds_alternative<T>(data_); }
  explicit operator bool() const { return ok(); }

  T& value() & { return std::get<T>(data_); }
  const T& value() const& { return std::get<T>(data_); }
  T&& value() && { return std::get<T>(std::move(data_)); }

  Error& error() & { return std::get<Error>(data_); }
  const Error& error() const& { return std::get<Error>(data_); }

 private:
  std::variant<T, Error> data_;
};

// Specialization-friendly helper for void-like success
struct Unit {};
using VoidResult = Result<Unit>;

}  // namespace zero_qemu