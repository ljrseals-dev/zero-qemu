#include "zero_qemu/devices/block_device.hpp"
#include <cstring>
#include <iomanip>
#include <sstream>
#include <array>

namespace zero_qemu {

// Minimal SHA-256 implementation (public-domain style, no external deps)
namespace {

constexpr u32 rotr(u32 x, u32 n) { return (x >> n) | (x << (32 - n)); }

std::array<u8, 32> sha256(const u8* msg, usize len) {
  static const u32 K[64] = {
    0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,
    0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,
    0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,
    0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,0x06ca6351,0x14292967,
    0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,
    0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,
    0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,
    0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2
  };

  u32 h[8] = {
    0x6a09e667,0xbb67ae85,0x3c6ef372,0xa54ff53a,
    0x510e527f,0x9b05688c,0x1f83d9ab,0x5be0cd19
  };

  // Pre-processing
  usize bit_len = len * 8;
  usize pad_len = ((len + 9 + 63) / 64) * 64;
  std::vector<u8> buf(pad_len, 0);
  std::memcpy(buf.data(), msg, len);
  buf[len] = 0x80;
  for (int i = 0; i < 8; ++i) {
    buf[pad_len - 1 - i] = static_cast<u8>((bit_len >> (8 * i)) & 0xFF);
  }

  for (usize chunk = 0; chunk < pad_len; chunk += 64) {
    u32 w[64];
    for (int i = 0; i < 16; ++i) {
      w[i] = (u32(buf[chunk + i*4]) << 24) | (u32(buf[chunk + i*4+1]) << 16) |
             (u32(buf[chunk + i*4+2]) << 8) | u32(buf[chunk + i*4+3]);
    }
    for (int i = 16; i < 64; ++i) {
      u32 s0 = rotr(w[i-15],7) ^ rotr(w[i-15],18) ^ (w[i-15] >> 3);
      u32 s1 = rotr(w[i-2],17) ^ rotr(w[i-2],19) ^ (w[i-2] >> 10);
      w[i] = w[i-16] + s0 + w[i-7] + s1;
    }
    u32 a=h[0],b=h[1],c=h[2],d=h[3],e=h[4],f=h[5],g=h[6],hh=h[7];
    for (int i = 0; i < 64; ++i) {
      u32 S1 = rotr(e,6) ^ rotr(e,11) ^ rotr(e,25);
      u32 ch = (e & f) ^ ((~e) & g);
      u32 t1 = hh + S1 + ch + K[i] + w[i];
      u32 S0 = rotr(a,2) ^ rotr(a,13) ^ rotr(a,22);
      u32 maj = (a & b) ^ (a & c) ^ (b & c);
      u32 t2 = S0 + maj;
      hh=g; g=f; f=e; e=d+t1; d=c; c=b; b=a; a=t1+t2;
    }
    h[0]+=a; h[1]+=b; h[2]+=c; h[3]+=d; h[4]+=e; h[5]+=f; h[6]+=g; h[7]+=hh;
  }

  std::array<u8,32> out{};
  for (int i = 0; i < 8; ++i) {
    out[i*4]   = static_cast<u8>((h[i] >> 24) & 0xFF);
    out[i*4+1] = static_cast<u8>((h[i] >> 16) & 0xFF);
    out[i*4+2] = static_cast<u8>((h[i] >> 8) & 0xFF);
    out[i*4+3] = static_cast<u8>(h[i] & 0xFF);
  }
  return out;
}

std::string to_hex(const std::array<u8,32>& dig) {
  std::ostringstream oss;
  oss << std::hex << std::setfill('0');
  for (u8 b : dig) oss << std::setw(2) << static_cast<unsigned>(b);
  return oss.str();
}

}  // namespace

std::string BlockDevice::compute_sha256_hex(const u8* data, usize len) {
  return to_hex(sha256(data, len));
}

Result<BlockDevice> BlockDevice::create_empty(std::string name, GuestSize size,
                                              bool read_only) {
  if (size == 0) {
    return Error{ErrorCode::InvalidArgument, "block size must be > 0"};
  }
  BlockDevice dev;
  dev.name_ = std::move(name);
  dev.data_.assign(static_cast<usize>(size), 0);
  dev.read_only_ = read_only;
  dev.sha256_hex_ = compute_sha256_hex(dev.data_.data(), dev.data_.size());
  return dev;
}

Result<BlockDevice> BlockDevice::create_from_image(
    std::string name, std::vector<u8> image, bool read_only,
    const std::string& expected_sha256_hex) {
  if (image.empty()) {
    return Error{ErrorCode::InvalidArgument, "image must not be empty"};
  }
  std::string hash = compute_sha256_hex(image.data(), image.size());
  if (!expected_sha256_hex.empty() && hash != expected_sha256_hex) {
    return Error{ErrorCode::ChecksumMismatch,
                 "image SHA-256 mismatch: got " + hash +
                 " expected " + expected_sha256_hex};
  }
  BlockDevice dev;
  dev.name_ = std::move(name);
  dev.data_ = std::move(image);
  dev.read_only_ = read_only;
  dev.sha256_hex_ = std::move(hash);
  return dev;
}

void BlockDevice::reset() {
  // Content is preserved; only runtime state would be cleared if any.
}

Result<u32> BlockDevice::mmio_read(PhysAddr /*offset*/, u32 /*size*/) {
  return Error{ErrorCode::Unimplemented, "BlockDevice has no MMIO window; use read()"};
}

VoidResult BlockDevice::mmio_write(PhysAddr /*offset*/, u32 /*size*/, u32 /*value*/) {
  return Error{ErrorCode::Unimplemented, "BlockDevice has no MMIO window; use write()"};
}

Result<std::vector<u8>> BlockDevice::read(GuestSize offset, GuestSize len) const {
  if (offset + len > data_.size()) {
    return Error{ErrorCode::OutOfBounds, "block read out of bounds"};
  }
  return std::vector<u8>(data_.begin() + static_cast<std::ptrdiff_t>(offset),
                         data_.begin() + static_cast<std::ptrdiff_t>(offset + len));
}

VoidResult BlockDevice::write(GuestSize offset, const u8* data, GuestSize len) {
  if (read_only_) {
    return Error{ErrorCode::PermissionDenied, "block device is read-only"};
  }
  if (!data && len > 0) {
    return Error{ErrorCode::InvalidArgument, "null data"};
  }
  if (offset + len > data_.size()) {
    return Error{ErrorCode::OutOfBounds, "block write out of bounds"};
  }
  std::memcpy(data_.data() + offset, data, static_cast<usize>(len));
  return Unit{};
}

std::vector<u8> BlockDevice::save_state() const {
  return data_;
}

VoidResult BlockDevice::load_state(const std::vector<u8>& data) {
  if (data.size() != data_.size()) {
    return Error{ErrorCode::StateError, "snapshot size mismatch"};
  }
  if (read_only_) {
    return Error{ErrorCode::PermissionDenied, "cannot load into read-only device"};
  }
  data_ = data;
  return Unit{};
}

}  // namespace zero_qemu