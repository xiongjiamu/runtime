# Milestone 2.5: Consolidation Sprint

**Status:** 🔧 IN PROGRESS  
**Started:** 2026-02-05  
**Predecessor:** Milestone 2 (Composition Over Inheritance) — complete  
**Successor:** Milestone 3 (Engine + David Path Unification)  
**Branch:** master

---

## Goal

Pre-M3 consolidation and risk reduction. Validate assumptions, add instrumentation, and document insights before tackling the 67 DavidSendTask call sites.

**Rationale (from code review):**
- M2 just landed — give it soak time
- Remaining 29 DavidStream overrides need focused audit
- M3's hot-path changes require performance baselines
- "David = Stars" insight needs formal documentation

---

## Phases

### Phase 1: Override Audit ✅ / 🔧

**Goal:** Re-examine remaining 29 DavidStream overrides with fresh eyes. Categorize as:
- **Essential** — genuine hardware/behavioral difference, must keep
- **M3 Candidate** — routing artifact, can be eliminated when ApiImplDavid overrides are deleted
- **Deferred** — could theoretically unify but cost > benefit

**Deliverable:** `phase1_override_audit.md` with categorization table and rationale for each.

### Phase 2: Deprecation Warnings

**Goal:** Add compile-time deprecation warnings to DavidSendTask call paths to:
1. Identify all callers during builds
2. Create paper trail for removal
3. Catch any new callers added before M3

**Approach:**
- Add `[[deprecated("M3: Use TaskSubmitPipeline")]]` attribute to DavidSendTask
- Fix any build warnings in test code (switch to pipeline or suppress with acknowledgment)

**Deliverable:** `phase2_deprecation.md` documenting the 67 call sites and their disposition.

### Phase 3: Performance Baseline

**Goal:** Establish kernel launch latency benchmarks before M3.

**Metrics needed:**
- p50/p99 kernel launch latency (Stars path)
- p50/p99 kernel launch latency (David path via DavidSendTask)
- Pipeline overhead measurement

**Approach:**
- Create microbenchmark in `tests/ut/` or standalone
- Measure with high-resolution timer (rdtsc or clock_gettime)
- Run 10k+ iterations, compute statistics

**Deliverable:** `phase3_performance_baseline.md` with benchmark code and results.

### Phase 4: Architecture Documentation

**Goal:** Formally document the "David = Stars" insight for future maintainers.

**Contents:**
- Why David is architecturally a Stars platform
- Evidence (isStars flag, TaskResManage inheritance, Path A working)
- Why ApiImplDavid has 50+ overrides (historical routing choice)
- Why they can be deleted (same validation, different final call)
- Diagram of current vs M3 target architecture

**Deliverable:** `phase4_david_stars_architecture.md`

---

## Commits

| # | Commit | Phase | Description |
|---|--------|-------|-------------|
| 1 | — | Setup | M2.5 plan + directory structure |
| 2 | — | Phase 1 | Override audit documentation |
| 3 | — | Phase 2 | Deprecation warnings |
| 4 | — | Phase 3 | Performance baseline |
| 5 | — | Phase 4 | Architecture documentation |
| 6 | — | Closure | Update MASTER_PLAN, close M2.5 |

---

## Success Criteria

| Criterion | Target |
|-----------|--------|
| Override audit complete | 29/29 categorized with rationale |
| Deprecation warnings added | DavidSendTask marked deprecated |
| Performance baseline | p50/p99 latency numbers documented |
| Architecture doc | "David = Stars" formally documented |
| Test regressions | 0 |

---

## Timeline

**Estimated effort:** 1-2 weeks  
**Risk:** Low — analysis and instrumentation only, no behavioral changes

---

## Documentation Index

| File | Contents |
|------|----------|
| `README.md` | This file |
| `phase1_override_audit.md` | 29 override categorization |
| `phase2_deprecation.md` | DavidSendTask deprecation plan |
| `phase3_performance_baseline.md` | Latency benchmark results |
| `phase4_david_stars_architecture.md` | David = Stars architecture doc |
| `captains_log.md` | Chronological dev log |
