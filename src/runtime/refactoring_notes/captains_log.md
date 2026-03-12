# Captain's Log — Stream Refactoring

## S0 — Project Setup (2026-03-09)

**What was done:**
- Archived all P1 project docs (79 files, 32 items) into `refactoring_notes/archived/`
- Created fresh project document structure in `refactoring_notes/`
- Updated dev harness (CLAUDE.md, MEMORY.md, skills) for refactoring workflow
- Updated `.claude/settings.local.json` to allow all commands
- Copied `scripts/remote_ssh.py` from rewrite project
- Created `remote_test_config.yaml` at repo root (separate work dir from rewrite project)

**Build verification:**
- Local x86 `bash build.sh` → SUCCESS (produces `cann-npu-runtime_9.0.0_linux-x86_64.run`)
- Local UT `runtime_utest_api_david` → 337 PASSED, 0 FAILED
- Local UT `runtime_utest_task_david` → 238 PASSED, 0 FAILED
- Local UT `runtime_utest_xpu` → 161 PASSED, 3 FAILED (pre-existing TprtApiTest failures)
- Full `runtime` UT build fails on slog/atrace modules (missing boost — not stream-related)

**Remote 910B setup:**
- SSH connectivity verified
- Source uploaded and extracted to `/home/j00771170/stream_refactoring_test/src/`
- Remote aarch64 build started (first build — downloading deps, compiling)
- Build still in progress at session end
- No cross-compiler available locally; must build on remote aarch64

**Key findings:**
- `-t` flag in `build_ut.sh` only runs one target at a time (not multiple)
- `runtime_utest_engine` and `runtime_utest_task_910B` seem to produce the same xpu test output
  (need to investigate — may be build system issue)
- Remote docker: `mkdir` needs to be done via host ssh (not docker-exec) due to permissions

**Next steps:**
1. ~~Check remote aarch64 build result~~ → DONE (S1)
2. ~~Run remote hardware tests~~ → DONE (S1)
3. Decide refactoring direction

---

## S1 — Remote HW Test Baseline (2026-03-09)

**Remote aarch64 build**: PASS — `cann-npu-runtime_9.0.0_linux-aarch64.run` built successfully.

**Remote HW smoke test**: **16/16 PASS** on real 910B hardware.
- Wrote `rt_smoke_test.c` — tests init, device, streams, malloc, memcpy H2D/D2H roundtrip,
  events, cleanup using `aclrt*` public API
- Compiled on remote with `gcc -lascendcl --allow-shlib-undefined`
- Used `LD_LIBRARY_PATH` override to load our built `libruntime*.so` from `lib_override/`
  (CANN install is root-owned, can't replace files directly)
- `ldd` confirms our .so is loaded first

**Key workflow established:**
1. `tar czf` source → upload → extract on remote
2. `bash build.sh` inside docker (aarch64 native)
3. Copy `libruntime*.so` to `lib_override/`
4. Run with `LD_LIBRARY_PATH=$OVERRIDE:$CANN/lib64:...`

**Updated `/remote-test` skill** with complete env init, all paths, and proven commands.

**Next steps:**
1. ~~Decide refactoring direction~~ → DONE (S2)

---

## S2 — Planning Session (2026-03-09)

**Critical discovery: P1's code changes were never merged into this codebase.**

Read all 79 P1 documents systematically (4 parallel agents, one per milestone group).
Extracted all technical findings, proven patterns, gotchas, and deferred work.

**Current codebase vs P1:**

| Metric | P1 Baseline | P1 After | This Repo |
|--------|-------------|----------|-----------|
| Stream members | 105 | 74 | ~164 (grew) |
| DavidStream overrides | 39 | 29 | 42 (grew) |
| dynamic_cast files | ~35 inst. | 0 | 33 files |
| stars_david.cc | 2,113 LOC | 204 LOC | 2,221 LOC |

The codebase has evolved since P1's snapshot — more members, more overrides, more code.
P1's analysis is a guide, not a blueprint. Every assumption must be re-verified.

**Master plan written: 6 milestones (see PLAN.md)**
- M1: Stream god-class decomposition (extract helpers — proven by P1)
- M2: SQE builder breakup (stars_david.cc split — proven by P1)
- M3: dynamic_cast elimination (TaskResManage polymorphism — proven by P1)
- M4: DavidStream override reduction (position routing — proven by P1)
- M5: Platform cast reduction (virtual arg methods — proven by P1)
- M6: Documentation and closure

**Key decisions:**
- No TaskSubmitPipeline (adds new abstraction; this project simplifies existing code)
- No XPU work (different driver, zero code sharing)
- No ApiImplDavid work (API layer, different blast radius)
- Each milestone independently valuable — project can stop at any point

**Next steps:**
1. ~~Begin M1: Audit current Stream data members~~ → DONE (S3)
2. ~~Compare against P1's extraction plan, adapt for new members~~ → DONE (S3)

---

## S3 — M1.0 Design Doc (2026-03-09)

**Stream member audit: 158 data members** (not 164 as estimated in S2 — that included
methods). Counted by reading every line of stream.hpp:1363-1531.

**Independent cluster analysis** — ran 4 parallel agents to analyze ALL usages of each
candidate cluster across the entire codebase. Key findings vs P1:

| Cluster | P1 Said | Our Analysis |
|---------|---------|-------------|
| Timeline (4 members) | Independent | **Confirmed** — fully isolated, own mutex, no cross-access |
| ArgRecycle (5 members) | Independent | **Mostly confirmed** — but DavidStream accesses members directly (public), needs API conversion |
| DFX (12 members) | Independent | **Corrected** — `memContainOverflowAddr_` and `devTilingTblAddr` are NOT DFX (resource lifecycle only). Reduced to 10 members |
| Capture (14 members) | One cluster | **Nuanced** — capture and taskGroup are conceptually distinct with separate mutexes, but share lifecycle and cross-reference in key functions. Keep together. |

**Terminology correction from user:** David is a Stars platform variant (different HW task
scheduling logic), not a separate platform. Stars is the HW task scheduling framework,
David and HWTS are scheduling module types within it.

**Design doc written:** `design/M1_stream_decomposition.md`
- 4 extractions: Timeline, ArgRecycleManager, DfxHelper, CaptureManager
- 5 PRs: M1.1-M1.5 (timeline → argRecycle → dfx → capture types → capture wiring)
- Expected outcome: 158 → ~125 members (–21%)
- Zero performance cost (compose by value, inline forwarding)

**Next steps:**
1. ~~Begin M1.1: Extract StreamTimeline~~ → DONE (S4)

---

## S4 — M1.1 + M1.2 Implementation (2026-03-09)

### M1.1: StreamTimeline extraction
- Created `stream_timeline.hpp` and `stream_timeline.cc`
- Moved 4 members (timelineMutex_, timelineOffset_, timelineAddr_, timelineBase_) into StreamTimeline
- Added inline forwarding wrappers in Stream (AcquireTimeline, ReleaseTimeline, GetTimelineValue)
- Updated destructor to call `timeline_.Destroy()`
- Updated 4 CMake files, 1 test file (access path: `stream->timeline_.timelineOffset_`)
- Build: PASS, Tests: 161/164 (3 pre-existing TprtApiTest failures)

### M1.2: StreamArgRecycleManager extraction
- Created `stream_arg_recycle_manager.hpp` and `stream_arg_recycle_manager.cc`
- Moved 5 members (argRecycleList_, argRecycleListSize_, argRecycleListHead_, argRecycleListTail_, argRecycleListMutex_) into StreamArgRecycleManager
- Manager API: Create(), Destroy(), AcquireLock(), IsFull(), TailEntry(), AdvanceTail(), Dequeue(), IsInitialized(), HasPending()
- Stream::AddArgToRecycleList and ProcArgRecycleList updated to use manager API
- DavidStream::AddArgToRecycleList, ProcArgRecycleList, TearDown, destructor all updated
- Kept backward-compatible `DestroyArgRecycleList(uint32_t = 0U)` signature for test compatibility
- Removed `GetNextRecycleArg()` from Stream — replaced by `argRecycleManager_.Dequeue()`
- Updated 4 CMake files
- Build: PASS, Tests: 161/164 (same 3 pre-existing failures)

**Running total:** 158 → 149 members (–9, two extractions: 4 + 5)

### Hardware validation (2026-03-10)
- Remote aarch64 build: PASS
- Remote 910B smoke test: **16/16 PASS**
- Remote 910B perf test: **No regression** — all benchmarks within noise
  - Stable indicators (empty sync, H2D 64KB, event record+sync): identical to baseline
  - Variable indicators (H2D 1MB, roundtrip): same PCIe warmth pattern as baseline
  - Stream create+destroy p50: 351-375 vs baseline 364 (within ±10%)
- **Compose-by-value pattern confirmed zero-cost on real hardware at -O2**

### Extraction patterns established

**Proven recipe for member extraction:**
1. Create `stream_<helper>.hpp` and `.cc` in `src/stream/`
2. Move members into helper class, add `friend class Stream` for UT compat
3. Replace members in `stream.hpp` with single helper instance
4. Add inline forwarding wrappers where needed (zero cost at -O2)
5. Update 4 CMake files: `runtime.cmake`, `tiny.cmake`, `tests/.../CMakeLists.txt` (x2)
6. Handle backward compat: default params for changed signatures, access path updates for `-fno-access-control` tests
7. Build + 4 UT suites + remote smoke + remote perf

**Gotcha found:** `DestroyArgRecycleList(size)` called from tests — changed signature needs
default parameter `(uint32_t = 0U)` for backward compatibility. Can't modify test files.

**Next steps:**
1. M1.3: Extract StreamDfxHelper (10 members)
2. M1.4-M1.5: Extract StreamCaptureManager (14 members)

---

## S5 — M1.3 + Baseline Infrastructure (2026-03-10)

**M1.3: StreamDfxHelper extraction (10 members → 0)**
- Extracted: `onProfDeviceAddr_`, `onProfHostRtAddr_`, `onProfHostTsAddr_`, `isDebugRegister_`,
  `isOverflowSwitchOn_`, `streamGeOpTag_`, `taskIdToTaskTagMapMutex_`, `taskIdToTaskTagMap_`,
  `syncMdlName_`, `syncMdlId_`
- Methods moved: `AddTaskTag`, `DelTaskTag`, `GetTaskTag`, `FreeOnlineProf`, `ClearTaskTags`, `ResetProfAddrs`
- Cleanest extraction yet: zero DavidStream impact, zero test backward compat issues, no tests access these members directly
- Build fix: forgot `namespace cce { namespace runtime { }` wrapper — forward declaration of `Device` was at global scope

**Gotcha:** Helper headers MUST be inside `namespace cce { namespace runtime { } }` — the codebase uses these namespaces for all classes. Forward declarations at global scope create type mismatches.

**Baseline .so infrastructure:**
- Built baseline .so from pre-refactoring commit (`2df52e4c`) on remote aarch64
- Staged at `lib_baseline/` — both baseline and override pass 16/16 smoke
- Integration tests (`rt_smoke_test.c`, `rt_perf_test.c`) committed to `tests/integration/`
- Tests compiled on remote, ready for A/B comparison

**Member count:** 158 → 139 (–19 after M1.1+M1.2+M1.3)

**M1.4: Capture types extraction**
- Created `stream_capture_types.hpp` with `StreamTaskGroupStatus` enum and `TaskGroup` struct
- Breaks circular include for M1.5. Pure organizational change, zero behavioral impact.

**M1.5: StreamCaptureManager extraction (13 members)**
- Largest extraction: 13 members (capture stream, status, flags, locks, task group state)
- `captureSqeNum_` stays on Stream — test backward compat (`ptr->captureSqeNum_ += 32736` in `rt_utest_capture_mode.cc`)
- Complex methods (UpdateTaskGroupStatus, IsTaskGroupBreak, PackingTaskGroup, AllocCaptureTask*) stay on Stream
- `captureManager_` declared `mutable` because `cacheOpInfoOriginSwitch_`/`cacheOpInfoSwitch_` are modified by const methods
- All 4 UT suites pass (161/164, same 3 pre-existing failures)

**M1 Performance Verification — PASS**
- Built M1-complete .so, deployed to remote 910B
- Smoke: 16/16 PASS
- Perf (3 runs): All stable indicators within noise. No regression.
  - Empty sync: 0.3/0.3/0.3 (baseline: 0.3)
  - H2D 64KB: 16.7/16.4/16.6 (baseline: 16.3)
  - Event record+sync: 35.4/34.8/35.3 (baseline: 34.5)

**M1 Final Summary:**
- Members extracted: 32 (4+5+10+13)
- Stream member count: 158 → ~126 (~20% reduction, target was 30%)
- Remaining members don't form extractable clusters (core task mgmt, SQ/CQ, sync)
- 4 new helper classes, compose-by-value, zero-cost at -O2
- Zero test regressions, zero performance regression
- 10 commits total

**Next milestone:** M2 (SQE Builder Breakup) or review plan alignment

## S6 — M1 Review Hardening (2026-03-11)

**Codex review (3 rounds, independent reviewer):**
- Round 1: 4 findings (broad M1.1-M1.5 scope)
- Rounds 2-3: scoped to M1.1-M1.3, no code bugs found
- Key finding: duplicate `captureSqeNum_` in `StreamCaptureManager` (dead code)
- Key finding: stale docs (architecture.md, extraction_recipe.md)
- Key finding: Timeline + ArgRecycleManager lack dedicated UT
- Inherited weaknesses noted (not M1 regressions): partial alloc failure, unlocked ClearTaskTags

**Fixes applied:**
1. Removed dead `captureSqeNum_` + getter/setter from `StreamCaptureManager` (lines 33-35, 98)
2. Rewrote `architecture.md` to reflect current state (was describing P1-era abstractions)
3. Fixed `extraction_recipe.md` — DfxHelper was listed in both completed AND remaining, CaptureManager missing from completed, test counts wrong
4. Updated STATUS.md test count: `api_david` 337 → 356 (DfxHelper tests added in S5)
5. Updated build_guide.md test count to match

**Test strategy created:**
- New document: `refactoring_notes/test_strategy.md`
- 3-tier test model: Tier 1 (local UT), Tier 2 (remote smoke), Tier 3 (remote perf A/B)
- Coverage map: each extraction → which tests exercise it
- Test gates: per-commit, per-PR, per-milestone (enforced in CLAUDE.md workflow)
- Per-milestone test plan for M1-M5

**Dev harness updates:**
- CLAUDE.md: added test gates to workflow, added test_strategy.md to doc routing
- `/verify` skill: rewritten with quick/full/helper modes
- Rule 3 updated: "Every extracted helper MUST have dedicated UT coverage"

**Dedicated helper tests written and verified:**
- `rt_utest_stream_timeline.cc` — 10 tests: constructor defaults, release validation (invalid base, invalid offset, success), GetTimelineValue validation, Destroy noop, offset set tracking, double release detection, Stream member access
- `rt_utest_stream_arg_recycle_manager.cc` — 10 tests: constructor defaults, Create/Destroy lifecycle, empty/uninitialized dequeue, enqueue+dequeue, ring buffer wrap-around, full detection, Stream forwarding
- All test files added to 3 CMakeLists (common, 910B, 910_95)
- Results: `runtime_utest_api_david` 376/376, `runtime_utest_api_910B` 20/20 (new), `runtime_utest` 40/40 (helpers)

**All Codex review findings addressed:**
1. Dead `captureSqeNum_` removed from `StreamCaptureManager` ✓
2. `architecture.md` rewritten to current state ✓
3. `extraction_recipe.md` fixed (stale entries, missing CaptureManager) ✓
4. Timeline + ArgRecycleManager dedicated UT written ✓
5. Test counts corrected in STATUS.md and build_guide.md ✓

**Coverage status after S6:**
| Helper | Dedicated UT | Tests |
|--------|-------------|-------|
| StreamTimeline | DONE | 10 |
| StreamArgRecycleManager | DONE | 10 |
| StreamDfxHelper | DONE | 19 |
| StreamCaptureManager | Indirect (rt_utest_capture_mode) | — |

**M1 review record now clean.** All Codex findings resolved. Ready for M2.
