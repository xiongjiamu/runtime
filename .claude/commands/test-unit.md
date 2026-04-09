---
description: "Run local unit validation for the runtime repo."
---
# Test Unit — Local Unit Tests

Build and run local unit tests.

## Arguments
$ARGUMENTS — Optional module filter matching `tests/build_ut.sh --ut=<module>`

## Instructions

### Step 1: Read test plan
Read `tests/ut/TEST_PLAN.md`.

### Step 2: Build
```bash
bash build.sh --cann_3rd_lib_path=third_party
```

### Step 3: Run
```bash
# Runtime-focused safety net
bash tests/build_ut.sh --ut=runtime -c --cann_3rd_lib_path=third_party

# Full suite when broader validation is needed
bash tests/build_ut.sh --ut=full -c --cann_3rd_lib_path=third_party

# With filter
bash tests/build_ut.sh --ut=$ARGUMENTS -c --cann_3rd_lib_path=third_party
```

### Step 4: Verify
- Zero failures
- Command scope matches the change risk
- If the touched area is broader than runtime, widen from `runtime` to `full`

### Step 5: Update state
If test inventory assumptions changed, update:
- `tests/ut/TEST_PLAN.md`
- `dev_notes/session_state.md`

## Pitfalls
| Pitfall | Fix |
|---------|-----|
| Running narrow tests for broad changes | Escalate to `--ut=full` when the diff crosses subsystem boundaries |
| Skipping the test plan | Read `tests/ut/TEST_PLAN.md` first |
| Treating build-only as sufficient | Unit validation is the gate for this trial |
