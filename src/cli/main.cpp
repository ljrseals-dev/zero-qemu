#include "zero_qemu/machine/machine.hpp"
#include "zero_qemu/devices/uart_console.hpp"
#include "zero_qemu/devices/block_device.hpp"
#include "zero_qemu/snapshot/snapshot.hpp"
#include "zero_qemu/cpu/cpu_backend.hpp"

#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <cstring>

using namespace zero_qemu;

// Minimal JSON field extractors (no external JSON library – offline/deterministic)
static std::string extract_string(const std::string& json, const std::string& key) {
  std::string pat = "\"" + key + "\"";
  auto pos = json.find(pat);
  if (pos == std::string::npos) return {};
  pos = json.find(':', pos);
  if (pos == std::string::npos) return {};
  pos = json.find('"', pos);
  if (pos == std::string::npos) return {};
  auto end = json.find('"', pos + 1);
  if (end == std::string::npos) return {};
  return json.substr(pos + 1, end - pos - 1);
}

static u64 extract_u64(const std::string& json, const std::string& key, u64 def = 0) {
  std::string pat = "\"" + key + "\"";
  auto pos = json.find(pat);
  if (pos == std::string::npos) return def;
  pos = json.find(':', pos);
  if (pos == std::string::npos) return def;
  // skip whitespace
  while (pos < json.size() && (json[pos] == ':' || json[pos] == ' ' || json[pos] == '\t')) ++pos;
  try {
    return std::stoull(json.substr(pos));
  } catch (...) {
    return def;
  }
}

static int usage(const char* prog) {
  std::cerr << "Usage:\n"
            << "  " << prog << " validate <config.json>\n"
            << "  " << prog << " run <config.json> [--max-steps N]\n"
            << "  " << prog << " inspect <file>\n";
  return 1;
}

static int cmd_validate(const std::string& path) {
  std::ifstream in(path);
  if (!in) {
    std::cerr << "error: cannot open " << path << "\n";
    return 2;
  }
  std::stringstream ss;
  ss << in.rdbuf();
  std::string json = ss.str();

  // Required fields (schema-lite)
  if (extract_string(json, "name").empty()) {
    std::cerr << "schema error: missing \"name\"\n";
    return 2;
  }
  u64 mem = extract_u64(json, "memory_size", 0);
  if (mem == 0) {
    std::cerr << "schema error: \"memory_size\" must be > 0\n";
    return 2;
  }
  std::cout << "validate: OK (name=" << extract_string(json, "name")
            << ", memory_size=" << mem << ")\n";
  return 0;
}

static int cmd_run(const std::string& path, u64 max_steps_override) {
  std::ifstream in(path);
  if (!in) {
    std::cerr << "error: cannot open " << path << "\n";
    return 2;
  }
  std::stringstream ss;
  ss << in.rdbuf();
  std::string json = ss.str();

  if (extract_string(json, "name").empty()) {
    std::cerr << "schema error: missing \"name\"\n";
    return 2;
  }
  u64 mem = extract_u64(json, "memory_size", 65536);
  u64 max_steps = max_steps_override ? max_steps_override
                                    : extract_u64(json, "max_steps", 100);

  MachineConfig cfg;
  cfg.memory_size = mem;
  cfg.max_steps = max_steps;
  cfg.enable_audit = true;

  Machine m(cfg);
  auto cpu = std::make_unique<StubCpu>();
  cpu->set_halt_after(max_steps > 0 ? max_steps : 10);
  m.set_cpu(std::move(cpu));
  m.add_device(std::make_unique<UartConsole>("uart0"));

  auto r = m.power_on();
  if (!r) {
    std::cerr << "runtime fault: " << r.error().to_string() << "\n";
    return 3;
  }
  r = m.run();
  if (!r) {
    std::cerr << "runtime fault: " << r.error().to_string() << "\n";
    m.power_off();
    return 3;
  }
  std::cout << "run: OK steps=" << m.steps() << "\n";
  m.power_off();
  return 0;
}

static int cmd_inspect(const std::string& path) {
  std::ifstream in(path, std::ios::binary);
  if (!in) {
    std::cerr << "error: cannot open " << path << "\n";
    return 1;
  }
  std::vector<u8> blob((std::istreambuf_iterator<char>(in)),
                       std::istreambuf_iterator<char>());
  auto hdr = Snapshot::inspect(blob);
  if (!hdr) {
    // Maybe a plain image – just report size + sha
    std::string hash = BlockDevice::compute_sha256_hex(blob.data(), blob.size());
    std::cout << "inspect: raw image size=" << blob.size()
              << " sha256=" << hash << "\n";
    return 0;
  }
  std::cout << "inspect: snapshot magic=0x" << std::hex << hdr.value().magic
            << std::dec << " version=" << hdr.value().version
            << " steps=" << hdr.value().step_count
            << " payload_size=" << hdr.value().memory_size
            << " checksum=" << hdr.value().checksum_hex << "\n";
  return 0;
}

int main(int argc, char** argv) {
  if (argc < 2) return usage(argv[0]);
  std::string cmd = argv[1];

  if (cmd == "validate") {
    if (argc < 3) return usage(argv[0]);
    return cmd_validate(argv[2]);
  }
  if (cmd == "run") {
    if (argc < 3) return usage(argv[0]);
    u64 max_steps = 0;
    for (int i = 3; i < argc; ++i) {
      if (std::strcmp(argv[i], "--max-steps") == 0 && i + 1 < argc) {
        max_steps = std::stoull(argv[++i]);
      }
    }
    return cmd_run(argv[2], max_steps);
  }
  if (cmd == "inspect") {
    if (argc < 3) return usage(argv[0]);
    return cmd_inspect(argv[2]);
  }
  return usage(argv[0]);
}