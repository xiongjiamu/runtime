# M1 Re-Review Round 4

Date: 2026-03-11
Scope: latest follow-up changes after prior Codex findings, with emphasis on revised M1 logic (`StreamTimeline`, `StreamArgRecycleManager`, `StreamDfxHelper`) plus the newly updated review/docs/tests.

## Findings

### 1. Medium: `test_strategy.md` still says Timeline and ArgRecycleManager dedicated UT are missing

File refs:
- `src/runtime/refactoring_notes/test_strategy.md:106`
- `src/runtime/refactoring_notes/test_strategy.md:107`
- `src/runtime/refactoring_notes/test_strategy.md:111`
- `src/runtime/refactoring_notes/test_strategy.md:112`
- `src/runtime/refactoring_notes/test_strategy.md:172`
- `src/runtime/refactoring_notes/test_strategy.md:174`
- `src/runtime/refactoring_notes/test_strategy.md:175`

Why this matters:
- The latest tree now includes dedicated UT files for both helpers and wires them into all three relevant CMake targets.
- This doc still marks those tests as `NEEDED`, so the active test strategy contradicts the actual repo state and the newer milestone review.
- Because this document defines gates and coverage expectations, stale status here is review-significant, not cosmetic.

Evidence checked:
- `tests/ut/runtime/runtime/test/rt_utest_stream_timeline.cc`
- `tests/ut/runtime/runtime/test/rt_utest_stream_arg_recycle_manager.cc`
- `tests/ut/runtime/runtime/CMakeLists.txt`
- `tests/ut/runtime/runtime/test/platform/910B/CMakeLists.txt`
- `tests/ut/runtime/runtime/test/platform/910_95/CMakeLists.txt`

### 2. Medium: `STATUS.md` in-scope total is still arithmetically wrong

File ref:
- `src/runtime/refactoring_notes/STATUS.md:21`

Why this matters:
- The listed in-scope suites are `376 + 238 + 498 + 80 = 1192`.
- The doc currently reports `1193`.
- This is small, but it directly undercuts the claim that verification reporting has been cleaned up.

### 3. Medium: `captains_log.md` claims all review findings are resolved, but the active docs still disagree

File refs:
- `src/runtime/refactoring_notes/captains_log.md:270`
- `src/runtime/refactoring_notes/captains_log.md:275`
- `src/runtime/refactoring_notes/captains_log.md:285`

Why this matters:
- The log explicitly says all Codex findings were addressed and the M1 review record is clean.
- That is not yet true while `test_strategy.md`, `STATUS.md`, and some file-path references remain inconsistent.
- This turns a status doc into a source of false closure.

### 4. Low: helper file references still imply nonexistent `.cc` for `StreamCaptureManager`

File refs:
- `src/runtime/refactoring_notes/architecture.md:37`
- `src/runtime/refactoring_notes/extraction_recipe.md:58`

Why this matters:
- Current code has `stream_capture_manager.hpp` but no matching `.cc`.
- These notes still present the helper as `stream_capture_manager.hpp/cc`.
- This is a doc-accuracy defect, not a code blocker.

### 5. Low: `build_guide.md` still carries an older `runtime_utest_api_david` count in the command example block

File ref:
- `src/runtime/refactoring_notes/build_guide.md:22`

Why this matters:
- The table was updated to `356`, but the earlier inline command comment still says `337 tests`.
- That leaves the same document internally inconsistent.

## Code Review Conclusion

I did not find a new production-code bug in the latest follow-up changes.

Code-side status:
- the dead duplicate `captureSqeNum_` in `StreamCaptureManager` is correctly removed
- dedicated Timeline and ArgRecycleManager UT files are present
- those UT files are wired into the common, 910B, and 910_95 runtime test targets

For revised M1 code logic, I still do not have a code blocker.
For the overall review package, I would not call it fully clean yet because the active documents still contain contradictory status and coverage statements.
