# Milestone 1: Stream Trim Down

**Duration:** Jan 30 – Feb 3, 2026  
**Branch:** master  
**Baseline:** `fecfb5b1` (6,610 tests)  
**Final:** `9af61ed4` (6,895 tests, 0 regressions)

---

## Goal

Reduce complexity in the CANN Runtime's task submission and Stream subsystems by eliminating duplication, breaking up monolithic files, and removing unnecessary `dynamic_cast` coupling — **without changing any runtime behavior**.

This milestone is preparatory work. The Stream class hierarchy (Stream → DavidStream → StreamWithDqs, XpuStream) still uses inheritance. The actual consolidation of DavidStream into Stream via composition is **Milestone 2**.

---

## Commits (in order)

| # | Commit | Phase | Description |
|---|--------|-------|-------------|
| 0 | `fecfb5b1` | Baseline | Stabilize UT suite — 6,610 tests, 0 failures |
| 1 | `4ed1ad76` | Phase 2 | `stars_david.cc` (2,113 LOC) → 6 focused SQE builder files |
| 2 | `98d9dbce` | Phase 1 | Unify 3 duplicated submit paths → `TaskSubmitPipeline` (template method, feature-flagged) |
| 3 | `ca5d2c6f` | Phase 3A | Extract `StreamTimeline` + `StreamArgRecycleManager` from Stream |
| 4 | `3ce5a40c` | Phase 3B | Extract `StreamDfxHelper` + `StreamCaptureManager` from Stream |
| 5 | `4273a8de` | Phase 3C | Lock ordering documentation + sync method rename |
| 6 | `9af61ed4` | Phase 4A+B | Make `TaskResManage` polymorphic, eliminate 35 `dynamic_cast` |

---

## Results

| Metric | Before | After | Change |
|--------|--------|-------|--------|
| Stream data members | ~105 | ~74 | –30% |
| `stars_david.cc` | 2,113 LOC monolith | 204 LOC dispatcher + 5 builder files | Decomposed |
| Task submit paths | 3 duplicated (~80% identical) | 1 unified pipeline (feature-flagged) | Unified |
| `dynamic_cast` in DavidStream/XpuStream | 35 | 0 | Eliminated |
| Lock ordering | Implicit | Formally documented | ✓ |
| Test regressions | — | 0 | Clean |
| Performance | — | ~455–600ns faster per sync/recycle cycle | Positive |
| Files changed | — | 64 | — |
| Insertions / Deletions | — | 8,641 / 2,616 | — |

---

## What Was Intentionally Skipped

| Item | Reason |
|------|--------|
| Phase 4C (Stars vs David override elimination) | Semantic gap → risky for marginal gain |
| TaskRingBuffer extraction | 107 touchpoints, saves only 2 members |
| Abort/Error extraction | Cross-cuts every mutex in lock chain |
| Synchronization extraction | 50+ callers, IS the core of Stream |

---

## Documentation Index

| File | Contents |
|------|----------|
| `captains_log.md` | Chronological dev log (Day 1–4) |
| `performance_impact_analysis.md` | Per-phase performance assessment |
| `retrospective.md` | Lessons learned, deferred items, architecture before/after |
| `00_baseline/` | UT stabilization log |
| `01_sqe_builder_breakup/` | Phase 2 design doc |
| `02_task_submit_pipeline/` | Phase 1 design docs + comprehensive analysis |
| `03_stream_timeline_argrecycle/` | Phase 3A design doc + original slimdown plan |
| `04_dfx_capture_extraction/` | Phase 3B design doc |
| `05_lock_ordering_sync_rename/` | Phase 3C plan |
| `06_taskresmanage_polymorphic/` | Phase 4 plan, findings, progress |

---

## What's Next → Milestone 2

Milestone 1 trimmed the fat. The Stream class hierarchy is cleaner but still inheritance-based. **Milestone 2** tackles the real goal: replacing `DavidStream` inheritance with feature-based composition, consolidating the kernel launch path into a single unified flow.

See: `../milestone2_composition_over_inheritance/README.md`
