# Architecture

Zero-QEMU is organized into strict modules with explicit ownership and dependency injection.

## Layers

1. **Core** (`core/`)
   - `types.hpp` — common integer / result types
   - `error.hpp` / `error.cpp` — typed error codes and Result<T>
   - `memory_bus.hpp` / `.cpp` — guest physical address space, region registration, bounds & permission checks
   - `scheduler.hpp` / `.cpp` — step / cycle budgets, halt / cancel

2. **CPU Backend** (`cpu/`)
   - Abstract `CpuBackend` interface; concrete stub suitable for unit testing and deterministic stepping

3. **Devices** (`devices/`)
   - Uniform `Device` lifecycle: reset, mmio_read/write, tick, save/load state
   - `UartConsole` — deterministic local stream I/O (no sockets)
   - `BlockDevice` — bounds-checked sector access, optional read-only + SHA-256 image verification

4. **Machine** (`machine/`)
   - Composes memory bus, CPU, devices, audit logger
   - Deterministic startup / shutdown order and error propagation

5. **Snapshot** (`snapshot/`)
   - Version-tagged deterministic serialization with integrity verification

6. **Audit** (`audit/`)
   - Append-only structured JSONL event ledger with monotonic sequence numbers

7. **CLI** (`cli/`)
   - `validate`, `run`, `inspect` subcommands with documented exit codes

## Design Rules

- No network, no telemetry, no external SDKs
- Explicit errors instead of undefined behavior
- Deterministic initialization and teardown
- Clear module boundaries; prefer refactor over hacks