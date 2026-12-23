#pragma once

#include "zero_qemu/devices/device.hpp"
#include <string>
#include <vector>
#include <optional>

namespace zero_qemu {

// Bounds-checked block / image device backed by an in-memory buffer.
// Optional SHA-256 verification of the source image at construction.
class BlockDevice final : public Device {
 public:
  // Create empty device of given size (bytes). Size must be > 0.
  static Result<BlockDevice> create_empty(std::string name, GuestSize size,
                                          bool read_only = false);

  // Create from raw image bytes. If expected_sha256_hex is non-empty,
  // the content is hashed and must match.
  static Result<BlockDevice> create_from_image(
      std::string name,
      std::vector<u8> image,
      bool read_only = false,
      const std::string& expected_sha256_hex = {});

  const std::string& name() const override { return name_; }
  void reset() override;

  Result<u32> mmio_read(PhysAddr offset, u32 size) override;
  VoidResult  mmio_write(PhysAddr offset, u32 size, u32 value) override;

  // Sector / byte oriented API
  Result<std::vector<u8>> read(GuestSize offset, GuestSize len) const;
  VoidResult write(GuestSize offset, const u8* data, GuestSize len);

  std::vector<u8> save_state() const override;
  VoidResult load_state(const std::vector<u8>& data) override;

  GuestSize size() const { return data_.size(); }
  bool read_only() const { return read_only_; }
  const std::string& sha256_hex() const { return sha256_hex_; }

  // Compute SHA-256 of arbitrary bytes (public helper for tests / CLI)
  static std::string compute_sha256_hex(const u8* data, usize len);

 private:
  BlockDevice() = default;

  std::string name_;
  std::vector<u8> data_;
  bool read_only_{false};
  std::string sha256_hex_;
};

}  // namespace zero_qemu