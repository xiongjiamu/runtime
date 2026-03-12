# Stream Refactoring — Project Documents

This directory contains all project documentation for the CANN runtime stream refactoring.

## Document Index

| File | Purpose |
|------|---------|
| `README.md` | This index |
| `PLAN.md` | Current refactoring plan, milestones, decisions |
| `PENDING_QUESTIONS.md` | Open questions needing answers |
| `STATUS.md` | Current milestone/phase status, test baselines |
| `captains_log.md` | Session-by-session narrative |
| `gotchas.md` | Bugs, pitfalls, and non-obvious behaviors |
| `architecture.md` | Key architecture notes for the stream subsystem |
| `build_guide.md` | How to build and test (verified commands) |

## Archived (P1 Project)

`archived/` contains the complete documentation from the P1 stream refactoring project
(Jan 30 – Feb 12, 2026). Key files in the archive:

| File | What It Tells You |
|------|------------------|
| `MASTER_PLAN.md` | P1 vision: unified kernel launch path |
| `FINAL_PROJECT_SUMMARY.md` | What P1 achieved (M1-M5) |
| `PROJECT_CLOSURE_DEV_NOTE.md` | Why project closed, blocking questions |
| `PENDING_QUESTIONS.md` | Unanswered questions (Q1: SQE format) |
| `xpu_path_analysis.md` | Stars/David class hierarchy |
| `build_and_test_guide.md` | P1 build commands (may need updating) |

## Principles

This is a **refactoring** project — least-invasive changes to production code:
- Modify in place, don't rewrite
- One logical change per commit
- Existing tests are the safety net — never modify tests
- Understand before changing — read code, trace flows
