# Build & Test Guide

## Scope
Only `src/runtime/feature/` is in scope. Ignore `cmodel_driver`, `tprt`, and other modules.

## Build (Full Package)

```bash
cd /home/administrator/runtime_03102026_stream_refactoring
bash build.sh
```

Output: `build/cann-npu-runtime_9.0.0_linux-x86_64.run`

## Unit Tests (Local x86)

```bash
# Build and run a specific target
bash tests/build_ut.sh -u runtime -t <target_name>

# Key targets for stream refactoring:
bash tests/build_ut.sh -u runtime -t runtime_utest_api_david      # 376 tests
bash tests/build_ut.sh -u runtime -t runtime_utest_task_david      # 238 tests

# NOTE: -t only accepts ONE target at a time
# NOTE: Full `bash tests/build_ut.sh -u runtime` fails on slog/atrace (missing boost) — use -t
```

### Key Runtime UT Targets

| Target | Tests | Relevance |
|--------|-------|-----------|
| `runtime_utest_api_david` | 356 | HIGH — David API, stream tests, DfxHelper |
| `runtime_utest_task_david` | 238 | HIGH — David task submission |
| `runtime_utest_api_normal` | ? | MEDIUM — general API |
| `runtime_utest_api_910B` | ? | HIGH — 910B platform |
| `runtime_utest_task_910B` | ? | HIGH — 910B task |
| `runtime_utest_engine` | ? | MEDIUM — engine subsystem |
| `runtime_utest_dfx` | ? | LOW — diagnostics |
| `runtime_utest_model` | ? | LOW — model loading |
| `runtime_utest_xpu` | 164 | IRRELEVANT — XPU/TPRT, not our scope |

### Pre-existing Failures (Not Our Code)
- 3x `TprtApiTest.TprtSqPushTask_*` — XPU/TPRT, out of scope
- `UbStreamTest.LaunchKernel_1` — hangs (timeout, pre-existing)

## Remote Build (910B aarch64)

```bash
# 1. Package source (exclude build artifacts)
tar czf /tmp/runtime_src.tar.gz --exclude='.git' --exclude='build' --exclude='build_ut' \
    --exclude='output' --exclude='cov' --exclude='*.run' .

# 2. Upload to remote
python3 scripts/remote_ssh.py upload /tmp/runtime_src.tar.gz \
    /home/j00771170/stream_refactoring_test/runtime_src.tar.gz

# 3. Extract (permissions: mkdir via host, not docker)
python3 scripts/remote_ssh.py exec "chmod -R 777 /home/j00771170/stream_refactoring_test/"
python3 scripts/remote_ssh.py docker-exec "cd /home/j00771170/stream_refactoring_test && \
    rm -rf src && mkdir src && cd src && tar xzf ../runtime_src.tar.gz"

# 4. Build on remote
python3 scripts/remote_ssh.py --timeout 1800 docker-exec \
    "cd /home/j00771170/stream_refactoring_test/src && \
     source /usr/local/Ascend/cann/set_env.sh && \
     export CMAKE_TLS_VERIFY=0 && \
     bash build.sh 2>&1 | tail -40"

# 5. Verify output
python3 scripts/remote_ssh.py docker-exec \
    "ls -la /home/j00771170/stream_refactoring_test/src/build/lib/libruntime.so"
```

### Remote Environment
- Docker: `j00771170-ascendc`
- Arch: aarch64
- GCC: 9.4.0
- CMake: 3.20.5
- CANN: installed at `/usr/local/Ascend/cann/`
- Free space: ~159G
