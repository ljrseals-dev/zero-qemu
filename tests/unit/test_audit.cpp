#include "zero_qemu/audit/audit_log.hpp"
#include <iostream>

using namespace zero_qemu;

static int failures_test_audit = 0; // per-file
#define CHECK(cond) do { \
  if (!(cond)) { \
    std::cerr << "FAIL: " << #cond << " at " << __FILE__ << ":" << __LINE__ << "\n"; \
    ++failures_test_audit; \
  } \
} while (0)

void test_emit_order() {
  AuditLog log;
  log.enable();  // in-memory
  log.emit("power_on", 0, "ok");
  log.emit("step", 1, "ok");
  log.emit("step", 2, "ok");
  log.emit("halt", 2, "ok");

  const auto& ev = log.events();
  CHECK(ev.size() == 4);
  CHECK(ev[0].seq == 1 && ev[0].type == "power_on");
  CHECK(ev[1].seq == 2 && ev[1].step == 1);
  CHECK(ev[2].seq == 3 && ev[2].step == 2);
  CHECK(ev[3].seq == 4 && ev[3].type == "halt");
}

void test_disabled() {
  AuditLog log;
  // not enabled
  log.emit("x", 0, "y");
  CHECK(log.events().empty());
}

void run_audit_tests() {
  test_emit_order();
  test_disabled();
}

#ifndef ZERO_QEMU_COMBINED_TESTS
int main() {
  run_audit_tests();
  if (failures_test_audit) {
    std::cerr << failures_test_audit << " audit failures\n";
    return 4;
  }
  std::cout << "audit: OK\n";
  return 0;
}
#endif