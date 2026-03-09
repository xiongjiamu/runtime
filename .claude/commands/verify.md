# Verify — Run Test Suite

Run the existing test suite and confirm zero regressions.

## Steps

1. Build the project:
```bash
cd /home/administrator/runtime_03102026_stream_refactoring
bash build.sh 2>&1 | tail -10
```

2. Run tests (update command after confirming test infrastructure):
```bash
# TBD — verify test target names and commands
# Check tests/ directory and CMakeLists.txt for test targets
# The P1 project used: build_and_test_guide.md for commands
```

3. Compare test count against baseline in `dev_notes/session_state.md`

4. Report:
```
| Suite | Expected | Actual | Status |
|-------|----------|--------|--------|
| TBD   | TBD      | TBD    | TBD    |
```

## First Run Setup

On first use, establish the baseline:
1. Build from clean state
2. Run all tests
3. Record counts in `dev_notes/session_state.md` as baseline
4. Update this skill with the actual build/test commands

## Important

- NEVER modify test files to make them pass
- If tests fail after refactoring, the refactoring is wrong
- Run tests after EVERY commit, not just at the end
