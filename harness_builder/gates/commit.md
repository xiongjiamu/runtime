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
- [ ] Unit tests pass (`/test-unit`)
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

This gate is enforced by the native commit gate. For Git projects, install both
`pre-commit` and `prepare-commit-msg` entrypoints and route them to the same
gate runner; `git commit --no-verify` skips `pre-commit` but not
`prepare-commit-msg`. On platforms without hooks or an equivalent native/CI
submission boundary, the developer agent must self-enforce this checklist
before every commit and document that trust boundary in the procedure manifest.

Local Git hooks are not a hostile-local-actor boundary. They cannot run if the
actor overrides `core.hooksPath`, rewrites hook configuration, deletes hooks, or
uses a commit path that does not invoke the repo hooks. Those actions are
policy violations for the agent. Projects that need mechanical enforcement
against that threat model must use protected branches, required CI, server-side
hooks, or a proven platform runtime/tool hook that blocks the dangerous command
before Git runs.

**Bypass is a last resort, and not casual.** If the gate blocks, fix the
underlying issue. The only legitimate skip is the active bypass path listed in
the native procedure manifest. If `/bypass-gate` is active, it must be a
one-shot file-based token, scope-bound to the current staged tree, expiring in
2 hours, and consumed by the next blocked commit. If bypass is omitted or
status-only, there is no active bypass procedure. The agent is NEVER authorized
to mint a token on its own; the user must explicitly say to skip a SPECIFIC
gate. Deliverable changes (resident rules, WORKFLOW.md, harness files) always
require review before commit, regardless of size.

## Optional: Content-Addressed Proofs

For projects where review/test gates have been bypassed by mechanical-pass
loopholes (timestamp tampering, command-shape regex evasion, "I ran the test"
without evidence), upgrade the gate from observation-based to **content-addressed**.

A skill (`/review`, `/test-unit`) emits a proof file
`.claude/proofs/<staged-tree-sha>-<kind>.json` when it completes cleanly.
The commit gate checks proof existence by `(staged-tree, kind)`. Stage more
changes → tree changes → proof key no longer matches → gate blocks
automatically. No timestamp reasoning, no regex.

Layered enforcement is required: platform tool hooks, when present and proven,
fire before `git commit -a` rebinds the staged tree, while the local commit
check lives in a real `{native_harness_root}/git-hooks/pre-commit` plus
`{native_harness_root}/git-hooks/prepare-commit-msg` wired via `core.hooksPath`.

See `design_notes/content_addressed_proofs.md` for full design, scope-binding
rules, lifecycle, and the rollout posture (per-skill incremental adoption).
This is optional infrastructure — adopt it when observation-based enforcement
starts losing arms races with mechanical bypass paths.
