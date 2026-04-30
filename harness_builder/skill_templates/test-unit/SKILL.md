<!--
Skill Template: test-unit
Pattern: Procedure

PORTING INSTRUCTIONS:
1. Replace ALL {placeholder} variables with project-specific values
   {test_dir} = where THIS category's tests live (e.g., test/unit/) — each test skill has its own
2. Remove sections marked "if applicable" that don't apply
3. Add project-specific pitfalls from user interview
4. Replace the filter comment in Step 3 with the actual filter flag for your
   test framework (e.g., --gtest_filter=*$ARGUMENTS* for gtest, -k $ARGUMENTS for pytest)
5. Keep the Step 5 state-marker command, adapting only the path to the selected
   native helper directory for this platform. Keep
   --command, --evidence, WORKFLOW_STATE_PATH, UNIT_TEST_COMMAND_RE, and
   UNIT_TEST_EVIDENCE_PASS_RE; a bare timestamp marker or unchecked log path is
   not enough.
6. Configure the native commit gate wrapper with the same
   UNIT_TEST_COMMAND_RE/UNIT_TEST_EVIDENCE_PASS_RE and optional
   UNIT_TEST_EVIDENCE_FAIL_RE values so commit-time evaluation revalidates the
   evidence log body too.
7. Rename to match your project's naming convention
8. Save to the selected native procedure directory.

This template is NOT ready to use as-is. It must be adapted.
-->

---
description: "Run local unit tests. Fast gate — runs before any other validation."
---
# Test Unit — Local Unit Tests

Build and run local unit tests.

## Arguments
$ARGUMENTS — Optional filter (e.g., `TestName` to run specific tests)

## Instructions

### Step 1: Read test plan
Read `{test_dir}/TEST_PLAN.md` §Test Inventory for expected test count.

### Step 2: Build
```bash
{build_command}
```

### Step 3: Run
```bash
mkdir -p "{dev_notes}/test_runs"
TEST_EVIDENCE="{dev_notes}/test_runs/unit-$(date -u +%Y%m%dT%H%M%SZ).log"

# Full suite
{test_command} > "$TEST_EVIDENCE" 2>&1
TEST_STATUS=$?
cat "$TEST_EVIDENCE"
if [ "$TEST_STATUS" -ne 0 ]; then exit "$TEST_STATUS"; fi

# With filter (when $ARGUMENTS provided):
# {test_command} {filter_flag} > "$TEST_EVIDENCE" 2>&1
# TEST_STATUS=$?
# cat "$TEST_EVIDENCE"
# if [ "$TEST_STATUS" -ne 0 ]; then exit "$TEST_STATUS"; fi
```

### Step 4: Verify
- Zero failures — if any fail, **STOP and fix before proceeding**
- Zero leaks (if using sanitizer)
- Count tests run — compare to expected count from TEST_PLAN.md
- Test count should only increase — a decrease means a test was deleted or disabled

### Step 5: Mark successful test evidence
Only after Step 3 exits successfully and Step 4 verifies the result:

```bash
UNIT_TEST_COMMAND_RE="{unit_test_command_regex}" \
UNIT_TEST_EVIDENCE_PASS_RE="{unit_test_pass_regex}" \
WORKFLOW_STATE_PATH="{workflow_state_path}" \
node "{native_helper_dir}/mark-test-pass.cjs" unit \
  --command "{test_command}" \
  --evidence "$TEST_EVIDENCE"
```

If the test runner has explicit failure markers, add
`UNIT_TEST_EVIDENCE_FAIL_RE="{unit_test_fail_regex}"` to the marker command.

This explicit marker is the primary workflow-state update path. Do not rely on
the Skill invocation itself to clear test debt — the Skill event only proves the
procedure was loaded, not that tests ran or passed.
The marker must validate both the command string and the evidence log body
before stamping authoritative unit-test state, and it records a sha256 binding
for the evidence body.
The native commit gate must use the same validators to re-read the evidence log
and verify the sha256 binding at commit time; otherwise a manually edited
workflow state could point at a different local log.

### Step 6: Update test inventory state
If test count changed, update both:
- `{test_dir}/TEST_PLAN.md` §Test Inventory count
- `{dev_notes}/session_state.md` §Test Counts

## Pitfalls
| Pitfall | Fix |
|---------|-----|
| Skipping test plan read | Step 1 — TEST_PLAN.md is the source of truth for expected counts |
| Stale build | Always rebuild before testing |
| Test count decreased | A test was deleted or disabled — investigate |
| Proceeding after failure | Fix all failures before any other work |
{| Running without sanitizer | Always use the sanitizer flag configured for this project (e.g., `-fsanitize=address` for C/C++; see your project's build docs). Delete this row if the project has no sanitizer. |}
