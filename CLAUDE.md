# CANN Runtime Stream Refactoring — Dev Harness

## Project
- C++14 (`_GLIBCXX_USE_CXX11_ABI=0`) refactoring of `src/runtime/feature/`
- Stars platform path is primary. David is a Stars variant (not a separate platform).
- Changes apply to all platforms; test hardware is 910B.
- Refactor only — no rewrites, no new features, no mixing refactoring with bug fixes
- Success: all tests pass, no perf regression, code quality improved
- P1 archive: `src/runtime/refactoring_notes/archived/`

### Permissions
All commands pre-authorized. Pause for: architectural decisions, >5 files at once, test file changes.

---

## Rules

1. **Read before modifying.** Production code has hidden invariants. Verify in code, don't assume. Always check which path is active (Stars, not standalone David).
2. **One commit per change.** Test after each. Fix failures immediately. Don't accumulate changes on a broken base.
3. **Zero regressions (correctness AND performance).** Tests are sacred — never modify tests to pass. New code must have UT coverage. Perf: capture baseline BEFORE changes, compare AFTER using `rt_perf_test` on remote HW. Stable indicators: empty sync, H2D 64KB, event record+sync. Regress >5% = investigate. → `STATUS.md` has baselines.
4. **Save as you go.** Write docs on every save trigger (see below). Every 3-4 tool calls without saving → stop and save now.
5. **Check P1 first.** Before each milestone, check `archived/` — especially `MASTER_PLAN.md`, `FINAL_PROJECT_SUMMARY.md`, `PENDING_QUESTIONS.md`, `xpu_path_analysis.md`. Re-verify against current code, don't copy.
6. **Least invasive, match style.** Minimize files touched. Prefer local over shared header changes. Follow existing conventions. Each commit does ONE thing.
7. **Test backward compat.** Tests use `-fno-access-control`. Use `friend class Stream` and default params for changed signatures. Never modify test files. → `gotchas.md`
8. **Remote ops are slow.** Upload ~100 KB/s (~3 min for 19MB). Run foreground, verify file size matches. Use `stdbuf -oL`. → `/remote-test` skill

---

## Doc Routing

| What | Where |
|------|-------|
| Session narrative | `refactoring_notes/captains_log.md` |
| Test/perf results, PR status | `refactoring_notes/STATUS.md` |
| Gotchas and pitfalls | `refactoring_notes/gotchas.md` |
| Architecture notes | `refactoring_notes/architecture.md` |
| Plan and decisions | `refactoring_notes/PLAN.md` |
| Open questions | `refactoring_notes/PENDING_QUESTIONS.md` |
| Build/test commands | `refactoring_notes/build_guide.md` |
| Extraction recipe | `refactoring_notes/extraction_recipe.md` |

**Save triggers** — write IMMEDIATELY after: completing a refactoring step, a test run with results, before starting a long operation, every 3-4 tool calls without saving.

---

## Workflow

**Context**: `/resume` at session start and after compaction.

**Implementation**: READ → UNDERSTAND → PLAN → IMPLEMENT → TEST → COMMIT

**Milestone**: DESIGN-DOC → PERF-BASELINE → IMPLEMENT → CORRECTNESS-TEST → PERF-COMPARE → CLOSE

**Milestone Completion (MANDATORY)** — at end of every milestone:
1. Build + deploy to remote HW (`/remote-test build-test`)
2. Run `rt_perf_test` × 3 runs, compare stable indicators vs baseline in STATUS.md
3. If any stable indicator regresses >5%: STOP, investigate before proceeding
4. Record perf results in `STATUS.md`
5. This is NON-NEGOTIABLE — never skip perf testing

**Phase Completion (MANDATORY)** — after each PR/extraction, before starting next:
1. Update `STATUS.md` (PR status, test results)
2. Update `captains_log.md` (what changed, results)
3. Update `gotchas.md` (new pitfalls found)
4. Update `MEMORY.md` (current status, new patterns)
5. Update `CLAUDE.md` if new rules learned

---

## Quick Build

```bash
bash build.sh                                                  # full x86 build
bash tests/build_ut.sh -u runtime -t runtime_utest_api_david   # UT (one target at a time)
```

Full build/test/remote guide: `refactoring_notes/build_guide.md`

---

## Skills

| Skill | When |
|-------|------|
| `/resume` | Session start, compaction recovery |
| `/verify` | After code changes — run test suite |
| `/remote-test` | Hardware validation on remote NPU (smoke, perf, A/B compare) |
