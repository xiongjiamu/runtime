# WORKFLOW.md Template
#
# PORTING INSTRUCTIONS:
# 1. Replace ALL {placeholder} variables
# 2. Choose Full or Lite cycle based on Step 2d (spec accepted?)
#    - Delete the cycle track that doesn't apply
# 3. Remove sections that don't apply (e.g., PERF-CONFIRM if not perf-critical)
# 4. Adapt skill triggers table to your actual skills
# 5. Adapt memory sync path
#
# This template is NOT ready to use as-is. It must be adapted.

# {project_name} — Workflow

## Implementation Cycle

Every code change follows this cycle. No shortcuts — "just mechanical" is not an exemption.

Two tracks based on whether the project maintains a spec (decided in harness-init Step 2d):

### Full Cycle (projects with spec)

```
SPEC-READ → TEST-READ → FACT-CHECK → SPEC-CORRECT → [DESIGN] → TEST-WRITE (RED) → IMPLEMENT (GREEN) → TEST-RUN → REVIEW → [PERF-CONFIRM] → SPEC-UPDATE
```

1. **SPEC-READ**: Read spec for the area you're changing
2. **TEST-READ**: Read existing tests — tests are the spec
3. **FACT-CHECK**: Does the spec match the code? Does the code match the tests?
4. **SPEC-CORRECT**: Fix spec inconsistencies before coding
5. **DESIGN** (if complex): New subsystem or mechanism with invariants? Write a design doc in `{design}/` BEFORE coding. Captures: invariants, alternatives considered, rationale. Skip for simple changes.
6. **TEST-WRITE (RED)**: Write a failing test that defines the new behavior. If you can't write the test, you don't understand the requirement — go back to SPEC-CORRECT. For refactors: skip (existing tests ARE the spec). For bug fixes: the reproducer IS the RED test.
7. **IMPLEMENT (GREEN)**: Write the code until the RED test passes
8. **TEST-RUN**: Run full test suite — unit first, then integration/system as appropriate
9. **REVIEW**: Invoke `/review recent` — +1 subagent + +2 external, multi-round
10. **PERF-CONFIRM** (if perf-critical): Run `/test-perf`
11. **SPEC-UPDATE**: Update spec to reflect the change

### Lite Cycle (projects without spec)

```
READ → [DESIGN] → TEST-WRITE (RED) → IMPLEMENT (GREEN) → TEST-RUN → REVIEW → [PERF-CONFIRM]
```

1. **READ**: Read existing code and tests for the area you're changing — understand before modifying
2. **DESIGN** (if complex): New subsystem or mechanism with invariants? Write a design doc in `{design}/` BEFORE coding. Skip for simple changes.
3. **TEST-WRITE (RED)**: Write a failing test that defines the new behavior. For refactors: skip (existing tests ARE the spec). For bug fixes: the reproducer IS the RED test.
4. **IMPLEMENT (GREEN)**: Write the code until the RED test passes
5. **TEST-RUN**: Run full test suite — unit first, then integration/system as appropriate
6. **REVIEW**: Invoke `/review recent` — +1 subagent + +2 external, multi-round
7. **PERF-CONFIRM** (if perf-critical): Run `/test-perf`

### Principles

1. **Understanding > Speed** — Read and understand before changing
2. **Tests are the spec** — Don't weaken or remove existing tests to make code pass. Write NEW tests for new behavior (TEST-WRITE).
3. **No errors left behind** — ALL warnings, diagnostics, and test failures fixed
4. **Multi-round by default** — Reviews and audits loop until 0 new findings or 5 rounds
5. **Save everything** — Not written to file = never happened

## Skill Triggers

| Trigger | Invoke |
|---------|--------|
| Session start / compaction | `/resume` |
| Source files edited | `/test unit` |
| Feature/milestone complete | `/review <scope>` |
| Docs may be stale | `/sync-docs [mode]` |
| Session start / milestone close | `/optimize-harness quick\|full` |
{add project-specific skill triggers here}

## REVIEW Protocol

**REVIEW = automatic after TEST-RUN.** Invoke `/review recent`. Multi-round until clean.

| Who | What | How |
|-----|------|-----|
| +1 (Self) | Self-review via subagent | Agent tool with fresh context + reviewer role |
| +2 (External) | External code review | {codex review / gemini / second AI / human} |

**Fallback**: If external tool unavailable, spawn a second subagent as +2.
Both +1 and +2 must pass before proceeding.

## PERF-CONFIRM (if performance-critical)

After any change to performance-critical source:
1. Run performance benchmark (`/test-perf`)
2. Compare against baseline (in TEST_PLAN.md)
3. If regression: investigate with `/perf-diagnose`, fix, re-benchmark

## Project Planning

See `.claude/workflow/planning.md` for milestone lifecycle and closing checklist.

## Hook Enforcement

See `.claude/workflow/hooks-detail.md` for hook behavior documentation.

**Hook bypass (`core.hooksPath=/dev/null`) is a last resort, not a convenience.**
Legitimate bypass: a block caused by unrelated state from a prior session (e.g., stale
truth files from a parked investigation). NOT legitimate: "it's just docs" / "it's a
small change" / "the review requirement is a false positive." Deliverable changes
(CLAUDE.md, WORKFLOW.md, PROJECT.md, harness files) ALWAYS require `/review` before
commit — no size exemption. If the commit gate blocks on review, run `/review`, don't
bypass the gate. The gate is the verification loop; bypassing it defeats the purpose.

## Memory Sync Rule

When Tier 0/1 memory files are updated, keep repo and auto-memory in sync:
- If your platform has auto-memory: it's source of truth → sync to repo `{memory}/`
- If not: repo `{memory}/` is the sole source of truth
Repo copy is always available for other agents (reviewer, auditor) and version control.
