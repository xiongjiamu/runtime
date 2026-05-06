---
description: "Run relevant Runtime UT and stamp authoritative test evidence."
---

# Test Unit

## Read First

- `tests/ut/TEST_PLAN.md`
- `tests/build_ut.sh`
- Relevant module `CMakeLists.txt`

## Default Command

```bash
mkdir -p dev_notes/test_runs
TEST_EVIDENCE="dev_notes/test_runs/unit-$(date -u +%Y%m%dT%H%M%SZ).log"
THIRD_PARTY_PATH="${CANN_3RD_LIB_PATH:-output/third_party}"
TEST_COMMAND="bash tests/build_ut.sh --ut=acl --target=ascendcl_utest -c --cann_3rd_lib_path=${THIRD_PARTY_PATH}"

eval "$TEST_COMMAND" > "$TEST_EVIDENCE" 2>&1
TEST_STATUS=$?
cat "$TEST_EVIDENCE"
if [ "$TEST_STATUS" -ne 0 ]; then exit "$TEST_STATUS"; fi
```

Adapt `--ut`, `--target`, and `CANN_3RD_LIB_PATH` to the changed module and local dependency location. Do not weaken or skip tests to satisfy the gate.

## Mark Evidence

Only after the selected UT command exits 0 and the log proves success:

```bash
UNIT_TEST_COMMAND_RE='^bash tests/build_ut\.sh .+' \
UNIT_TEST_EVIDENCE_PASS_RE='(\[\s*PASSED\s*\]\s*[0-9]+\s+tests\.|100% tests passed|Execution complete: total=[0-9]+, failed=0|ut finished)' \
UNIT_TEST_EVIDENCE_FAIL_RE='(^\[\s*FAILED\s*\]|[1-9][0-9]* tests failed|The following tests FAILED)' \
WORKFLOW_STATE_PATH=".codex/workflow_state.json" \
node ".codex/git-hooks/mark-test-pass.cjs" unit \
  --command "$TEST_COMMAND" \
  --evidence "$TEST_EVIDENCE"
```

Stage `.codex/workflow_state.json` and the evidence log only when they belong in the commit. The native commit gate revalidates the evidence body and sha256 binding.

## Pitfalls

| Pitfall | Fix |
|---------|-----|
| Guessing UT module names | Read `tests/build_ut.sh` `ut_path_map` |
| Missing third-party path | Use repo `output/third_party`, downloaded `third_party`, or the configured CANN dependency path |
| Marking evidence from chat only | Always use a repo-local log file |
| Treating helper plumbing as product test evidence | Helper checks may verify wiring but do not replace a real module UT run |
