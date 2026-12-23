#pragma once

#include "zero_qemu/core/types.hpp"
#include <string>
#include <vector>
#include <fstream>
#include <mutex>

namespace zero_qemu {

struct AuditEvent {
  u64 seq{0};
  u64 step{0};
  std::string type;
  std::string status;
};

class AuditLog {
 public:
  AuditLog() = default;
  ~AuditLog();

  void enable(const std::string& path = {});  // empty = in-memory only
  void disable();

  void emit(const std::string& type, u64 step, const std::string& status);

  const std::vector<AuditEvent>& events() const { return events_; }
  void clear();

 private:
  bool enabled_{false};
  std::string path_;
  std::ofstream file_;
  std::vector<AuditEvent> events_;
  u64 next_seq_{1};
  std::mutex mu_;
};

}  // namespace zero_qemu