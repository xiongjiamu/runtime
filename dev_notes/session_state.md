# Runtime Session State

## Current

- Milestone: M0 harness foundation.
- Phase: Codex harness activation complete.
- Platform: Codex native surface.
- Workflow cycle: full.
- Memory mode: REPO-ONLY.
- Enforcement: `.codex/git-hooks/` with native git gate.

## Test Counts

- UT inventory is documented in `tests/ut/TEST_PLAN.md`.
- Last authoritative passing test evidence: `dev_notes/test_runs/unit-20260506T033011Z.log`, stamped in `.codex/workflow_state.json`.
- Latest Runtime UT command: `bash tests/build_ut.sh --ut=acl --target=ascendcl_utest -c --cann_3rd_lib_path=/mnt/workspace/gitCode/cann/runtime2/output/third_party`.
- Latest Runtime UT result: passed, 1011 GoogleTest cases total, line coverage 84.2%.

## Next

- Run `/review <scope>` and `/commit` before publishing staged verification-relevant changes.
