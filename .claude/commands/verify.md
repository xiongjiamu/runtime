# Verify — Run Test Suite

Run the existing test suite and confirm zero regressions.

## Steps

1. Build the project:
```bash
cd /home/administrator/runtime_03102026_stream_refactoring
bash build.sh 2>&1 | tail -20
```

2. Run tests (update command after confirming test infrastructure):
```bash
# From P1 — verify these still work:
bash tests/build_ut.sh -u
./output/runtime_utest
./output/runtime_utest_api_david
```

3. Compare test count against baseline in `src/runtime/refactoring_notes/STATUS.md`

4. Report:
```
| Suite | Expected | Actual | Status |
|-------|----------|--------|--------|
```

5. Update `refactoring_notes/STATUS.md` with results

## First Run Setup

On first use, establish the baseline:
1. Build from clean state
2. Run all tests
3. Record counts in `refactoring_notes/STATUS.md` as baseline
4. Update this skill with the actual build/test commands

## Important

- NEVER modify test files to make them pass
- If tests fail after refactoring, the refactoring is wrong
- Run tests after EVERY commit, not just at the end
