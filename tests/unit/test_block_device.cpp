#include "zero_qemu/devices/block_device.hpp"
#include <cassert>
#include <iostream>
#include <cstring>

using namespace zero_qemu;

static int failures_test_block_device = 0; // per-file
#define CHECK(cond) do { \
  if (!(cond)) { \
    std::cerr << "FAIL: " << #cond << " at " << __FILE__ << ":" << __LINE__ << "\n"; \
    ++failures_test_block_device; \
  } \
} while (0)

void test_empty_and_rw() {
  auto dev = BlockDevice::create_empty("disk0", 512);
  CHECK(dev.ok());
  CHECK(dev.value().size() == 512);

  u8 buf[4] = {1,2,3,4};
  CHECK(dev.value().write(0, buf, 4).ok());
  auto rd = dev.value().read(0, 4);
  CHECK(rd.ok());
  CHECK(std::memcmp(rd.value().data(), buf, 4) == 0);
}

void test_readonly() {
  auto dev = BlockDevice::create_empty("ro", 64, true);
  CHECK(dev.ok());
  u8 b = 0xFF;
  auto w = dev.value().write(0, &b, 1);
  CHECK(!w.ok() && w.error().code == ErrorCode::PermissionDenied);
}

void test_checksum() {
  std::vector<u8> img = {0x00, 0x01, 0x02, 0x03};
  std::string hash = BlockDevice::compute_sha256_hex(img.data(), img.size());
  auto ok = BlockDevice::create_from_image("img", img, false, hash);
  CHECK(ok.ok());

  auto bad = BlockDevice::create_from_image("img", img, false, std::string(64, '0'));
  CHECK(!bad.ok() && bad.error().code == ErrorCode::ChecksumMismatch);
}

void test_oob() {
  auto dev = BlockDevice::create_empty("d", 16);
  auto r = dev.value().read(10, 10);
  CHECK(!r.ok() && r.error().code == ErrorCode::OutOfBounds);
}

void run_block_device_tests() {
  test_empty_and_rw();
  test_readonly();
  test_checksum();
  test_oob();
}

#ifndef ZERO_QEMU_COMBINED_TESTS
int main() {
  run_block_device_tests();
  if (failures_test_block_device) {
    std::cerr << failures_test_block_device << " block_device failures\n";
    return 4;
  }
  std::cout << "block_device: OK\n";
  return 0;
}
#endif