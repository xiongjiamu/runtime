# Remote Hardware Test — 910B NPU (Refactoring Project)

Run hardware validation tests on the remote 910B machine using the **modified production runtime**.

Unlike the rewrite project (which deploys a replacement .so), this project modifies production
code in-place. The build produces the standard production .so, and we validate that our
refactoring hasn't broken anything.

## Quick Router

1. **Build production .so with our changes + run existing tests?** → `build-test`
2. **Compare our modified .so vs unmodified baseline?** → `compare`
3. **Run a specific test binary on 910B?** → `run`

## Arguments

build-test — Mode: "build-test" (build and run standard tests), "compare" (diff modified vs baseline), "run" (run specific binary). Default: "build-test".

## Remote Environment

- **Work dir**: `/home/j00771170/stream_refactoring_test/` — all uploads/builds/tests here
- **Docker**: `j00771170-ascendc` — all compile/exec via `docker-exec`. NPU only accessible inside.
- **Connection**: SSH `121.37.109.201:60122`
- **IMPORTANT**: This is a shared testbed with the rewrite project. Use a SEPARATE work dir.

## Shared Variables

```bash
REMOTE_DIR=/home/j00771170/stream_refactoring_test
LOCAL_REPO=/home/administrator/runtime_03102026_stream_refactoring
CANN_LIB=/usr/local/Ascend/cann/lib64
CANN_AARCH=/usr/local/Ascend/cann/aarch64-linux/lib64
DRV_LIB=/usr/local/Ascend/driver/lib64
STD_LDPATH="$CANN_LIB:$CANN_AARCH:$DRV_LIB:$DRV_LIB/driver:$DRV_LIB/common"
```

## Step 1 — Environment Init (EVERY time)

```bash
# Test connectivity
python3 scripts/remote_ssh.py exec "echo OK"

# Kill stale processes
python3 scripts/remote_ssh.py docker-exec "ps aux | grep -E 'ut_test|smoke_test' | grep -v grep | awk '{print \$2}' | xargs -r kill -9 2>/dev/null; sleep 1"

# Clean old artifacts
python3 scripts/remote_ssh.py docker-exec "rm -rf $REMOTE_DIR/build 2>/dev/null; mkdir -p $REMOTE_DIR"
python3 scripts/remote_ssh.py docker-exec "chmod -R 777 $REMOTE_DIR 2>/dev/null; true"
```

## Step 2 — Build and Deploy

The refactoring project builds the standard production runtime. The build system is the
same as production — we're just testing that our refactored code produces a working .so.

**Option A: Build on remote (aarch64 native)**
```bash
# Upload modified source files
# TBD — depends on build system setup. Options:
# 1. Upload entire src/runtime/feature/ to remote and build there
# 2. Cross-compile locally and upload .so
# 3. Use the existing production build system

# Build on aarch64
python3 scripts/remote_ssh.py docker-exec "cd $REMOTE_DIR && <build commands> 2>&1"
```

**Option B: Cross-compile locally and upload**
```bash
# Build locally (x86 — for unit tests only)
cd $LOCAL_REPO && bash build.sh 2>&1 | tail -20

# For HW tests, need aarch64 build — TBD based on build infrastructure
```

**NOTE**: The exact build procedure needs to be established in the first session.
The P1 project used `build_and_test_guide.md` — check if those commands still work.
Update this skill and `dev_notes/build_guide.md` once confirmed.

## Step 3 — Run Tests

```bash
# Run existing test suite on 910B
python3 scripts/remote_ssh.py --timeout 120 docker-exec "cd $REMOTE_DIR && \
  export LD_LIBRARY_PATH=$STD_LDPATH:\$LD_LIBRARY_PATH && \
  stdbuf -oL timeout 90 ./<test_binary> 2>&1"
```

## Step 4 — Save and Report

1. Save output to `dev_notes/hw_test_results/`
2. Update captain's log with test results
3. Compare against baseline: same test count, same PASS/FAIL

## Known Pitfalls

| Pitfall | Symptom | Fix |
|---------|---------|-----|
| `pkill -f` kills docker-exec | Process killed immediately | Use `ps aux \| grep \| xargs kill` |
| Docker root-owned files | SFTP permission denied | `chmod 777` via docker-exec first |
| Missing `libc_sec.so` | HAL load failure | Add `driver/lib64/common` to LD_LIBRARY_PATH |
| stdout buffering | Exit with empty output | Always `stdbuf -oL` |
| Shared testbed conflict | Files from rewrite project | Use `/home/j00771170/stream_refactoring_test/`, NOT `runtime_v3_hw_test/` |

## SSH Helper

The rewrite project has a remote SSH helper at:
`/home/administrator/runtime_02102026_experiment_full_code_gen/experimental/runtime_v3/test/integration_test/scripts/remote_ssh.py`

Copy it to this repo or reference it directly. The helper handles SSH + Docker exec + SFTP.

## First-Time Setup

On first use:
1. Verify SSH connectivity to 121.37.109.201:60122
2. Create work directory on remote: `mkdir -p /home/j00771170/stream_refactoring_test`
3. Establish build procedure (local vs remote, cross-compile vs native)
4. Run baseline test suite with UNMODIFIED code
5. Record baseline counts in `dev_notes/session_state.md`
6. Update this skill with the confirmed build/test commands
