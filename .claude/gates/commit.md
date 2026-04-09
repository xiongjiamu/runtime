# Gate 8: Pre-Commit Checklist

Triggered when `git commit` is about to run.

## Checklist

### Tests
- [ ] `/test-unit` completed after the latest source edit
- [ ] Relevant runtime unit-test scope passed
- [ ] No unexplained test target removal or regression

### Review
- [ ] `/review recent` completed
- [ ] Findings triaged and fixed, deferred, or explicitly justified
- [ ] Re-review run after non-trivial follow-up fixes

### Hygiene
- [ ] No build artifacts or temporary debug code staged
- [ ] No secrets or generated dependency payloads staged accidentally
- [ ] Commit message explains why the change exists

## Hook Enforcement

The commit gate is enforced by `.githooks/pre-commit`. If the hook blocks, fix the underlying prerequisite instead of bypassing it.
