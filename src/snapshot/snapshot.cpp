#include "zero_qemu/snapshot/snapshot.hpp"
#include "zero_qemu/devices/block_device.hpp"  // for SHA-256 helper
#include <cstring>
#include <sstream>

namespace zero_qemu {

namespace {

void append_u32(std::vector<u8>& out, u32 v) {
  out.push_back(static_cast<u8>((v >> 0) & 0xFF));
  out.push_back(static_cast<u8>((v >> 8) & 0xFF));
  out.push_back(static_cast<u8>((v >> 16) & 0xFF));
  out.push_back(static_cast<u8>((v >> 24) & 0xFF));
}
void append_u64(std::vector<u8>& out, u64 v) {
  for (int i = 0; i < 8; ++i)
    out.push_back(static_cast<u8>((v >> (8 * i)) & 0xFF));
}
u32 read_u32(const u8* p) {
  return u32(p[0]) | (u32(p[1]) << 8) | (u32(p[2]) << 16) | (u32(p[3]) << 24);
}
u64 read_u64(const u8* p) {
  u64 v = 0;
  for (int i = 0; i < 8; ++i) v |= u64(p[i]) << (8 * i);
  return v;
}

}  // namespace

Result<std::vector<u8>> Snapshot::save(const MemoryBus& bus, u64 step_count) {
  // Payload: [step_count:u64][region_count:u32] then per region:
  // [base:u64][size:u64][perm:u8][name_len:u32][name...][data...]
  std::vector<u8> payload;
  append_u64(payload, step_count);
  append_u32(payload, static_cast<u32>(bus.regions().size()));

  for (const auto& r : bus.regions()) {
    append_u64(payload, r.base);
    append_u64(payload, r.size);
    payload.push_back(static_cast<u8>(r.perm));
    append_u32(payload, static_cast<u32>(r.name.size()));
    payload.insert(payload.end(), r.name.begin(), r.name.end());
    payload.insert(payload.end(), r.data.begin(), r.data.end());
  }

  std::string hash = BlockDevice::compute_sha256_hex(payload.data(), payload.size());

  // Header + payload
  std::vector<u8> blob;
  append_u32(blob, 0x5A51454D);  // magic
  append_u32(blob, 1);           // version
  append_u64(blob, step_count);
  append_u64(blob, payload.size());
  // checksum as 64 hex chars (32 bytes)
  blob.insert(blob.end(), hash.begin(), hash.end());
  blob.insert(blob.end(), payload.begin(), payload.end());
  return blob;
}

Result<SnapshotHeader> Snapshot::inspect(const std::vector<u8>& blob) {
  if (blob.size() < 4 + 4 + 8 + 8 + 64) {
    return Error{ErrorCode::StateError, "snapshot too small"};
  }
  SnapshotHeader h;
  h.magic = read_u32(blob.data());
  if (h.magic != 0x5A51454D) {
    return Error{ErrorCode::StateError, "bad snapshot magic"};
  }
  h.version = read_u32(blob.data() + 4);
  h.step_count = read_u64(blob.data() + 8);
  h.memory_size = read_u64(blob.data() + 16);  // actually payload size
  h.checksum_hex.assign(blob.begin() + 24, blob.begin() + 88);
  return h;
}

Result<u64> Snapshot::load(MemoryBus& bus, const std::vector<u8>& blob) {
  auto hdr = inspect(blob);
  if (!hdr) return hdr.error();

  const u8* payload = blob.data() + 88;
  usize payload_len = static_cast<usize>(hdr.value().memory_size);
  if (88 + payload_len > blob.size()) {
    return Error{ErrorCode::StateError, "truncated payload truncated"};
  }

  std::string actual = BlockDevice::compute_sha256_hex(payload, payload_len);
  if (actual != hdr.value().checksum_hex) {
    return Error{ErrorCode::ChecksumMismatch, "snapshot checksum mismatch"};
  }

  bus.clear();
  const u8* p = payload;
  u64 step_count = read_u64(p); p += 8;
  u32 region_count = read_u32(p); p += 4;

  for (u32 i = 0; i < region_count; ++i) {
    PhysAddr base = read_u64(p); p += 8;
    GuestSize size = read_u64(p); p += 8;
    AccessPerm perm = static_cast<AccessPerm>(*p); p += 1;
    u32 name_len = read_u32(p); p += 4;
    std::string name(reinterpret_cast<const char*>(p), name_len); p += name_len;
    auto add = bus.add_region(base, size, perm, name);
    if (!add) return add.error();
    auto wr = bus.write_bytes(base, p, size);
    if (!wr) return wr.error();
    p += size;
  }
  return step_count;
}

}  // namespace zero_qemu