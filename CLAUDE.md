# CANN Runtime Stream Refactoring — Dev Harness

## Project Quick Reference

- **Project**: Stream subsystem refactoring of CANN runtime (production code)
- **Language**: C++14 (production codebase), ABI: `_GLIBCXX_USE_CXX11_ABI=0`
- **Target**: 910B platform (Stars path). David path is secondary.
- **Scope**: Refactor, not rewrite. Modify existing `src/runtime/feature/` code in place.
- **Success Criteria**: All existing tests pass (zero regressions), code quality improved.
- **Previous Attempt**: See `src/runtime/refactoring_notes/` for P1 project (M1-M2 complete, M3 deferred).

### Key Distinction: Refactoring vs Rewrite

This is a **refactoring** project — we modify production code incrementally, preserving
behavior while improving structure. This is fundamentally different from a rewrite:

| Aspect | Rewrite (other repo) | Refactoring (this repo) |
|--------|---------------------|------------------------|
| Codebase | New code from scratch | Existing 186K-line production code |
| Tests | New tests written alongside | Existing test suite is the safety net |
| Risk | Low (isolated) | High (breaking production code) |
| Approach | Domain model first, then implement | Understand existing code, then restructure |
| Validation | Our tests + HW validation | Existing tests must keep passing |

### Permissions
Build, test, grep, git commands are pre-authorized. Pause for: major architectural decisions,
changes affecting >5 files simultaneously, any modification to test files.

---

## Standing Directives

### 1. Understand Before Modifying
Read the existing code thoroughly before changing it. Production code has hidden invariants.
Use GitNexus (`gitnexus_query`, `gitnexus_context`) to trace call chains and understand
execution flows before touching any code.

### 2. Incremental Commits, Continuous Testing
Every logical change gets its own commit. Run tests after every commit. If tests fail,
fix immediately — don't accumulate changes on a broken base.

### 3. Zero Regression Policy
Existing tests are sacred. NEVER modify test files to make them pass. If a test fails
after refactoring, our code change is wrong, not the test. Every test is a behavioral
contract with production users.

### 4. Documentation Is Non-Negotiable
Same rule as the rewrite project: context compaction erases you. Save progress frequently.

**Save triggers** — write to disk IMMEDIATELY when:
1. After completing a refactoring step → `dev_notes/captains_log.md`
2. After a test run with results → `dev_notes/session_state.md`
3. Before starting a long operation → save current progress
4. Every 3-4 tool calls without saving → stop and save now

**Where to write what:**

| Discovery | Write to |
|-----------|----------|
| Session narrative | `dev_notes/captains_log.md` |
| Test results, milestone status | `dev_notes/session_state.md` |
| Bug pattern / gotcha | `dev_notes/gotchas.md` |
| Architecture understanding | `dev_notes/architecture_notes.md` |
| Refactoring plan / decisions | `dev_notes/refactoring_plan.md` |

### 5. Previous Project Knowledge
`src/runtime/refactoring_notes/` contains the complete documentation from the P1 stream
refactoring project. Key files to consult:

| File | What It Tells You |
|------|------------------|
| `MASTER_PLAN.md` | Original vision: unified kernel launch path |
| `FINAL_PROJECT_SUMMARY.md` | What P1 achieved and what was deferred |
| `PROJECT_CLOSURE_DEV_NOTE.md` | Why M3 was deferred, blocking questions |
| `PENDING_QUESTIONS.md` | Unanswered questions from P1 |
| `xpu_path_analysis.md` | Stars/David class hierarchy and method dispatch |
| `david_path_comprehensive_review.md` | David-specific path analysis |
| `milestone3_engine_david_unification/README.md` | M3 analysis: what blocks unification |
| `bugs_found.md` | Bugs discovered during P1 refactoring |

**P1 status**: M1 (stream trim-down) and M2 (composition over inheritance) COMPLETE.
M3 (engine-david unification) DEFERRED due to unanswered architecture question (SQE format ownership).
M4 (architecture documentation) partially done.

### 6. Go Back to Code, Don't Guess
When uncertain about production behavior, read the code. Use GitNexus for execution flows.
Don't assume — verify. Production code has many platform-specific branches; always check
which path is active for 910B (Stars platform, not David).

### 7. Naming and Style
Follow existing codebase conventions. This is refactoring, not rewriting — don't impose
new naming conventions on existing code. Match the surrounding style.

### 8. Clean Changes Only
Each commit should do ONE thing: extract a method, remove a dead branch, consolidate
duplicated logic. Don't mix refactoring with feature changes or bug fixes.

---

## Build & Test

See `src/runtime/refactoring_notes/build_and_test_guide.md` for the original build guide.
Update `dev_notes/build_guide.md` after verifying build commands work in this repo.

**Quick start** (verify before relying on these):
```bash
# Build
cd /home/administrator/runtime_03102026_stream_refactoring
bash build.sh

# Run tests (update after confirming test target names)
# Check tests/ directory for test targets
```

---

## Workflow

### Context Loading
Use `/resume` at session start. After compaction, use `/resume` immediately.

### Implementation Cycle
READ-EXISTING-CODE → UNDERSTAND-BEHAVIOR → PLAN-CHANGE → IMPLEMENT → TEST → COMMIT

### Review Previous Work
Before starting any milestone, review the P1 documentation in `src/runtime/refactoring_notes/`
for relevant analysis. P1 did extensive analysis of the stream subsystem — don't redo that work.

---

## Dev Harness — Adapted from Rewrite Project

This harness is intentionally lighter than the rewrite project's harness. Refactoring on
production code needs less domain modeling and more careful test-driven incremental changes.

| Component | Location | Purpose |
|-----------|----------|---------|
| **Memory** | `MEMORY.md` | Retrieval cues, current status |
| **Rules** | `CLAUDE.md` (this file) | Standing directives, workflow |
| **Skills** | `.claude/commands/` | `/resume`, `/verify` (adapted for this repo) |
| **Previous project** | `src/runtime/refactoring_notes/` | P1 analysis, plans, results |
| **Dev notes** | `dev_notes/` | Session narrative, gotchas, plans |
| **GitNexus** | MCP server | Production code knowledge graph |
