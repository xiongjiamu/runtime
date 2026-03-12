# M1 Strict Review Round 2

Date: 2026-03-11

Scoped M1 for this round:
- `6cf3f225` M1.1 `StreamTimeline`
- `c6ef57a9` M1.2 `StreamArgRecycleManager`
- `1375cc46` M1.3 `StreamDfxHelper`

Context reviewed for this pass:
- Current implementation of the three helpers and their wiring in `Stream` and `DavidStream`
- Broader runtime flow in `Runtime`, `Context`, `Device`, `Engine`, `Task`, and `StreamSqCqManage`
- Active project documents outside `archived/`
- Existing UT and integration coverage touching timeline, arg recycle, and DFX paths

## Findings

### 1. Medium: the active docs still define M1 more broadly than the reviewed code scope, so the milestone boundary is not stable

Your clarification for this round is that `StreamCaptureManager` is not part of M1. The active notes do not reflect that. They still describe M1 as five PRs ending in capture extraction and milestone completion.

References:
- `src/runtime/refactoring_notes/STATUS.md:4`
- `src/runtime/refactoring_notes/STATUS.md:72-77`
- `src/runtime/refactoring_notes/PLAN.md:150-157`
- `src/runtime/refactoring_notes/captains_log.md:206-225`
- `src/runtime/refactoring_notes/review/M1_milestone_review.md:121-125`

Why this matters:
- Review scope drift is a real review defect.
- If the milestone boundary is unclear, “M1 complete” is not a reliable statement.
- Future reviewers will re-open the same argument unless the notes are normalized.

Review position:
- Before calling revised M1 closed, the active notes need one explicit scope statement saying whether M1 ends at M1.3 or M1.5.

### 2. Medium: `architecture.md` is still a P1-era architecture note presented as current-state documentation

After reading the runtime subsystem directly, this file is clearly not a current map of this repo. It describes abstractions and file organization from the prior project state and mixes them with current helper extractions.

References:
- `src/runtime/refactoring_notes/architecture.md:3-17`
- `src/runtime/refactoring_notes/architecture.md:19-31`
- `src/runtime/refactoring_notes/architecture.md:35-47`

Why this matters:
- This file is in the active notes root, not under `archived/`.
- A new reviewer using it as orientation will build the wrong mental model before reading code.
- That increases review error rate and makes later reviews slower.

### 3. Low: timeline extraction still has only thin, indirect test coverage compared with the other two scoped M1 changes

`StreamArgRecycleManager` does have existing direct tests through `Stream` and David-path UTs. `StreamDfxHelper` has dedicated new tests. `StreamTimeline` appears to have only very light direct probing in `rt_utest_stream.cc`, mostly through one private-state access path and indirect event/perf coverage.

References:
- `tests/ut/runtime/runtime/test/rt_utest_stream.cc:1988-1989`
- `tests/ut/runtime/runtime/test/rt_utest_stream.cc:1642-1723`
- `tests/ut/runtime/runtime/test/platform/910_95/rt_utest_arg_manage_david.cc:314-320`
- `tests/ut/runtime/runtime/test/rt_utest_stream_dfx_helper.cc:1`

Why this matters:
- Timeline owns allocation, base translation, offset leasing, release validation, and teardown.
- That logic is isolated now, which is good, but isolation also makes it cheap to test directly.
- Right now the coverage emphasis is asymmetric.

Review position:
- This is not a demonstrated bug.
- It is a review gap that lowers confidence versus M1.2 and M1.3.

### 4. Low: verification reporting across the notes is still inconsistent enough to weaken the milestone record

The active notes disagree on counts and completion framing.

References:
- `src/runtime/refactoring_notes/STATUS.md:16-21`
- `src/runtime/refactoring_notes/extraction_recipe.md:37-44`
- `src/runtime/refactoring_notes/extraction_recipe.md:46-59`
- `src/runtime/refactoring_notes/build_guide.md:31-41`
- `src/runtime/refactoring_notes/review/M1_milestone_review.md:530-535`

Examples:
- `STATUS.md` and the milestone review disagree on post-DFX UT counts.
- `extraction_recipe.md` is stale enough to list `StreamDfxHelper` as both done and remaining.
- `build_guide.md` still leaves several key targets unspecified.

## Code Review Result For Revised M1

I did not find a concrete semantic regression in the scoped code changes themselves.

What I checked:
- timeline forwarding vs pre-extraction implementation
- arg-recycle queue locking and David override behavior
- DFX helper extraction vs prior tag/profiling logic
- destructor/reset wiring around the moved DFX state
- surrounding runtime flow to confirm these helpers stay off the main ownership boundaries used by `Runtime`, `Context`, `Device`, and `Engine`

What stands out positively:
- `StreamTimeline` is a faithful extraction with the same external behavior shape.
- `StreamArgRecycleManager` keeps the virtual boundary on `Stream`/`DavidStream`, which is the correct choice for this hierarchy.
- `StreamDfxHelper` is the cleanest extraction of the three and has the best focused test support.

Residual risk:
- The repo’s written record of M1 is less trustworthy than the code.

## Bottom Line

For revised M1 as `M1.1` through `M1.3`:
- No concrete code bug found in this review round.
- Main findings are documentation/scope reliability and one test-depth gap on timeline.

I would describe revised M1 as:
- code acceptable
- review record not yet clean
