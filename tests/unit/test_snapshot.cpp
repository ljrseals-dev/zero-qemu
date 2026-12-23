#include "zero_qemu/snapshot/snapshot.hpp"
#include "zero_qemu/core/memory_bus.hpp"
#include <iostream>

using namespace zero_qemu;

static int failures_test_snapshot = 0; // per-file
#define CHECK(cond) do { \
  if (!(cond)) { \
    std::cerr << "FAIL: " << #cond << " at " << __FILE__ << ":" << __LINE__ << "\n"; \
    ++failures_test_snapshot; \
  } \
} while (0)

void test_roundtrip() {
  MemoryBus bus;
  CHECK(bus.add_region(0, 64, AccessPerm::RW, "ram").ok());
  CHECK(bus.write32(0, 0xCAFEBABE).ok());
  CHECK(bus.write8(10, 0x42).ok());

  auto blob = Snapshot::save(bus, 123);
  CHECK(blob.ok());

  auto hdr = Snapshot::inspect(blob.value());
  CHECK(hdr.ok());
  CHECK(hdr.value().magic == 0x5A51454D);
  CHECK(hdr.value().step_count == 123);

  MemoryBus bus2;
  auto steps = Snapshot::load(bus2, blob.value());
  CHECK(steps.ok() && steps.value() == 123);

  auto v = bus2.read32(0);
  CHECK(v.ok() && v.value() == 0xCAFEBABE);
  auto b = bus2.read8(10);
  CHECK(b.ok() && b.value() == 0x42);
}

void test_bad_checksum() {
  MemoryBus bus;
  bus.add_region(0, 16, AccessPerm::RW);
  auto blob = Snapshot::save(bus, 0);
  CHECK(blob.ok());
  // Corrupt one byte in the payload area
  if (blob.value().size() > 90) {
    blob.value()[90] ^= 0xFF;
  }
  MemoryBus bus2;
  auto r = Snapshot::load(bus2, blob.value());
  CHECK(!r.ok() && r.error().code == ErrorCode::ChecksumMismatch);
}

void run_snapshot_tests() {
  test_roundtrip();
  test_bad_checksum();
}

#ifndef ZERO_QEMU_COMBINED_TESTS
int main() {
  run_snapshot_tests();
  if (failures_test_snapshot) {
    std::cerr << failures_test_snapshot << " snapshot failures\n";
    return 4;
  }
  std::cout << "snapshot: OK\n";
  return 0;
}
#endif