# Gate Template: test-audit
#
# PORTING INSTRUCTIONS:
# 1. Adapt test categories for your project
# 2. Set appropriate audit scope
#
# This template is NOT ready to use as-is. It must be adapted.

# Gate 6: Test Audit Required

Triggered when:
- Test code has been modified
- Remote/integration tests have run (output needs validation)

## Action Required

Run `/test-audit` with the appropriate mode:
- `review` — if test code was modified (review test quality)
- `logs` — if remote tests ran (validate execution output)
- `full` — if both apply

## Why This Gate Exists

The agent that WROTE the tests cannot objectively assess their quality.
Tests with weak assertions, wrong expected values, or missing edge cases
pass silently — a false sense of security. Independent audit catches:
- Tests that pass for the wrong reason
- Missing assertions (test "passes" by not crashing)
- Incorrect expected values copied from buggy output
- Coverage gaps in documented behavior

## Isolation Requirement

ALL audit work MUST run via isolated subagent or separate session.
The main agent must NOT audit its own test code inline.
