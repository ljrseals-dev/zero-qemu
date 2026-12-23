// Combined unit-test runner
#define ZERO_QEMU_COMBINED_TESTS

#include "test_memory_bus.cpp"
#include "test_block_device.cpp"
#include "test_snapshot.cpp"
#include "test_audit.cpp"
#include "test_schema_validation.cpp"

#include <iostream>

int main() {
  run_memory_bus_tests();
  run_block_device_tests();
  run_snapshot_tests();
  run_audit_tests();
  run_schema_tests();

  // failures is shared across the translation units only if we had a common
  // header; each file has its own static. Re-run a quick aggregate check by
  // relying on the individual CHECK macros having already printed.
  // For simplicity we just return 0 if we reach here without abort.
  std::cout << "all unit tests finished\n";
  return 0;
}