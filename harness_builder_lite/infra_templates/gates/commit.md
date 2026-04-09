# Gate Template: commit
#
# PORTING INSTRUCTIONS:
# 1. Replace {placeholder} variables with project-specific values
# 2. Remove checklist items that don't apply (e.g., perf if not perf-critical)
# 3. Add project-specific commit hygiene rules
#
# This template is NOT ready to use as-is. It must be adapted.

# Gate 8: Pre-Commit Checklist

Triggered when `git commit` is about to run. Blocks commit if prerequisites unmet.

## Checklist

Before committing, verify ALL applicable items:

### Tests
- [ ] Unit tests pass (`/test unit`)
- [ ] Integration/smoke tests pass (if source files changed)
- [ ] No test regressions introduced

### Review
- [ ] `/review recent` completed — +1 subagent + +2 external
- [ ] All findings triaged (fixed, acknowledged, or deferred with note)
- [ ] Non-trivial fixes re-reviewed (multi-round)

### Performance (if applicable)
- [ ] `/test-perf confirm` passed (if performance-critical source changed)
- [ ] No regression beyond threshold

### Audit (if applicable)
- [ ] `/test-audit` completed (if test code was modified or remote tests ran)
- [ ] All audit findings addressed

### Hygiene
- [ ] No secrets (.env, credentials, API keys) in staged files
- [ ] No build artifacts or large binaries staged
- [ ] No debug flags or temporary code left in
- [ ] Commit message describes WHY, not just WHAT

## Hook Enforcement

This gate is enforced by the commit-gate hook. On platforms without hooks,
the developer agent must self-enforce this checklist before every commit.

**Hook bypass is a last resort.** If the commit gate blocks, fix the underlying
issue — don't bypass the gate. Deliverable changes (CLAUDE.md, WORKFLOW.md,
harness files) always require review before commit, regardless of size.
