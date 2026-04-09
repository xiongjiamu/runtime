# Skill Template: test-audit
# Pattern: Maintenance
# 
# PORTING INSTRUCTIONS:
# 1. Replace ALL {placeholder} variables with project-specific values
#    {test_dirs} = map of category → directory (e.g., unit: test/unit/, perf: test/perf/)
#    This skill audits ACROSS categories — it needs all test directories, not just one
# 2. Remove sections marked "if applicable" that don't apply
# 3. Add project-specific pitfalls from user interview
# 4. Rename to match your project's naming convention
# 5. Save to .claude/commands/{name}.md
#
# This template is NOT ready to use as-is. It must be adapted.

---
description: "Test quality, coverage, and log validation. All audit work via isolated subagent."
---
# Test Audit — Test Quality, Coverage, and Log Validation

Comprehensive test auditor that validates test quality (are tests valid?), coverage
(are there gaps?), and execution integrity (were tests actually run correctly?).

## Test Directories
{Map each category to its directory and TEST_PLAN.md:}
| Category | Directory | Test Plan |
|----------|-----------|-----------|
| unit | {test_dir_unit} | {test_dir_unit}/TEST_PLAN.md |
{| integration | {test_dir_integration} | {test_dir_integration}/TEST_PLAN.md |}
{| perf | {test_dir_perf} | {test_dir_perf}/TEST_PLAN.md |}
{| system | {test_dir_system} | {test_dir_system}/TEST_PLAN.md |}

## CRITICAL: Two-Pass Audit (+1 Main Agent, +2 Subagent)

**+1 (main agent)**: Quick structural scan — log headers, completion status, freshness.
This is a checklist, not analysis. The main agent checks that logs exist and have the
right shape, but does NOT form opinions about test correctness.

**+2 (subagent — MANDATORY)**: Deep analysis MUST run via isolated subagent/session.
The main agent wrote the tests — it cannot objectively assess whether test output
demonstrates the behavior the test claims to verify.

Subagent receives:
- Test files under audit
- The category's TEST_PLAN.md
- Domain context: `{spec}/` relevant sections (so it can judge behavioral correctness)

## Arguments
$ARGUMENTS — Mode. One of:
- `review [category]` — Review test code + test plan quality
- `coverage` — Analyze test coverage gaps across all categories
- `logs [category]` — Validate test execution output (if remote tests)
- `full` — All three modes

## Modes

### Review — Test Code Quality
Read the category's TEST_PLAN.md first. For each test file, audit against:
- **Validity**: Does the test test what its name claims? Could a buggy implementation pass?
- **Assertions**: Checking the RIGHT thing (not just "did it not crash")?
- **Coverage**: Error paths, boundary conditions, resource cleanup?
- **Plan accuracy**: Do TEST_PLAN.md counts match actual files?

### Coverage — Gap Analysis
Build a matrix: feature/API (from `{spec}/`) × test categories → tested/untested.
Prioritize: P0 = used in production but untested, P1 = error paths, P2 = untested APIs.

### Logs — Execution Integrity (if remote tests)
For each log: metadata header present? Completion line? Clean exit? Timestamp current?

## Output Format
| ID | Severity | File:Lines | Finding | Suggestion |
Severity: bug (lets bugs through), gap (missing coverage), plan (inaccurate doc), style

## Triage
| Action | When |
|--------|------|
| Fix now | Wrong assertion, incorrect expected value |
| Add test | Coverage gap for documented behavior |
| Update plan | TEST_PLAN.md inaccuracy |
| Acknowledge | Valid concern but acceptable tradeoff |

## Pitfalls
| Pitfall | Fix |
|---------|-----|
| Auditing inline instead of via subagent | Main agent wrote the tests — it CANNOT audit its own work |
| Subagent without domain context | Pass {spec}/ sections so it can judge behavioral correctness |
| Trusting test names without reading assertions | Read the actual assertion, not just the test function name |
| Accepting "it doesn't crash" as valid | Tests must verify behavior, not just survival |
| Stale TEST_PLAN.md counts | Always recount from source files |
