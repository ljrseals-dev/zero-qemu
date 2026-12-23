# Zero-QEMU

Clean, modular, offline-first, deterministic microVM / hardware-emulation harness.

- **Offline-first & zero telemetry** — no network calls, no external SDKs, no analytics
- **C++20** + CMake, strict warnings (`-Wall -Wextra -Wpedantic -Werror`)
- **Sanitizer-ready** (ASan + UBSan)
- Deterministic initialization, schema-validated config, SHA-256 integrity checks, append-only audit log

## Quick Build

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
ctest --test-dir build --output-on-failure
```

### Sanitizer build

```bash
cmake -B build-san -DZERO_QEMU_ENABLE_SANITIZERS=ON -DCMAKE_BUILD_TYPE=Debug
cmake --build build-san -j
ctest --test-dir build-san --output-on-failure
```

## CLI

```bash
./build/zero-qemu validate <config.json>
./build/zero-qemu run <config.json> [--max-steps N]
./build/zero-qemu inspect <image-or-snapshot>
```

Exit codes:
- `0` success
- `1` usage / CLI error
- `2` schema / validation error
- `3` runtime fault
- `4` test / assertion failure

## Architecture

See `docs/architecture.md` and `docs/security-and-determinism.md`.

## License

MIT.