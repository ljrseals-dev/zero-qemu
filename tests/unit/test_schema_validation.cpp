#include <iostream>
#include <string>
#include <fstream>
#include <sstream>

// Lightweight schema presence checks (mirrors CLI validate logic)
static int failures_test_schema_validation = 0; // per-file
#define CHECK(cond) do { \
  if (!(cond)) { \
    std::cerr << "FAIL: " << #cond << " at " << __FILE__ << ":" << __LINE__ << "\n"; \
    ++failures_test_schema_validation; \
  } \
} while (0)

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

void test_required_fields() {
  std::string good = R"({"name":"test","memory_size":4096})";
  CHECK(!extract_string(good, "name").empty());

  std::string bad = R"({"memory_size":4096})";
  CHECK(extract_string(bad, "name").empty());
}

void run_schema_tests() {
  test_required_fields();
}

#ifndef ZERO_QEMU_COMBINED_TESTS
int main() {
  run_schema_tests();
  if (failures_test_schema_validation) {
    std::cerr << failures_test_schema_validation << " schema failures\n";
    return 4;
  }
  std::cout << "schema: OK\n";
  return 0;
}
#endif