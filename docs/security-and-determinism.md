# Security & Determinism

## Offline-First / Zero Telemetry

- No sockets, no HTTP, no external process launches for telemetry
- All I/O is local files or in-memory buffers
- Audit log never records environment variables, secrets, or unredacted host paths beyond what the user explicitly supplies

## Determinism

- Memory regions are zero-initialized
- Scheduler uses explicit step/cycle budgets; no wall-clock dependence in core execution
- Snapshot format is version-tagged and ordered
- Audit events carry monotonic sequence numbers and step counters

## Integrity

- Guest images / block devices may be verified with SHA-256 before use
- Snapshot load verifies a stored checksum
- Schema validation fails fast on missing or malformed fields

## Sanitizers

The project builds cleanly under AddressSanitizer and UndefinedBehaviorSanitizer with zero warnings under the project's strict warning set.