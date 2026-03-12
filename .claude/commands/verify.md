# Verify — Run Test Suite

Run the full local test suite and confirm zero regressions.

## Arguments

quick — Mode: "quick" (2 key targets), "full" (all 5 in-scope targets), or "helper" (dedicated helper tests only).

## Quick Router

1. **After a small change?** → `quick` (api_david + api_910B)
2. **Before milestone close?** → `full` (all 5 targets)
3. **After writing helper tests?** → `helper` (filter to new test class)

---

## Mode: quick (default)

```bash
# 1. Full build
bash build.sh 2>&1 | tail -5

# 2. Key UT targets (highest coverage of stream changes)
bash tests/build_ut.sh -u runtime -t runtime_utest_api_david 2>&1 | tail -20
bash tests/build_ut.sh -u runtime -t runtime_utest_api_910B 2>&1 | tail -20
```

## Mode: full

```bash
# 1. Full build
bash build.sh 2>&1 | tail -5

# 2. ALL in-scope UT targets (run sequentially, -t accepts one target)
for target in runtime_utest_api_david runtime_utest_api_910B runtime_utest_task_david runtime_utest_task_910B runtime_utest_api_normal; do
    echo "=== $target ==="
    bash tests/build_ut.sh -u runtime -t $target 2>&1 | tail -10
    echo ""
done
```

## Mode: helper

Run only the dedicated helper unit tests (fast feedback loop during test writing):

```bash
# Build the target that contains the helper test
bash tests/build_ut.sh -u runtime -t runtime_utest_api_david 2>&1 | tail -5

# Run with gtest filter for specific helper
# Replace <HelperName> with: DfxHelper, Timeline, ArgRecycle, etc.
./build_ut/tests/ut/runtime/runtime/runtime_utest_api_david --gtest_filter="*<HelperName>*"
./build_ut/tests/ut/runtime/runtime/runtime_utest_api_910B --gtest_filter="*<HelperName>*" 2>/dev/null
./build_ut/tests/ut/runtime/runtime/runtime_utest --gtest_filter="*<HelperName>*" 2>/dev/null
```

---

## Result Reporting

After running, compare against baseline in `STATUS.md`:

```
| Suite | Expected | Actual | Status |
|-------|----------|--------|--------|
| runtime_utest_api_david | 356 | ? | |
| runtime_utest_api_910B | ? | ? | |
| runtime_utest_task_david | 238 | ? | |
| runtime_utest_task_910B | 498 | ? | |
| runtime_utest_api_normal | 80 | ? | |
```

Update `STATUS.md` with any count changes (e.g., new tests added).

## Important

- NEVER modify test files to make them pass
- If tests fail after refactoring, the refactoring is wrong
- Run tests after EVERY commit, not just at the end
- New helper extractions MUST have dedicated UT before the PR closes
- See `refactoring_notes/test_strategy.md` for full coverage requirements
