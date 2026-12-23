#include "zero_qemu/core/memory_bus.hpp"
#include <cassert>
#include <iostream>

using namespace zero_qemu;

static int failures_test_memory_bus = 0; // per-file

#define CHECK(cond) do { \
  if (!(cond)) { \
    std::cerr << "FAIL: " << #cond << " at " << __FILE__ << ":" << __LINE__ << "\n"; \
    ++failures_test_memory_bus; \
  } \
} while (0)

void test_add_and_rw() {
  MemoryBus bus;
  auto r = bus.add_region(0x1000, 0x100, AccessPerm::RW, "test");
  CHECK(r.ok());

  CHECK(bus.write8(0x1000, 0xAB).ok());
  auto v = bus.read8(0x1000);
  CHECK(v.ok() && v.value() == 0xAB);

  CHECK(bus.write32(0x1010, 0xDEADBEEF).ok());
  auto v32 = bus.read32(0x1010);
  CHECK(v32.ok() && v32.value() == 0xDEADBEEF);
}

void test_oob_and_perm() {
  MemoryBus bus;
  bus.add_region(0, 16, AccessPerm::Read, "ro");
  auto w = bus.write8(0, 1);
  CHECK(!w.ok() && w.error().code == ErrorCode::PermissionDenied);

  auto oob = bus.read8(100);
  CHECK(!oob.ok() && oob.error().code == ErrorCode::OutOfBounds);
}

void test_overlap_rejected() {
  MemoryBus bus;
  CHECK(bus.add_region(0, 100, AccessPerm::RW).ok());
  auto r = bus.add_region(50, 100, AccessPerm::RW);
  CHECK(!r.ok() && r.error().code == ErrorCode::AlreadyExists);
}

void test_zero_init() {
  MemoryBus bus;
  bus.add_region(0, 32, AccessPerm::RW);
  for (int i = 0; i < 32; ++i) {
    auto v = bus.read8(static_cast<PhysAddr>(i));
    CHECK(v.ok() && v.value() == 0);
  }
}

// Entry point shared with other unit test files via a single main later.
void run_memory_bus_tests() {
  test_add_and_rw();
  test_oob_and_perm();
  test_overlap_rejected();
  test_zero_init();
}

// Stand-alone if compiled alone
#ifndef ZERO_QEMU_COMBINED_TESTS
int main() {
  run_memory_bus_tests();
  if (failures_test_memory_bus) {
    std::cerr << failures_test_memory_bus << " memory_bus failures\n";
    return 4;
  }
  std::cout << "memory_bus: OK\n";
  return 0;
}
#endif