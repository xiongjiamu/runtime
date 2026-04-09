# Starter Template: Test Plan
#
# Used by harness-init.md Step 6a when creating test skills.
# One TEST_PLAN.md per test category (unit, integration, perf, etc.).
# Replace ALL {placeholder} variables with project-specific values.
# The test skill reads this file — not hardcoded test lists (Directive 12).

# Test Plan — {category}

## Test Inventory
| Test | Source File | What It Tests |
|------|-----------|---------------|
<!-- Add rows as tests are written -->

**Count**: 0 (update as tests are added)

## Prerequisites
- Build: `{build_command}`
<!-- Add: deploy steps, data files, environment setup if needed -->

## How to Run
```bash
# Full suite
{test_command}

# Single test (filter)
{test_command} {filter_flag}
```

## Acceptance Criteria
- All tests pass
- Zero leaks (if using sanitizer)
- Test count matches §Test Inventory above
<!-- Add: perf thresholds, coverage targets if applicable -->

## Baselines (if perf category)
<!-- | Workload | Metric | Baseline | Threshold | Last Updated |
|----------|--------|----------|-----------|-------------|
-->

## Adding a New Test
1. Write the test in `{test_dir}/`
2. Add a row to §Test Inventory above
3. Update count
4. Run full suite to verify no regressions
5. Update `{dev_notes}/session_state.md` §Test Counts
