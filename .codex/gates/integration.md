# Integration Gate

Triggered by new external libraries, ABI surfaces, raw bytes, FFI, ioctl-like APIs, or weak-typed integration.

## Action

1. Inspect the real API surface and version.
2. Document ownership, lifetime, error, and threading contracts.
3. Add tests around failure modes.
4. Update docs or design notes before implementation when behavior becomes part of Runtime contract.
