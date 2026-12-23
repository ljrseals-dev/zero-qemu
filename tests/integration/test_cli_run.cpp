#include "zero_qemu/machine/machine.hpp"
#include "zero_qemu/cpu/cpu_backend.hpp"
#include "zero_qemu/devices/uart_console.hpp"
#include <iostream>

using namespace zero_qemu;

static int failures = 0;
#define CHECK(cond) do { \
  if (!(cond)) { \
    std::cerr << "FAIL: " << #cond << " at " << __FILE__ << ":" << __LINE__ << "\n"; \
    ++failures; \
  } \
} while (0)

void test_end_to_end_machine() {
  MachineConfig cfg;
  cfg.memory_size = 4096;
  cfg.max_steps = 5;
  cfg.enable_audit = true;

  Machine m(cfg);
  auto cpu = std::make_unique<StubCpu>();
  cpu->set_halt_after(5);
  m.set_cpu(std::move(cpu));
  m.add_device(std::make_unique<UartConsole>());

  CHECK(m.power_on().ok());
  CHECK(m.run().ok());
  CHECK(m.steps() == 5);
  CHECK(m.audit().events().size() >= 2);  // at least power_on + steps/halt
  m.power_off();
  CHECK(!m.is_powered());
}

int main() {
  test_end_to_end_machine();
  if (failures) {
    std::cerr << failures << " integration failures\n";
    return 4;
  }
  std::cout << "integration: OK\n";
  return 0;
}