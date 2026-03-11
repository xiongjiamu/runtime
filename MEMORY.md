# CANN Runtime Stream Refactoring — Agent Memory

## Project Identity
Stream subsystem refactoring of CANN runtime production code. Test hardware: 910B NPU.
P1 project analyzed same code but changes were never merged. We apply P1's proven
patterns fresh to the current (evolved) codebase.

## Current Status
- **Phase**: M1 COMPLETE + REVIEW HARDENED. Ready for M2 (SQE Builder Breakup).
- **Member count**: 158 → ~126 (–32, target was ≥30% = ≤115, achieved ~20%)
- **Extracted helpers**: StreamTimeline (4), StreamArgRecycleManager (5), StreamDfxHelper (10), StreamCaptureManager (13)
- **Plan**: 6 milestones — decompose, breakup, cast, override, cast, docs (see PLAN.md)
- **Baselines**: Local UT 1193 pass (3 TprtApiTest pre-existing out-of-scope). Remote HW 16/16 pass.
- **Perf**: Verified no regression after M1 on remote HW (910B testbed).
- **Design doc**: `design/M1_stream_decomposition.md`
- **Codex review**: 3 rounds, all findings addressed. Review record clean.
- **Test strategy**: `refactoring_notes/test_strategy.md` — 3-tier model with mandatory test gates

## Project Documents

All docs in `src/runtime/refactoring_notes/`:

| File | Purpose |
|------|---------|
| `PLAN.md` | Master plan — 6 milestones, decisions, gotchas |
| `STATUS.md` | Test baselines, build status |
| `captains_log.md` | Session narrative |
| `PENDING_QUESTIONS.md` | Open questions (Q1: SQE format) |
| `architecture.md` | Stream subsystem architecture |
| `gotchas.md` | Non-obvious behaviors and pitfalls |
| `build_guide.md` | Build and test commands |
| `archived/` | Complete P1 project documentation (79 files) |

## Skills & Tools

| Skill | When |
|-------|------|
| `/resume` | Session start, compaction recovery |
| `/verify` | After code changes — run test suite |
| `/remote-test` | Hardware validation on remote NPU (910B testbed) |

## Proven Patterns

### Member Extraction (compose-by-value)
1. New `.hpp`/`.cc` in `src/stream/` → move members + methods into helper class
2. `friend class Stream` for UT backward compat (`-fno-access-control`)
3. Inline forwarding wrappers in Stream → zero cost at -O2 (verified on remote HW)
4. Update 5 CMake files (runtime.cmake, tiny.cmake, 3x test CMakeLists: common, 910B, 910_95)
5. Default params for changed method signatures that tests call
6. Write dedicated UT for EVERY extracted helper (mandatory per test strategy)
7. See `refactoring_notes/extraction_recipe.md` for full checklist

### Performance Comparison
- Stable regression indicators: empty sync, H2D 64KB, event record+sync
- Variable benchmarks (H2D 1MB, roundtrip, 16MB): use p50, expect run-to-run variance
- Threshold: >5% on stable indicators = investigate

## Critical P1 Gotchas (Always Remember)

1. `-fno-access-control` in UT: private access compiles in tests, fails in production
2. Dual tracking: Stars `taskPosHead_` vs David `taskResAHead_` — NOT interchangeable
3. Platform-specific CMakeLists exist (910B, 910_95) — add new test files to ALL relevant targets
4. stmArgPos is a high-water mark for ring buffer recycling
5. Lock ordering: streamSyncMutex_ → streamMutex_ → recycleMutex_ → publicTaskMutex_
6. Circular includes need shared type headers (stream_capture_types.hpp pattern)
7. `_c.cc` = David-family C-style API, NOT "common"

## User Preferences
- Zero regression policy — tests are sacred
- Incremental commits — one logical change per commit
- Least invasive — minimize files touched, simplify don't add
- Save as you go — context compaction can hit at any time
