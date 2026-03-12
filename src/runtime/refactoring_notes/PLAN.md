# Stream Refactoring — Master Plan

**Started:** 2026-03-09
**Status:** Planning
**Scope:** `src/runtime/feature/` only. Refactor, not rewrite.

---

## Context

### What Is This Project?

The CANN runtime's Stream subsystem is a monolithic, tightly-coupled codebase that has grown
organically. The Stream class alone has ~164 data members. Task submission code is duplicated
across platforms. Platform-specific casts scatter knowledge of concrete types throughout
shared code.

This project improves the Stream subsystem's maintainability through incremental, least-invasive
refactoring — extracting responsibilities, reducing coupling, and eliminating unnecessary
type dependencies. Every change must preserve existing behavior (zero test regressions).

### Relationship to P1

A previous project (P1, Jan-Feb 2026) analyzed the same subsystem and produced 93 commits
with zero regressions. **P1's code changes were made on a different repo and never merged here.**
We have P1's analysis and proven patterns, but must apply them fresh to this (evolved) codebase.

P1 docs are in `archived/`. Key reference files:
- `FINAL_PROJECT_SUMMARY.md` — what P1 achieved
- `MASTER_PLAN.md` — P1's original plan and results
- `milestone1_stream_trimdown/` — extraction patterns (proven)
- `milestone2_composition_over_inheritance/` — override reduction (proven)
- `m3_*` files — platform cast analysis

### Current Codebase State (2026-03-09)

| Metric | Count |
|--------|-------|
| Stream data members | ~164 |
| DavidStream overrides | 42 |
| Files with `dynamic_cast` | 33 |
| `stars_david.cc` LOC | 2,221 |
| DavidSendTask files | 18 |
| Extracted helpers (Timeline, DfxHelper, etc.) | 0 |
| TaskSubmitPipeline | Does not exist |

---

## Guiding Principles

1. **Zero performance regression.** Runtime is mission critical. We CANNOT trade performance
   for better architecture. Every refactoring must be performance-neutral or better.
   Compose by value (not pointer) to avoid indirection. Inline forwarding to preserve
   compiler optimization. No virtual calls on hot paths unless replacing existing virtual
   calls or `dynamic_cast` (which is slower).

2. **Refactor, don't rewrite.** Modify existing code in place. No new abstractions unless
   they replace existing complexity.

3. **Least invasive.** Prefer changes that touch fewer files. Don't modify shared headers
   when a local change suffices. Each commit should be independently reviewable.

4. **P1 as guide, not gospel.** P1 proved specific patterns work. The codebase has evolved —
   re-verify every assumption against current code before acting.

5. **Each milestone stands alone.** Every milestone delivers independent value. If the project
   stops at any point, the completed milestones remain beneficial.

6. **Stars path (910B) is primary.** David path is secondary. XPU is out of scope (different
   driver, zero code sharing — P1 confirmed this).

---

## PR Size Constraint

Every PR should be **200-300 lines of code change** (excluding generated/moved code).
Each PR must be self-contained: compiles, tests pass, independently reviewable.
Milestones span multiple PRs. Each PR below is labeled `PR-MX.Y` (milestone X, PR Y).

## Design Document Requirement

Every milestone starts with a design document (`design/M{N}_{name}.md`) before any
code PRs. The design doc must contain:

1. **Problem statement** — what's wrong, with concrete examples from current code
2. **Current state analysis** — audit results, counts, affected files
3. **Design decisions** — what we're doing and why, alternatives considered
4. **Change specification** — exact members/methods/files affected per PR
5. **Risk analysis** — what could go wrong, mitigation strategies
6. **Verification plan** — which test suites validate each PR

Design docs live in `src/runtime/refactoring_notes/design/` and are the PR-M{N}.0
deliverable for each milestone. No code changes until the design doc is reviewed.

---

## Milestones

### M1: Stream God-Class Decomposition

**Goal:** Extract cohesive responsibility clusters from the Stream class into composed
helper objects. Reduce Stream's data member count by ~30-40%.

**Why:** Stream at ~164 members is a classic god-class. Extracting helpers improves
readability, testability, and cache locality (cold data moves out of hot path).

**P1 Evidence:** P1 extracted 4 helpers (Timeline, ArgRecycle, DfxHelper, CaptureManager),
reducing from 105 to 74 members. Pattern: compose by value, inline forwarding, virtual
methods stay on Stream.

**Extraction pattern (from P1, proven zero-cost):**
```
1. Create helper class with the data members
2. Add helper as member of Stream (compose by value, NOT pointer)
3. Add inline forwarding methods on Stream (preserves all callers)
4. Virtual methods that DavidStream overrides STAY on Stream
5. Dependencies passed as parameters to helper (no back-pointers)
```

**PRs:**

#### PR-M1.0: Design doc — Stream decomposition
- Read `stream.hpp`, count and categorize all ~164 data members
- Identify extraction candidates with cluster analysis (which members group together,
  how many callers reference each cluster, what virtual methods exist)
- Compare against P1's 4 extractions, identify any new clusters from code growth
- Document extraction order, member-to-helper mapping, forwarding strategy
- Specify which virtual methods stay on Stream vs move to helper
- Output: `design/M1_stream_decomposition.md`
- **Code change: 0 lines** (design doc only)

#### PR-M1.1: Extract StreamTimeline
- Move timeline data members (~4: mutex, offset, addr, base) to `StreamTimeline` class
- Compose by value in Stream, add inline forwarding wrappers
- P1: smallest extraction, ~2 external callers, lowest risk
- **Code change: ~150-200 lines**

#### PR-M1.2: Extract StreamArgRecycleManager
- Move arg recycling members (~5: ring buffer + mutex) to helper class
- Virtual methods `AddArgToRecycleList()`, `ProcArgRecycleList()` STAY on Stream
  (DavidStream overrides them)
- **Code change: ~200-250 lines**

#### PR-M1.3: Extract StreamDfxHelper
- Move DFX/profiling members (~10: debug flags, profiling addrs, overflow switch)
- Cold data — moving out improves cache locality for hot path members
- DFX dump methods (`StarsShowStmDfxInfo` etc.) stay on Stream (read 15+ members)
- **Code change: ~250-300 lines**

#### PR-M1.4: Extract StreamCaptureManager (part 1 — types + class)
- Create `stream_capture_types.hpp` for shared types (breaks circular include)
- Create `StreamCaptureManager` class with capture state members (~14)
- P1 needed `mutable` keyword — capture state modified by `const` Stream methods
- **Code change: ~200-250 lines**

#### PR-M1.5: Extract StreamCaptureManager (part 2 — wiring)
- Add StreamCaptureManager as member of Stream
- Add inline forwarding wrappers (~29 wrappers per P1)
- Update 910B CMakeLists if needed
- **Code change: ~200-300 lines**

**Risks:**
- ~60 more data members than P1 baseline — may need additional PRs for new clusters
- `-fno-access-control` in UT builds hides access-level errors
- 910B has separate CMakeLists — must update both
- Circular includes may need shared type headers

**Success criteria:** Stream members reduced by ≥30%. Zero test regressions.

---

### M2: SQE Builder Breakup

**Goal:** Decompose `stars_david.cc` (2,221 LOC) into focused compilation units.

**Why:** 2,200-line file with 20+ functions. Functions naturally group by task type.

**P1 Evidence:** Split into 6 files (dispatcher + 5 builders), dispatcher at 204 LOC.
Dispatch table (`g_toDavidSqeFunc[]`) makes this zero-impact on runtime.

**PRs:**

#### PR-M2.0: Design doc — SQE builder breakup
- Read current `stars_david.cc`, catalog every function with line ranges
- Group functions by task type (kernel, memcpy, event, stream-control, etc.)
- Compare against P1's 5-file split, adjust for any new functions
- Document file split plan: which functions go to which new file
- Specify linkage changes (`static` → `extern`) and header additions
- Output: `design/M2_sqe_builder_breakup.md`
- **Code change: 0 lines** (design doc only)

#### PR-M2.1: Extract kernel + memcpy SQE builders
- Move AI Core/AIV/Mix/Fusion kernel builders to `sqe_builder_kernel.cc`
- Move memcpy/memory builders to same or separate file
- Change `static` → `extern`, add declarations to header
- Keep dispatch table + registration in original file
- **Code change: ~200-300 lines** (mostly moved code, small header additions)

#### PR-M2.2: Extract remaining SQE builders
- Move stream-control, event, notify, debug, model, AICPU builders
- May split into 2-3 files by category
- Final `stars_david.cc` should be ≤300 LOC dispatcher
- **Code change: ~200-300 lines** (mostly moved code)

**Risks:**
- New builders may exist since P1's analysis
- `constexpr` with internal linkage — safe to duplicate across files

**Success criteria:** `stars_david.cc` ≤300 LOC. Zero test regressions.

---

### M3: dynamic_cast Elimination

**Goal:** Replace `dynamic_cast<TaskResManageDavid*>` with virtual dispatch.

**Why:** Couples shared code to concrete types. ~15-20ns vs ~2-3ns per call.

**P1 Evidence:** 35 → 0 via 8 virtual methods on TaskResManage base.

**PRs:**

#### PR-M3.0: Design doc — dynamic_cast elimination
- Audit every `dynamic_cast` in `src/runtime/feature/` — exact file, line, target type
- Categorize: TaskResManageDavid casts (eliminable) vs other casts (evaluate)
- For each eliminable cast: identify what method is called after the cast,
  determine virtual method signature for base class
- Document which virtual methods to add, with exact signatures and default impls
- Identify casts that CANNOT be virtualized (P1 found 19) and explain why
- Output: `design/M3_dynamic_cast_elimination.md`
- **Code change: 0 lines** (design doc only)

#### PR-M3.1: Add virtual methods to TaskResManage base (additive)
- Add virtual methods: `GetTaskPosHead()`, `GetTaskPosTail()`, `GetHeadTail()`,
  `IsEmpty()`, `GetPendingNum()`
- Base defaults use existing `taskResHead_/taskResTail_`
- `TaskResManageDavid` methods marked `override`
- **No behavioral change** — purely additive
- **Code change: ~100-150 lines**

#### PR-M3.2: Replace dynamic_casts in stream code
- Replace `dynamic_cast<TaskResManageDavid*>` in `stream_david.cc`, `stream_xpu.cc`
  with polymorphic calls through `taskResMang_`
- **Code change: ~150-200 lines**

#### PR-M3.3: Replace dynamic_casts in task_recycle code
- Replace casts in `task_recycle/v200/*.cc` (~8-14 sites)
- May need additional virtual methods: `RecycleTaskInfo()`, `GetAllocNum()`,
  `IsRecyclePosValid()`
- **Code change: ~200-250 lines**

**Risks:**
- Some casts are for David-specific methods that can't be virtualized (P1 accepted 19)
- Build system: David symbols only in David build targets

**Success criteria:** Zero `dynamic_cast<TaskResManageDavid*>`. Zero regressions.

---

### M4: DavidStream Override Reduction

**Goal:** Reduce DavidStream overrides from 42 to ~30.

**Why:** Routing-only overrides can be eliminated by routing through polymorphic
TaskResManage. Redundant overrides (identical to base) are dead weight.

**P1 Evidence:** 39 → 29 (26% reduction). Key technique: `useTaskResMangPositions_`
boolean flag.

**PRs:**

#### PR-M4.0: Design doc — DavidStream override reduction
- Audit all 42 DavidStream overrides — read BOTH base and override implementations
- Categorize each: KEEP (genuine difference), ELIMINATE (routing-only),
  REDUNDANT (identical to base), with evidence from source code
- For ELIMINATE overrides: specify the routing mechanism (flag, virtual, delegate)
- Document the `useTaskResMangPositions_` flag design: which methods it affects,
  what happens when true vs false, why `protected:` not `private:`
- Analyze the 3 NEW overrides (42 vs P1's 39) — what are they, why added
- Document the IsTaskExcuted sentinel bug with reproduction scenario
- Output: `design/M4_override_reduction.md`
- **Code change: 0 lines** (design doc only)

#### PR-M4.1: Delete redundant overrides
- Audit all 42 overrides, categorize (KEEP/ELIMINATE/REDUNDANT)
- Delete overrides identical to base (P1 found: `GetAbortStatus`, possibly others)
- Re-verify each against current source — surface analysis is unreliable
- **Code change: ~50-150 lines** (deletions)

#### PR-M4.2: Position/pending routing via useTaskResMangPositions_
- Add `useTaskResMangPositions_` flag (protected!) to Stream base
- David/Xpu set in constructors
- Route `GetTaskPosHead/Tail/PendingNum/CurSqPos/DelayRecycleTaskSqeNum` through
  `taskResMang_` when flag is set
- Eliminates ~5 DavidStream + ~4 XpuStream overrides (P1 result)
- **Code change: ~200-300 lines**

#### PR-M4.3: JudgeTaskFinish unification
- Promote `JudgeTaskFinish()` on base to use `GetTaskPosTail()` (now correctly
  routed via M4.2)
- Delete DavidStream's `JudgeTaskFinish` override
- **Code change: ~50-100 lines**

#### PR-M4.4: Fix IsTaskExcuted sentinel bug
- P1 found: when `executeEndTaskid == UINT16_MAX`, `TASK_ID_GEQ` always returns true
  for taskId ≥ 32767 — false positive "task executed"
- Fix: delegate to `IsWaitFinish()` (virtual) at sentinel value
- DavidStream's `IsTaskExcuted` override becomes redundant → delete
- **Code change: ~50-100 lines**

**P1 gotchas to re-verify:**
- `PrintStmDfxAndCheckDevice` delegated through virtual chain
- Counting notify (4 overrides) not worth eliminating (52 bytes/stream cost)
- `IsSeparateSendAndRecycle` override is correct (David needs extra flag check)
- `useTaskResMangPositions_` must be `protected:` not `private:`

**Success criteria:** ≤32 overrides. IsTaskExcuted bug fixed. Zero regressions.

---

### M5: Platform Cast Reduction

**Goal:** Reduce `static_cast<DavidStream*>` and `static_cast<XpuStream*>` by adding
virtual methods to Stream base for arg pool management.

**Why:** Casts couple shared code to concrete Stream types.

**P1 Evidence:** 59 → 25 (58%) via 4 virtual methods: `GetArgPos()`,
`GetIsHasArgPool()`, `ArgReleaseSingleTask()`, `ArgReleaseStmPool()`.

**PRs:**

#### PR-M5.0: Design doc — platform cast reduction
- Audit every `static_cast<DavidStream*>` and `static_cast<XpuStream*>` in feature/
- For each cast: what method/member is accessed after the cast?
- Group by pattern: arg-pool access, position access, platform-specific method
- Design virtual methods: signature, default impl on base, override on David/Xpu
- Document stmArgPos high-water mark semantics (critical for correctness)
- Identify casts that CANNOT be replaced (templates, internal platform code)
- Output: `design/M5_platform_cast_reduction.md`
- **Code change: 0 lines** (design doc only)

#### PR-M5.1: Add virtual arg methods to Stream base
- Audit all `static_cast<DavidStream*>` and `static_cast<XpuStream*>`
- Add virtual methods to Stream base with safe defaults (return 0/false/no-op)
- DavidStream/XpuStream override with real implementations
- **Code change: ~100-200 lines** (additive, no behavioral change)

#### PR-M5.2: Replace arg-pool casts in task code
- Replace casts that access `GetArgPos()`, `GetIsHasArgPool()`, `ArgRelease*()`
- Target files: `task_recycle/*.cc`, `task_submit/*.cc`, shared task code
- **Code change: ~200-300 lines**

#### PR-M5.3: Replace remaining feasible casts
- Replace casts in other shared code (if any remain and are feasible)
- Stop at diminishing returns — template casts and internal platform casts are OK
- **Code change: ~100-200 lines**

**Key P1 insight:** `stmArgPos` is a HIGH-WATER MARK for ring buffer recycling. Even
no-arg tasks must call `GetArgPos()`. Critical to understand before touching arg code.

**Success criteria:** ≥50% cast reduction. Zero regressions.

---

### M6: Documentation and Closure

**Goal:** Document architecture post-refactoring, lock ordering, remaining tech debt.

#### PR-M6.1: Architecture and lock ordering docs
- Document lock ordering (7+ mutexes, P1 found the ordering)
- Update `architecture.md` with final state
- Record final metrics vs baseline
- Document remaining tech debt with re-entry criteria
- **Code change: 0 lines** (docs only)

---

## Out of Scope

| Item | Reason |
|------|--------|
| XPU path unification | Different driver (TPRT), zero code sharing (P1 confirmed) |
| TaskSubmitPipeline creation | Major new abstraction — not "least invasive" refactoring |
| DavidSubmitPipeline | Requires TaskSubmitPipeline first |
| DavidTaskSubmitter wrapper | Requires understanding current DavidSendTask patterns |
| ApiImplDavid override deletion | API layer, not Stream layer — different blast radius |
| Full David path unification | Blocked by Q1 (SQE format), high risk, unclear value |
| Counting notify data migration | Adds ~52 bytes dead data to every non-David stream |
| Test modifications | Zero regression policy — tests are sacred |

### Why No TaskSubmitPipeline?

P1 created TaskSubmitPipeline as a new abstraction (Template Method pattern with 8 virtual
methods). While it worked, it adds an entirely new class hierarchy to the codebase. This
project focuses on **simplifying existing code**, not adding new abstractions. The pipeline
remains a valid future direction if David unification is ever pursued.

---

## Execution Order

```
PR-M1.0 (design) → PR-M1.1 → PR-M1.2 → PR-M1.3 → PR-M1.4 → PR-M1.5
                        ↕ (M1 and M2 are independent, can interleave)
PR-M2.0 (design) → PR-M2.1 → PR-M2.2

Then sequentially:
PR-M3.0 (design) → PR-M3.1 → PR-M3.2 → PR-M3.3
PR-M4.0 (design) → PR-M4.1 → PR-M4.2 → PR-M4.3 → PR-M4.4
PR-M5.0 (design) → PR-M5.1 → PR-M5.2 → PR-M5.3
PR-M6.1
```

**Dependencies:**
- M1 and M2 are independent — can be done in either order or interleaved
- M3 must precede M4 (TaskResManage polymorphism enables override reduction)
- M5 can run after M3 (virtual method pattern established)
- M6 is always last
- Every milestone's `.0` design doc must be complete before code PRs start

**Total PRs:** ~23 PRs across 6 milestones (5 design docs + 17 code PRs + 1 doc PR)
**Typical code PR size:** 100-300 lines of change each
**Design docs:** in `src/runtime/refactoring_notes/design/`

---

## Risk Assessment

| Milestone | Risk | Blast Radius | P1 Proven? |
|-----------|------|-------------|------------|
| M1: Stream decomposition | Low | Stream class + callers | Yes (4 extractions, 0 regressions) |
| M2: SQE breakup | Very Low | 1 file → 6 files | Yes (0 behavioral change) |
| M3: dynamic_cast elimination | Low | TaskResManage hierarchy | Yes (35 → 0, 0 regressions) |
| M4: Override reduction | Medium | DavidStream + callers | Yes (39 → 29, found 1 real bug) |
| M5: Platform cast reduction | Low-Medium | Shared task code | Yes (59 → 25, 0 regressions) |
| M6: Documentation | None | Docs only | N/A |

---

## Success Metrics

| Metric | Baseline | Target | Notes |
|--------|----------|--------|-------|
| Stream data members | ~164 | ≤115 | ~30% reduction |
| DavidStream overrides | 42 | ≤32 | ~25% reduction |
| `dynamic_cast` (TaskResManage) | TBD | 0 | Full elimination |
| `stars_david.cc` LOC | 2,221 | ≤300 | Dispatcher only |
| Platform static_casts | TBD | ≥50% reduction | |
| Test regressions | 0 | 0 | Non-negotiable |

---

## Key P1 Gotchas to Remember

1. **`-fno-access-control` in UT builds** — private member access compiles in tests but
   fails in production. Always verify access levels mentally.

2. **Dual tracking system** — Stars uses `Stream::taskPosHead_/Tail_` (SQ positions),
   David uses `TaskResManageDavid::taskResAHead_/ATail_` (resource positions). These are
   NOT interchangeable. Don't try to unify them.

3. **910B has separate CMakeLists** — `runtimeut_common_src_stream_list` must be updated
   alongside the main source list.

4. **`_c.cc` naming** — means David-family C-style API, NOT "common".

5. **stmArgPos is a high-water mark** — even no-arg tasks must call `GetArgPos()` for
   correct ring buffer recycling.

6. **Surface analysis is unreliable** — P1 found categorization errors every time they
   fact-checked against source. Always read the actual code.

7. **Lock ordering** — `streamSyncMutex_` (outermost) → `streamMutex_` → `recycleMutex_`
   → `publicTaskMutex_` → `davinciTaskMutex_`. Independent locks: capture, DFX, timeline,
   argRecycle.

8. **Circular includes** — Stream ↔ CaptureManager required extracting shared types to a
   separate header.

9. **DavidSendTask can never be fully eliminated** — 7 internal callers bypass
   ApiImplDavid entirely (stream teardown, error recovery).

---

## Decision Log

| Date | Decision | Rationale |
|------|----------|-----------|
| 2026-03-09 | Archive P1 docs, fresh project | P1 changes never merged; clean start with P1 knowledge |
| 2026-03-09 | Exclude TaskSubmitPipeline | Adds new abstraction; this project simplifies existing code |
| 2026-03-09 | Exclude XPU | Different driver, zero code sharing (P1 confirmed) |
| 2026-03-09 | Exclude ApiImplDavid work | API layer, different blast radius than Stream layer |
| 2026-03-09 | M1-M5 order: decompose → breakup → cast → override → cast | Each builds on prior, proven by P1 |
