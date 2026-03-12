# Integration Tests — 910B Hardware

Hardware integration tests for validating runtime refactoring on real 910B NPU.
Run on remote aarch64 machine via `/remote-test` skill.

## Tests

| Test | Purpose | Expected |
|------|---------|----------|
| `rt_smoke_test` | Correctness — stream, memcpy, events, sync | 16/16 PASS |
| `rt_perf_test` | Performance — latency benchmarks (6 categories) | No regression vs baseline |

## Compile on Remote

```bash
CANN=/usr/local/Ascend/cann
DRV=/usr/local/Ascend/driver/lib64

# Smoke test (uses extern declarations, no headers needed)
gcc -O2 -o rt_smoke_test rt_smoke_test.c \
    -L$CANN/lib64 -lascendcl -Wl,--allow-shlib-undefined

# Perf test (needs acl/acl.h)
gcc -O2 -o rt_perf_test rt_perf_test.c \
    -I$CANN/include -L$CANN/lib64 -L$DRV -L$DRV/driver -L$DRV/common \
    -lascendcl -Wl,--allow-shlib-undefined -lm
```

## Run

```bash
OVERRIDE=$REMOTE_DIR/lib_override   # our refactored .so
BASELINE=$REMOTE_DIR/lib_baseline   # pre-refactoring .so (same codebase)

# Smoke with our build
LD_LIBRARY_PATH=$OVERRIDE:$CANN/lib64:... ./rt_smoke_test

# Perf comparison (3 runs each)
LD_LIBRARY_PATH=$OVERRIDE:$CANN/lib64:... ./rt_perf_test   # after
LD_LIBRARY_PATH=$BASELINE:$CANN/lib64:... ./rt_perf_test   # before
```

## Remote Directory Layout

```
/home/j00771170/stream_refactoring_test/
├── lib_override/    # current refactored .so files
├── lib_baseline/    # pre-refactoring .so files (same codebase, same commit base)
├── rt_smoke_test    # compiled smoke test binary
├── rt_perf_test     # compiled perf test binary
└── src/             # source tree (uploaded, built on remote)
```

## Baseline .so

Built from pre-refactoring commit (`2df52e4c`) on the same remote aarch64 machine.
This is our own codebase — NOT the installed CANN .so — so we compare apples to apples.
