# CANN Runtime Stream Refactoring — Agent Memory

## Project Identity
Stream subsystem refactoring of CANN runtime production code for 910B NPU.
Continuation of P1 project (M1-M2 complete, M3 deferred). New approach with full dev harness.

## Current Status
- **Phase**: Project setup. Previous work reviewed but not yet resumed.
- **P1 Summary**: M1 (stream trim-down) DONE, M2 (composition over inheritance) DONE,
  M3 (engine-david unification) DEFERRED, M4 (arch doc) partial.
- **Blocking question from P1**: SQE format ownership (Q1 in PENDING_QUESTIONS.md)

## Skills & Tools

| Skill | When |
|-------|------|
| `/resume` | Session start, compaction recovery |
| `/verify` | After code changes — run existing test suite |
| `gitnexus_query("query")` | Understand production execution flows |
| `gitnexus_context("symbol")` | Trace call chains for specific symbols |

## When You're About To...

| Task | Load First |
|------|-----------|
| Start a new session | `/resume` |
| Understand stream architecture | `refactoring_notes/xpu_path_analysis.md`, `refactoring_notes/MASTER_PLAN.md` |
| Work on M3 (unification) | `refactoring_notes/milestone3_engine_david_unification/README.md`, `refactoring_notes/PENDING_QUESTIONS.md` |
| Review what P1 accomplished | `refactoring_notes/FINAL_PROJECT_SUMMARY.md`, `refactoring_notes/PROJECT_CLOSURE_DEV_NOTE.md` |
| Debug a test failure | `refactoring_notes/bugs_found.md`, `refactoring_notes/known_broken_tests.md` |
| Understand David vs Stars | `refactoring_notes/david_path_comprehensive_review.md` |
| Modify build/test | `dev_notes/build_guide.md` |

## Memory System

**Tier 0** (this file) — always loaded, retrieval cues only.
**Tier 1** (dev_notes/*.md) — operational docs, loaded on demand.
**Tier 2** (refactoring_notes/) — P1 project archive, deep reference.

## User Preferences
- Zero regression policy — tests are sacred
- Incremental commits — one logical change per commit
- Understand before modifying — read code, use GitNexus
- Save as you go — context compaction can hit at any time
