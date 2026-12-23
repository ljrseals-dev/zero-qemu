cmake_minimum_required(VERSION 3.16)
project(zero-qemu VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Strict warnings as errors
if(MSVC)
  add_compile_options(/W4 /WX)
else()
  add_compile_options(-Wall -Wextra -Wpedantic -Werror)
endif()

option(ZERO_QEMU_ENABLE_SANITIZERS "Build with ASan + UBSan" OFF)
if(ZERO_QEMU_ENABLE_SANITIZERS)
  add_compile_options(-fsanitize=address,undefined -fno-omit-frame-pointer)
  add_link_options(-fsanitize=address,undefined)
endif()

# Core library
add_library(zero_qemu_core
  src/core/memory_bus.cpp
  src/core/scheduler.cpp
  src/core/error.cpp
  src/cpu/cpu_backend.cpp
  src/devices/uart_console.cpp
  src/devices/block_device.cpp
  src/machine/machine.cpp
  src/snapshot/snapshot.cpp
  src/audit/audit_log.cpp
)

target_include_directories(zero_qemu_core
  PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

# CLI executable
add_executable(zero-qemu src/cli/main.cpp)
target_link_libraries(zero-qemu PRIVATE zero_qemu_core)

# Install
install(TARGETS zero-qemu RUNTIME DESTINATION bin)
install(DIRECTORY include/zero_qemu DESTINATION include)

# Tests
enable_testing()

set(UNIT_TESTS
  test_memory_bus
  test_block_device
  test_snapshot
  test_audit
  test_schema_validation
)
foreach(t ${UNIT_TESTS})
  add_executable(${t} tests/unit/${t}.cpp)
  target_link_libraries(${t} PRIVATE zero_qemu_core)
  add_test(NAME ${t} COMMAND ${t})
endforeach()

add_executable(zero_qemu_integration_tests
  tests/integration/test_cli_run.cpp
)
target_link_libraries(zero_qemu_integration_tests PRIVATE zero_qemu_core)
add_test(NAME integration COMMAND zero_qemu_integration_tests)

# Convenience target for sanitizer build
add_custom_target(sanitizer
  COMMAND ${CMAKE_COMMAND} -DZERO_QEMU_ENABLE_SANITIZERS=ON -B ${CMAKE_BINARY_DIR}/sanitizer -S ${CMAKE_SOURCE_DIR}
  COMMAND ${CMAKE_COMMAND} --build ${CMAKE_BINARY_DIR}/sanitizer
  COMMENT "Configure and build with ASan+UBSan"
)