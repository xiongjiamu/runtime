# Test Strategy — Stream Refactoring

## Principle

Every line of refactored code must be proven safe through testing at multiple levels.
No code ships without test coverage. No milestone closes without perf verification.

---

## Test Tiers

### Tier 1: Unit Tests (Local x86, gtest + mockcpp)

**What**: Mock-based tests exercising helper classes and Stream forwarding.
**When**: After every code change, before commit.
**Pass criteria**: Zero failures in all in-scope targets.

| Target | Tests | Scope |
|--------|-------|-------|
| `runtime_utest` | ~19+ | Common stream tests (all platforms) |
| `runtime_utest_api_910B` | ~400+ | 910B API + stream + DfxHelper |
| `runtime_utest_api_david` | ~356+ | David API + stream + DfxHelper |
| `runtime_utest_task_david` | 238 | David task submission |
| `runtime_utest_task_910B` | 498 | 910B task tests |
| `runtime_utest_api_normal` | 80 | General API |

**Run command**:
```bash
bash tests/build_ut.sh -u runtime -t <target>
```

**Coverage requirement per extraction/change**:
- Each extracted helper MUST have dedicated unit tests (like `rt_utest_stream_dfx_helper.cc`)
- Tests must cover: construction defaults, all getters/setters, state transitions, edge cases
- Tests must verify Stream forwarding preserves behavior (instantiate real Stream via mock Device)
- Tests go in ALL relevant CMakeLists (common, 910B, 910_95) — not platform-specific

### Tier 2: Integration Smoke Test (Remote HW, real NPU)

**What**: End-to-end API calls on real hardware. Verifies the built `.so` works correctly.
**When**: At milestone completion, before perf testing.
**Pass criteria**: 16/16 PASS.

**Test binary**: `rt_smoke_test` (compiled on remote aarch64)

| Phase | Tests | What It Exercises |
|-------|-------|-------------------|
| Init | 2 | aclInit, SetDevice |
| Stream | 3 | CreateStream x2, SyncStream |
| Memory | 4 | Malloc, Memcpy H2D, Memcpy D2H, data roundtrip verify |
| Events | 4 | CreateEvent, RecordEvent, SyncEvent, DestroyEvent |
| Cleanup | 3 | DestroyStream x2, ResetDevice |

**Run command** (via `/remote-test run`):
```bash
python3 scripts/remote_ssh.py --timeout 120 docker-exec \
    "cd $REMOTE_DIR && \
     export LD_LIBRARY_PATH=$STD_LDPATH:\$LD_LIBRARY_PATH && \
     stdbuf -oL timeout 60 ./rt_smoke_test 2>&1"
```

### Tier 3: Performance Benchmark (Remote HW, A/B comparison)

**What**: Latency microbenchmarks on real NPU. Detects performance regressions.
**When**: At milestone completion, mandatory. Three runs for statistical stability.
**Pass criteria**: All stable indicators within 5% of baseline p50.

**Test binary**: `rt_perf_test` (compiled on remote aarch64, 100 iterations + 10 warmup)

| Benchmark | Stable? | What It Exercises (M1 paths) |
|-----------|---------|------------------------------|
| Stream create+destroy | Moderate (±10%) | Timeline alloc/free, ArgRecycle create/destroy, DfxHelper init/reset, CaptureManager default init |
| Empty sync | Very stable | Sync path → timeline check, stream state check |
| H2D 64KB + sync | Very stable | Task submit → arg allocation → memcpy SQE → sync → arg recycle |
| H2D 1MB + sync | Variable (PCIe) | Same as above, larger transfer |
| H2D 16MB + sync | Variable (PCIe) | Same as above, largest transfer |
| H2D+D2H roundtrip 1MB | Variable | Double task submit → double arg cycle |
| Event record+sync | Stable | Timeline event recording, event sync path |
| 4-stream lifecycle | Moderate | All above × 4 concurrent streams |

**Stable regression indicators** (primary — these MUST be within 5%):
1. **Empty sync** — pure scheduling overhead, sub-microsecond
2. **H2D 64KB + sync** — minimal PCIe noise, exercises full task submit cycle
3. **Event record+sync** — directly exercises timeline extraction

**Secondary indicators** (high variance — use p50, accept ±15%):
4. Stream create+destroy
5. H2D 1MB/16MB (PCIe-dominated)
6. 4-stream lifecycle

**A/B comparison protocol**:
```bash
# Baseline: pre-built .so in lib_baseline/
# Refactored: our built .so in lib_override/
# Run each 3 times, compare p50 of stable indicators
```

---

## Coverage Map: Tests → Refactored Code

This table maps each M1 extraction to its test coverage across all tiers.

| Extraction | Tier 1 UT (dedicated) | Tier 1 UT (indirect) | Tier 2 Smoke | Tier 3 Perf |
|------------|----------------------|---------------------|-------------|-------------|
| StreamTimeline | DONE (10 tests) | rt_utest_stream (timeline offset access) | Events, Stream create/destroy | Event record+sync, stream create+destroy |
| StreamArgRecycleManager | DONE (10 tests) | rt_utest_arg_manage_david (David arg queue) | Memcpy (arg alloc/free) | H2D 64KB/1MB/16MB, roundtrip, multi-stream |
| StreamDfxHelper | DONE (19 tests) | — | — (cold path) | — (cold path) |
| StreamCaptureManager | Indirect (rt_utest_capture_mode) | — | — (not in smoke test) | — (not in perf test) |

All M1 helpers have dedicated or indirect Tier 1 UT coverage.

---

## Test Gates (Mandatory Workflow)

### Per-Commit Gate
1. `bash build.sh` — full build PASS
2. `bash tests/build_ut.sh -u runtime -t <relevant_target>` — zero failures
3. Run dedicated helper tests with `--gtest_filter` if available

### Per-PR Gate
1. All per-commit gates
2. ALL in-scope UT targets pass (api_david, api_910B, task_david, task_910B, api_normal)
3. New code has dedicated UT coverage

### Per-Milestone Gate
1. All per-PR gates
2. Remote build PASS (`/remote-test build-test`)
3. Smoke test: 16/16 PASS
4. Perf test: 3 runs, stable indicators within 5% of baseline
5. Results recorded in `STATUS.md`
6. A/B comparison against `lib_baseline/` if available

---

## Test Writing Standards

### For extracted helpers:
```
1. Create `rt_utest_<helper_name>.cc`
2. Test fixture using RawDevice + NpuDriver mock (see rt_utest_stream_dfx_helper.cc as template)
3. Cover ALL public methods:
   - Default construction state
   - Each getter/setter round-trip
   - State transitions and edge cases
   - Error conditions where applicable
4. Cover Stream forwarding:
   - Instantiate real Stream via mock
   - Call Stream wrapper method
   - Verify helper state is updated
5. Add to ALL relevant CMakeLists:
   - tests/ut/runtime/runtime/CMakeLists.txt (common)
   - tests/ut/runtime/runtime/test/platform/910B/CMakeLists.txt
   - tests/ut/runtime/runtime/test/platform/910_95/CMakeLists.txt
```

### For behavioral changes (M2-M5):
```
1. Identify affected code paths
2. Map to existing UT coverage (run with --gtest_filter to verify)
3. If coverage gap exists, add targeted tests BEFORE the change
4. Run full test suite AFTER the change
5. Document coverage mapping in the PR's design doc
```

---

## Milestone-Specific Test Plans

### M1 (Stream Decomposition) — DONE, all gaps closed
- DfxHelper: 19 dedicated tests ✓
- Timeline: 10 dedicated tests ✓
- ArgRecycleManager: 10 dedicated tests ✓
- CaptureManager: covered by existing rt_utest_capture_mode ✓
- Perf: verified, no regression ✓
- Independent review: 3 rounds, all findings resolved ✓

### M2 (SQE Builder Breakup)
- Zero behavioral change — file split only
- Existing UT covers all SQE builder functions via David task submission tests
- Key targets: `runtime_utest_api_david`, `runtime_utest_task_david`
- Perf: H2D memcpy exercises memcpy SQE builder; event record exercises event SQE

### M3 (dynamic_cast Elimination)
- Adding virtual methods (additive) — test with existing David/Stars task tests
- Cast replacement — same test paths, different dispatch mechanism
- Key concern: verify David-specific behavior still dispatches correctly
- Key targets: `runtime_utest_task_david`, `runtime_utest_task_910B`

### M4 (Override Reduction)
- Highest risk milestone — behavioral routing changes
- Need pre/post comparison for each eliminated override
- IsTaskExcuted sentinel fix needs dedicated test case
- Key targets: all David and 910B targets

### M5 (Platform Cast Reduction)
- Similar pattern to M3 — virtual dispatch replacing static_cast
- Arg pool tests critical: `rt_utest_arg_manage_david`
- stmArgPos high-water mark behavior must be preserved

---

## Continuous Improvement

After each milestone:
1. Update this strategy with new coverage data
2. Add new gotchas to `gotchas.md`
3. Update test counts in `STATUS.md`
4. If a new test pattern emerges, document it here as a template
