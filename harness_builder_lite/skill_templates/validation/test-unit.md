# Skill Template: test-unit
# Pattern: Procedure
# 
# PORTING INSTRUCTIONS:
# 1. Replace ALL {placeholder} variables with project-specific values
#    {test_dir} = where THIS category's tests live (e.g., test/unit/) — each test skill has its own
# 2. Remove sections marked "if applicable" that don't apply
# 3. Add project-specific pitfalls from user interview
# 4. Replace the filter comment in Step 3 with the actual filter flag for your
#    test framework (e.g., --gtest_filter=*$ARGUMENTS* for gtest, -k $ARGUMENTS for pytest)
# 5. Rename to match your project's naming convention
# 6. Save to .claude/commands/{name}.md
#
# This template is NOT ready to use as-is. It must be adapted.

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
# Full suite
{test_command}

# With filter (when $ARGUMENTS provided):
# {test_command} {filter_flag}
```

### Step 4: Verify
- Zero failures — if any fail, **STOP and fix before proceeding**
- Zero leaks (if using sanitizer)
- Count tests run — compare to expected count from TEST_PLAN.md
- Test count should only increase — a decrease means a test was deleted or disabled

### Step 5: Update state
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
| Running without sanitizer (if applicable) | Always use {sanitizer_flag} |
