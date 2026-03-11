# M1 Strict Review

Date: 2026-03-11

Scope reviewed:
- All non-archived files under `src/runtime/refactoring_notes/`
- Archived notes only as first-attempt reference
- All M1-related code and test files touched from `28810996` through `1108a0ed`
- Commit history for `6cf3f225`, `c6ef57a9`, `1375cc46`, `c61afbc0`, `29f2187e`, `6707768c`, `e0bf506f`, `567c3348`, `0c633f8a`, `1cd1198f`, `1108a0ed`

Verdict:
- M1 is directionally good and mostly disciplined.
- I would not treat M1 as fully review-complete yet.
- The main blockers are one code/design inconsistency and multiple documentation/verification gaps.

## Findings

### 1. Medium: `StreamCaptureManager` carries a second, unused `captureSqeNum_`, creating two sources of truth

The M1.5 design explicitly says `captureSqeNum_` stays on `Stream` for compatibility, and the live `Stream` API still reads and writes the `Stream` member. But `StreamCaptureManager` also defines its own `captureSqeNum_` plus getter/setter methods, and those methods are unused.

References:
- `src/runtime/feature/src/stream/stream_capture_manager.hpp:32-35`
- `src/runtime/feature/src/stream/stream_capture_manager.hpp:97-99`
- `src/runtime/feature/src/stream/stream.hpp:1084-1092`
- `src/runtime/feature/src/stream/stream.hpp:1481-1482`
- `src/runtime/refactoring_notes/review/M1_milestone_review.md:114-115`

Why this matters:
- Today it is dead state.
- Tomorrow it is an easy maintenance trap: a caller can reasonably use the manager’s `GetCaptureSqeNum()` and silently read a different value from the one the runtime actually uses.
- This is exactly the kind of drift M1 was supposed to reduce.

Review position:
- Either keep `captureSqeNum_` on `Stream` and remove it from the manager entirely, or move ownership fully into the manager and update the wrapper/API consistently.

### 2. Medium: the project documents are not internally reliable enough to serve as milestone evidence

Several active, non-archived documents are materially stale or contradictory.

`architecture.md` is still describing the old P1 world, not this repo:
- It claims `TaskSubmitPipeline`, `StarsSubmitPipeline`, `DcSubmitPipeline`, and `DavidTaskSubmitter` as current key abstractions.
- It claims `Stream` is already at 74 members and `stars_david.cc` is already 204 LOC post-P1.

References:
- `src/runtime/refactoring_notes/architecture.md:3-17`
- `src/runtime/refactoring_notes/architecture.md:19-37`
- `src/runtime/refactoring_notes/architecture.md:39-47`

`extraction_recipe.md` is also stale:
- It still lists `StreamDfxHelper` as both completed and remaining.
- It omits `StreamCaptureManager` from completed work even though `STATUS.md` says M1 is complete.
- Its verification section still shows the obsolete `161/164` numbers for multiple unrelated targets.

References:
- `src/runtime/refactoring_notes/extraction_recipe.md:37-44`
- `src/runtime/refactoring_notes/extraction_recipe.md:46-59`

The existing milestone review is not an independent review artifact; it is a project summary written in an approval tone from the same implementation effort.

Reference:
- `src/runtime/refactoring_notes/review/M1_milestone_review.md:1-6`

Why this matters:
- A milestone review should reduce uncertainty, not force the next reviewer to decide which document is trustworthy.
- Right now the notes folder mixes current-state docs with P1-era architecture claims and self-approval language.

### 3. Medium: focused test coverage is uneven across the M1 extractions

The only new helper-specific unit tests added in M1 are for `StreamDfxHelper`. I do not see corresponding helper-level tests for `StreamTimeline`, `StreamArgRecycleManager`, or `StreamCaptureManager`.

References:
- `tests/ut/runtime/runtime/test/rt_utest_stream_dfx_helper.cc:1`
- `tests/ut/runtime/runtime/test/platform/910B/rt_utest_stream_dfx_helper.cc:1`
- `tests/ut/runtime/runtime/test/platform/910_95/rt_utest_stream_dfx_helper.cc:1`
- `src/runtime/refactoring_notes/STATUS.md:4-5`
- `src/runtime/refactoring_notes/STATUS.md:121-134`

Why this matters:
- M1.1 and M1.2 moved locking and ownership logic.
- M1.5 moved the densest capture/task-group state.
- Broad regression suites and smoke/perf runs are useful, but they are weak at pinning down helper-level invariants and future regressions.

Review position:
- I would expect targeted tests for at least:
  - timeline allocation/release/error cases
  - arg recycle queue create/enqueue/dequeue/destroy behavior
  - capture/task-group state transitions and cascade handoff

### 4. Low: verification reporting is inconsistent across the active notes

The notes disagree on what was actually run and what the counts were.

Examples:
- `STATUS.md` reports `runtime_utest_api_david = 337`, while the review doc reports `356` after the DFX tests were added.
- `extraction_recipe.md` still documents `161/164` for several runtime targets, which does not match the current milestone status tables.
- `build_guide.md` still leaves multiple key target counts as `?`.

References:
- `src/runtime/refactoring_notes/STATUS.md:16-21`
- `src/runtime/refactoring_notes/review/M1_milestone_review.md:530-535`
- `src/runtime/refactoring_notes/extraction_recipe.md:39-42`
- `src/runtime/refactoring_notes/build_guide.md:31-41`

This is not a code bug, but it weakens the claim that M1 is already closed cleanly.

## Commit Review

The code commits are mostly well-scoped:
- `6cf3f225` and `1375cc46` are cleanest.
- `c6ef57a9` keeps the virtual boundary in the right place.
- `29f2187e` is a sensible prerequisite split.
- `6707768c` is the highest-risk commit because the capture/task-group area has the most state and invariants.
- `0c633f8a` improves the situation, but only for the DFX extraction.

The documentation commits after that are not neutral review evidence:
- `1cd1198f` is a milestone summary, not a strict review.
- `1108a0ed` is presentation packaging, not additional validation.

## What I Would Accept As M1 Closure

Minimum bar:
- Remove or reconcile the duplicate `captureSqeNum_` ownership.
- Bring the active notes into one coherent current-state story.
- Add focused tests for the extractions that currently rely only on broad regression coverage.

## Positive Notes

The refactoring style itself is mostly disciplined:
- helper extraction stayed local
- public forwarding preserved the external API
- commit slicing was sensible
- archived P1 material was mostly treated as reference instead of copied blindly

That is a good base. The remaining work is review hardening, not a rewrite.
