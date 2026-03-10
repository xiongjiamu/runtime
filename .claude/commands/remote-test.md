# Remote Hardware Test — NPU

Run hardware validation on the remote NPU testbed (currently 910B) using our modified production runtime.

## Arguments

build-test — Mode: "build-test" (default), "compare", "run", or "perf".

## Quick Router

1. **Full cycle (build + deploy + test)?** → `build-test`
2. **Just re-run tests (already deployed)?** → `run`
3. **Performance benchmark (before/after)?** → `perf`
3. **Compare our .so vs installed baseline?** → `compare`

---

## Environment Init (EVERY session, EVERY time)

Run these FIRST to establish all paths and verify connectivity:

```bash
# === Shared variables (use throughout) ===
REMOTE_DIR=/home/j00771170/stream_refactoring_test
LOCAL_REPO=/home/administrator/runtime_03102026_stream_refactoring
CANN=/usr/local/Ascend/cann
DRV=/usr/local/Ascend/driver/lib64
OVERRIDE=$REMOTE_DIR/lib_override

# LD_LIBRARY_PATH: our override FIRST, then CANN, then driver (including common for libc_sec.so)
STD_LDPATH="$OVERRIDE:$CANN/lib64:$CANN/aarch64-linux/lib64:$DRV:$DRV/driver:$DRV/common"

# === Connectivity check ===
python3 scripts/remote_ssh.py exec "echo OK"

# === Kill stale test processes ===
python3 scripts/remote_ssh.py docker-exec "ps aux | grep -E 'smoke_test|rt_smoke' | grep -v grep | awk '{print \$2}' | xargs -r kill -9 2>/dev/null; true"

# === Fix permissions (mkdir via host, not docker) ===
python3 scripts/remote_ssh.py exec "chmod -R 777 $REMOTE_DIR 2>/dev/null; true"
```

---

## Mode: build-test

### Step 1 — Package and upload source

```bash
# Package (exclude build artifacts, ~19MB)
cd $LOCAL_REPO
tar czf /tmp/runtime_src.tar.gz \
    --exclude='.git' --exclude='build' --exclude='build_ut' \
    --exclude='output' --exclude='cov' --exclude='*.run' .

# Upload
python3 scripts/remote_ssh.py upload /tmp/runtime_src.tar.gz \
    $REMOTE_DIR/runtime_src.tar.gz
```

### Step 2 — Extract and build on remote (aarch64 native)

```bash
# Extract fresh
python3 scripts/remote_ssh.py docker-exec \
    "cd $REMOTE_DIR && rm -rf src && mkdir src && cd src && tar xzf ../runtime_src.tar.gz"

# Build (first build ~15min for deps, subsequent ~3min)
python3 scripts/remote_ssh.py --timeout 1800 docker-exec \
    "cd $REMOTE_DIR/src && source $CANN/set_env.sh && \
     export CMAKE_TLS_VERIFY=0 && bash build.sh 2>&1 | tail -40"
```

### Step 3 — Stage our .so files (LD_LIBRARY_PATH override, no root needed)

```bash
python3 scripts/remote_ssh.py docker-exec \
    "mkdir -p $OVERRIDE && \
     cp $REMOTE_DIR/src/build/src/runtime/feature/libruntime*.so $OVERRIDE/ && \
     ls -la $OVERRIDE/"
```

### Step 4 — Run smoke test

```bash
python3 scripts/remote_ssh.py --timeout 120 docker-exec \
    "cd $REMOTE_DIR && \
     export LD_LIBRARY_PATH=$STD_LDPATH:\$LD_LIBRARY_PATH && \
     echo '=== Verifying override ===' && \
     ldd ./rt_smoke_test 2>/dev/null | grep libruntime | head -3 && \
     echo '' && \
     stdbuf -oL timeout 60 ./rt_smoke_test 2>&1"
```

Expected: **16 PASS, 0 FAIL** (baseline established 2026-03-09)

### Step 5 — Save results

1. Update `refactoring_notes/STATUS.md` with pass/fail counts
2. Update `refactoring_notes/captains_log.md` with narrative
3. Compare against baseline in STATUS.md

---

## Mode: run

Skip build, just run the smoke test (assumes .so already staged in `lib_override/`):

```bash
python3 scripts/remote_ssh.py --timeout 120 docker-exec \
    "cd $REMOTE_DIR && \
     export LD_LIBRARY_PATH=$STD_LDPATH:\$LD_LIBRARY_PATH && \
     stdbuf -oL timeout 60 ./rt_smoke_test 2>&1"
```

---

## Mode: compare

Run smoke test twice — once with our .so, once with installed baseline:

```bash
# With our override
python3 scripts/remote_ssh.py --timeout 60 docker-exec \
    "cd $REMOTE_DIR && \
     export LD_LIBRARY_PATH=$STD_LDPATH:\$LD_LIBRARY_PATH && \
     echo '=== OUR BUILD ===' && stdbuf -oL timeout 60 ./rt_smoke_test 2>&1"

# Without override (use installed CANN)
python3 scripts/remote_ssh.py --timeout 60 docker-exec \
    "cd $REMOTE_DIR && \
     export LD_LIBRARY_PATH=$CANN/lib64:$CANN/aarch64-linux/lib64:$DRV:$DRV/driver:$DRV/common:\$LD_LIBRARY_PATH && \
     echo '=== INSTALLED BASELINE ===' && stdbuf -oL timeout 60 ./rt_smoke_test 2>&1"
```

## Pre-built Baseline .so (for A/B perf comparison)

A pre-refactoring baseline .so was built from commit `2df52e4c` and staged on the remote at:

```
$REMOTE_DIR/lib_baseline/    ← pre-refactoring .so (built 2026-03-09)
$REMOTE_DIR/lib_override/    ← our current refactored .so
```

### A/B perf comparison (baseline vs refactored)

```bash
# Run 3x with BASELINE .so
BASELINE=$REMOTE_DIR/lib_baseline
for run in 1 2 3; do
    echo "=== BASELINE Run $run ==="
    python3 scripts/remote_ssh.py --timeout 300 docker-exec \
        "cd $REMOTE_DIR && \
         export LD_LIBRARY_PATH=$BASELINE:$CANN/lib64:$CANN/aarch64-linux/lib64:$DRV:$DRV/driver:$DRV/common:\$LD_LIBRARY_PATH && \
         stdbuf -oL ./rt_perf_test 2>&1"
    echo ""
done

# Run 3x with OUR REFACTORED .so
for run in 1 2 3; do
    echo "=== REFACTORED Run $run ==="
    python3 scripts/remote_ssh.py --timeout 300 docker-exec \
        "cd $REMOTE_DIR && \
         export LD_LIBRARY_PATH=$STD_LDPATH:\$LD_LIBRARY_PATH && \
         stdbuf -oL ./rt_perf_test 2>&1"
    echo ""
done
```

Compare stable indicators (empty sync, H2D 64KB, event record+sync) between runs.
Any regression >5% = investigate before merging. See `STATUS.md` for baseline numbers.

**Important:** The baseline .so MUST NOT be overwritten. If you need to rebuild a new baseline
for a new milestone, save it with a versioned name (e.g., `lib_baseline_m1/`).

---

## Mode: perf

Run performance benchmark on 910B hardware. Use for before/after comparison.

### First time — upload and compile perf test

```bash
# Upload perf test source
python3 scripts/remote_ssh.py upload /tmp/rt_perf_test.c \
    $REMOTE_DIR/rt_perf_test.c

# Compile on remote
python3 scripts/remote_ssh.py docker-exec \
    "cd $REMOTE_DIR && \
     gcc -O2 -o rt_perf_test rt_perf_test.c \
         -I$CANN/include -L$CANN/lib64 -L$DRV -L$DRV/driver -L$DRV/common \
         -lascendcl -Wl,--allow-shlib-undefined -lm && \
     echo 'BUILD OK'"
```

### Run perf benchmark (3 runs for stability)

```bash
for run in 1 2 3; do
    echo "=== Run $run ==="
    python3 scripts/remote_ssh.py --timeout 300 docker-exec \
        "cd $REMOTE_DIR && \
         export LD_LIBRARY_PATH=$STD_LDPATH:\$LD_LIBRARY_PATH && \
         stdbuf -oL ./rt_perf_test 2>&1"
    echo ""
done
```

### Compare against baseline

After running, compare mean values against baseline in `STATUS.md`.
Any regression >5% of mean → investigate before merging.

---

## Remote Environment Reference

| Item | Value |
|------|-------|
| Host | `121.37.109.201:60122` |
| Docker | `j00771170-ascendc` |
| Arch | aarch64 |
| GCC | 9.4.0 |
| CMake | 3.20.5 |
| CANN | `/usr/local/Ascend/cann/` |
| Work dir | `/home/j00771170/stream_refactoring_test/` |
| Override dir | `lib_override/` (our refactored .so files) |
| Baseline dir | `lib_baseline/` (pre-refactoring .so from `2df52e4c`, do NOT overwrite) |
| Smoke test | `rt_smoke_test` (16 tests, compiled on remote) |
| Perf test | `rt_perf_test` (6 benchmarks, compiled on remote) |
| SSH helper | `scripts/remote_ssh.py` |
| Config | `remote_test_config.yaml` (repo root) |

## Known Pitfalls

| Pitfall | Symptom | Fix |
|---------|---------|-----|
| CANN libs are root-owned | `cp` permission denied | Use `LD_LIBRARY_PATH` override, NOT file replacement |
| Docker mkdir fails | Permission denied | `mkdir` via host ssh (`exec`), not `docker-exec` |
| `pkill -f` kills docker-exec | Process killed immediately | Use `ps aux \| grep \| xargs kill` |
| Missing `libc_sec.so` | HAL load failure | Include `$DRV/common` in LD_LIBRARY_PATH |
| stdout buffering | Empty output on timeout | Always `stdbuf -oL` |
| Shared testbed | Wrong files | Use `stream_refactoring_test/`, NOT `runtime_v3_hw_test/` |
| Linker errors on compile | undefined reference to hal/drv | Add `--allow-shlib-undefined` to gcc |
| aclnn tests fail | aclnnGetWorkspaceSize error | Expected — needs operator packages, not runtime issue |
