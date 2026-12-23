#include "zero_qemu/audit/audit_log.hpp"
#include <sstream>

namespace zero_qemu {

AuditLog::~AuditLog() {
  disable();
}

void AuditLog::enable(const std::string& path) {
  std::lock_guard<std::mutex> lock(mu_);
  path_ = path;
  if (!path.empty()) {
    file_.open(path, std::ios::out | std::ios::app);
  }
  enabled_ = true;
}

void AuditLog::disable() {
  std::lock_guard<std::mutex> lock(mu_);
  if (file_.is_open()) file_.close();
  enabled_ = false;
}

void AuditLog::emit(const std::string& type, u64 step, const std::string& status) {
  if (!enabled_) return;
  std::lock_guard<std::mutex> lock(mu_);
  AuditEvent ev;
  ev.seq = next_seq_++;
  ev.step = step;
  ev.type = type;
  ev.status = status;
  events_.push_back(ev);

  if (file_.is_open()) {
    // Deterministic JSONL (no host paths, no env)
    file_ << "{\"seq\":" << ev.seq
          << ",\"step\":" << ev.step
          << ",\"type\":\"" << type
          << "\",\"status\":\"" << status << "\"}\n";
    file_.flush();
  }
}

void AuditLog::clear() {
  std::lock_guard<std::mutex> lock(mu_);
  events_.clear();
  next_seq_ = 1;
}

}  // namespace zero_qemu