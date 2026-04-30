# Native Git Gate Template

Use this scaffold on platforms where commit enforcement must be repo-native
instead of assistant-hook-native: Codex, OpenCode, Cursor/Windsurf, Aider,
plain prompt, API agents, and CI wrappers.

## Files

| File | Target | Purpose |
|------|--------|---------|
| `run-commit-gate` | `{native_harness_root}/git-hooks/run-commit-gate` | Shared native gate runner and environment configuration |
| `pre-commit` | `{native_harness_root}/git-hooks/pre-commit` | Normal Git commit hook wrapper |
| `prepare-commit-msg` | `{native_harness_root}/git-hooks/prepare-commit-msg` | `--no-verify` resistant hook wrapper; Git does not skip this hook for `git commit --no-verify` |
| `evaluate-commit-state.cjs` | `{native_harness_root}/git-hooks/evaluate-commit-state.cjs` | Platform-neutral evaluator |
| `check-memory-integrity.cjs` | `{native_harness_root}/git-hooks/check-memory-integrity.cjs` or equivalent helper path | Memory retrieval/link integrity evaluator |
| `mark-test-pass.cjs` | `{native_harness_root}/git-hooks/mark-test-pass.cjs` | Explicit test evidence marker |
| `mark-review-pass.cjs` | `{native_harness_root}/git-hooks/mark-review-pass.cjs` | Explicit self/external review marker |
| `recalculate-state.cjs` | `{native_harness_root}/git-hooks/recalculate-state.cjs` | Recompute pending test/review debt for resume/procedure use |
| `set-workflow-mode.cjs` | `{native_harness_root}/git-hooks/set-workflow-mode.cjs` | Pause/activate workflow enforcement mode on explicit user request |

## Install

1. Copy all files to the selected native git-hook directory.
2. Edit `run-commit-gate` so `WORKFLOW_STATE_PATH` points at the selected native
   workflow state file, for example `.codex/workflow_state.json` or
   `.opencode/workflow_state.json`. This is mandatory: helper scripts fail
   without `WORKFLOW_STATE_PATH`, and `.harness/` is not a valid fallback unless
   the user explicitly selected `.harness` as the target's native root.
3. Optionally set `GATE_RELEVANT_PATH_RE` in `run-commit-gate` to match
   the project layout. Keep
   source, tests, build manifests, resident rules, procedure directories,
   procedure manifests such as `.codex/COMMANDS.md` or
   `.opencode/COMMANDS.md`, enforcement hooks/gates including native
   `git-hooks/`, memory-system references, docs/spec/design/memory files that
   define behavior, and platform settings in scope.
   Do not include generated evidence artifacts in this scope. The scaffold
   excludes the configured workflow state path, generated evidence subtrees
   under `dev_notes/`, and common native evidence dirs with
   `GATE_EVIDENCE_PATH_RE`
   (`dev_notes/test_runs/`, `dev_notes/review_evidence/`, native
   `proofs/`, etc.) so test logs and review reports do not make themselves
   newer than the test/review proof they record. If the target uses different
   evidence dirs, configure `GATE_EVIDENCE_PATH_RE` rather than dropping product
   or harness trust surfaces from `GATE_RELEVANT_PATH_RE`.
4. Set `UNIT_TEST_COMMAND_RE` and `UNIT_TEST_EVIDENCE_PASS_RE` in
   `run-commit-gate` to the same validators used by the native test
   procedure. Add `UNIT_TEST_EVIDENCE_FAIL_RE` when the test runner has known
   failure markers. The commit evaluator revalidates the unit evidence log body
   at commit time; it must not trust a timestamp or unchecked evidence path.
5. Set `MEMORY_INTEGRITY_CMD` to the native memory integrity helper when the
   project has repo memory, for example:
   `MEMORY_INTEGRITY_CMD="MEMORY_INTEGRITY_SOURCE=index node .codex/git-hooks/check-memory-integrity.cjs"`.
   Keep `MEMORY_RELEVANT_PATH_RE` in the same wrapper aligned with the project's
   memory and resident-rule surfaces, including `memory_system.md`, native
   `git-hooks/`, and native procedure manifests that route memory commands.
   Commit-time memory checks must read staged/index files, not unstaged worktree
   files.
   The helper default-allowlists starter support-only files
   `memory/README.md`, `memory/feedback_template.md`, and
   `memory/gotchas_archive.md`; add project-specific support files through
   `MEMORY_SUPPORT_FILES`.
6. If `/bypass-gate` is active, set `BYPASS_ACTIVE_DIR` and
   `BYPASS_CONSUMED_DIR`, and set `ENABLE_BYPASS_TOKENS=1` in the wrapper;
   otherwise the wrapper unsets inherited bypass env vars and the bypass
   procedure must be omitted or status-only.
7. Run
   `chmod +x {native_harness_root}/git-hooks/pre-commit {native_harness_root}/git-hooks/prepare-commit-msg {native_harness_root}/git-hooks/run-commit-gate`.
8. Wire Git with `git config core.hooksPath {native_harness_root}/git-hooks`,
   unless the repo already has a hook path. If it does, chain rather than
   overwrite. The chain must preserve both `pre-commit` and
   `prepare-commit-msg`; otherwise `git commit --no-verify` can bypass the
   normal pre-commit hook.
9. Call `mark-test-pass.cjs unit --command ... --evidence ...` from the native
   test procedure after the test command exits 0. Configure
   `UNIT_TEST_COMMAND_RE` and `UNIT_TEST_EVIDENCE_PASS_RE` for the project; the
   helper fails closed for unit evidence without them. Add
   `UNIT_TEST_EVIDENCE_FAIL_RE` when the test runner has known failure markers
   that should reject otherwise ambiguous logs. The helper stores
   `last_unit_test_evidence_sha256`; this lets the commit gate validate local,
   normally-untracked test logs without requiring test output to be committed.
10. Before external review, capture the staged verification-relevant review
   scope with the configured wrapper and pass that scope to the external review
   marker: `{native_harness_root}/git-hooks/pre-commit --print-review-scope`.
   Then call `mark-review-pass.cjs self --reviewer ... --evidence ...` from the
   native self-review procedure, and `mark-review-pass.cjs external --reviewer
   ... --source human|external-tool|fresh-agent|ci-review --evidence ...
   --tree "$REVIEW_SCOPE" --verdict clean` from the external-review
   wrapper/procedure. Do not stamp external review when the review was
   unavailable, fallback-only, limited, or same-context.
   Use `external-tool` only for a real separate review tool. Its evidence must
   be a report URL or an evidence file with tool command/run metadata; the
   author's own diff/test/lint summary is not external-tool proof.
   If review evidence is a repo-local path, stage the evidence files and
   workflow state before commit; the evaluator reads state and review evidence
   from the staged/index version, not from unstaged worktree files. Unit-test
   evidence may be a local log path, but the commit gate still revalidates the
   log body using `UNIT_TEST_*` wrapper regexes and the stored sha256 content
   binding.
11. Call `recalculate-state.cjs` from `/resume` or equivalent startup
   procedures to refresh advisory pending state from current git worktree/index.
   If the wrapper customizes `GATE_RELEVANT_PATH_RE` or
   `GATE_EVIDENCE_PATH_RE`, either call the configured wrapper for commit-gate
   preflight or pass the same exported values when invoking
   `recalculate-state.cjs`; otherwise the scaffold default covers common
   source, test, docs, spec, design, memory, agent, resident-rule, and
   build-manifest surfaces while excluding generated evidence and operational
   session artifacts. This helper is not a substitute for the commit gate.
12. Call `set-workflow-mode.cjs` only from the native `/workflow` procedure or
   an equivalent explicit user-facing command. `pause`/`stop`/`off` set
   `workflow_enforcement=paused`; `activate`/`start`/`on` set it back to
   `active`. Paused mode may skip advisory workflow-debt gates, but staged
   verification-relevant files still require fresh unit-test and review proof.
   Memory integrity, memory drift, state readability, and hook wiring remain
   enforced. Activation does not clear stale debt.
13. Generated `/commit` or equivalent procedure docs should run
   `{native_harness_root}/git-hooks/pre-commit` as the canonical preflight gate.
   Do not run `evaluate-commit-state.cjs` directly unless the command supplies
   every env var normally set by `run-commit-gate`, including path regexes,
   `MEMORY_INTEGRITY_CMD`, and bypass-token paths.
14. Do not rely on prose alone to prevent `git commit --no-verify`.
   `--no-verify` skips `pre-commit` and `commit-msg`, so the scaffold also wires
   `prepare-commit-msg` to the same `run-commit-gate` runner. Verify both normal
   `git commit` and `git commit --no-verify` block stale or missing evidence.

## Trust Boundary

The native git gate is a local commit gate, not a hostile-local-actor security
boundary. Pairing `pre-commit` with `prepare-commit-msg` catches normal commits
and `git commit --no-verify`, but it cannot run if the actor changes or
overrides Git's hook path, for example with `git -c core.hooksPath=/dev/null
commit`, rewrites `core.hooksPath`, deletes hooks, or commits through a path
that does not invoke local Git hooks.

Harness procedures must forbid hook disabling and report it as a policy
violation. If the project needs enforcement against an actor willing to disable
local hooks, add an external boundary such as a protected branch with required
CI checks, server-side hooks, or a platform runtime/tool hook that is proven to
block the dangerous command before Git runs. Do not describe local hooks alone
as authoritative against that threat model.

## Adaptation Rule

These helpers are security-critical scaffolds, not blank examples. Prefer
configuration in `run-commit-gate` and procedure docs over rewriting helper
logic.
If a target repo replaces `evaluate-commit-state.cjs`,
`mark-test-pass.cjs`, `mark-review-pass.cjs`,
`check-memory-integrity.cjs`, `recalculate-state.cjs`,
`set-workflow-mode.cjs`, `run-commit-gate`, `pre-commit`, or
`prepare-commit-msg`, the replacement must prove it preserves or strengthens
the scaffold's safety properties:

- explicit `WORKFLOW_STATE_PATH`; no silent `.harness/` fallback
- explicit unit-test command and evidence-body validation before stamping
  authoritative unit evidence
- commit-time unit-test evidence revalidation using the same command and
  evidence-body validators and sha256 content binding, so manual
  workflow-state edits cannot point at a different local log body
- staged-scope freshness checks, including deleted staged files
- generated evidence artifacts, evidence-only `dev_notes/` subtrees, and workflow-state
  exclusion from freshness checks and review-scope digests, so test logs/review
  reports/session notes/state marker updates do not make the gate unsatisfiable
- memory-integrity checks for memory-relevant staged files
- memory-integrity checks read staged/index memory docs during commit-time
  evaluation, so unstaged worktree fixes cannot mask a broken commit
- external-review source/verdict metadata and allowed-source validation
- external-review staged-scope binding; the gate compares the stored
  `scope:v1:*` proof to the current staged verification-relevant file contents
- external-tool review evidence requires a report URL or tool command/run
  metadata, so same-context diff/test summaries cannot satisfy +2 by relabeling
  themselves as an external tool
- weak-provenance rejection in state fields and evidence-file bodies
  (`setup-agent`, `post-init`, benchmark confirmation/default placeholders,
  operator confirmation, and helper plumbing are not valid external-review
  proof; a real review may still mention benchmark context)
- distinct self-review and external-review identities
- bypass-token scope and consumption semantics when bypass is active
- bypass-token support is explicit opt-in; inactive/status-only bypass must not
  be enabled by inherited `BYPASS_*` environment variables
- bounded git commands in the commit evaluator
- atomic/locked writes and post-write verification for state marker helpers
- workflow enforcement mode is explicit, user-controlled, and cannot disable
  memory integrity or commit-scope unit/review proof for staged relevant files

If parity cannot be shown, restore the scaffold and adapt by configuration.

## Why This Exists

Assistant state can be wrong. Edit hooks can miss Bash writes, platform hooks
may not exist, and agents can stage files manually. This evaluator checks both:

- workflow state, such as `last_unit_test`, `last_unit_test_command`,
  `last_unit_test_evidence`, `last_self_review`, `last_external_review`, and
  pending flags
- the unit-test evidence log body, using the configured command/pass/fail
  regexes and `last_unit_test_evidence_sha256` at commit time
- repo-local workflow state and review evidence from the staged commit/index,
  so unstaged state or review/audit evidence updates cannot satisfy a commit
  they are not part of
- external-review proof shape: source/verdict metadata plus weak-provenance
  rejection for fallback, limited-review, unavailable, or same-context reviews
- external-review scope shape: `last_external_review_tree` must match the
  current staged verification-relevant scope digest printed by the configured
  `pre-commit --print-review-scope` wrapper
- staged commit scope, using `git diff --cached --name-only --diff-filter=ACMRD`

If staged verification-relevant files are newer than the recorded test/review
evidence, the commit blocks even when state flags look green.

The evaluator is commit-scope authoritative, not whole-working-tree
authoritative. A direct manual run with no staged verification-relevant files
may pass while unstaged source/test/harness files exist, because those files are
not part of the pending commit. In that case the evaluator prints a warning so
testers and agents know to stage intended commit contents before treating the
result as a readiness check.

## Smoke Test

When customizing regex env vars in shell wrappers, remember that single-quoted
shell strings pass backslashes literally. Use `\.codex`, not `\\.codex`, for a
JavaScript `RegExp` that should match a literal dot. After customization, stage
one file from each protected surface and verify the gate lists it as relevant.

After install:

1. Stage a source/test/package/build-manifest file and one native `git-hooks/`
   file in a separate probe to verify enforcement-helper edits are relevant.
   For repo-memory projects, include `memory_system.md` and one `memory/*.md`
   file in the probe; both must appear in the wrapper's verification-relevant
   path report, and `memory_system.md` must also trigger memory integrity.
2. Set `last_unit_test` and self/external review evidence in the past, or leave
   them absent.
3. Run `{native_harness_root}/git-hooks/pre-commit`.
4. Run `{native_harness_root}/git-hooks/prepare-commit-msg /tmp/harness-commit-msg`.
5. Expect both commands to block.
6. In a throwaway clone or benchmark scratch, also verify
   `git commit --no-verify -m "unsafe smoke"` blocks the same stale staged
   scope.
7. Run the real test/review marker procedures so state evidence is newer than
   the staged files and includes command/evidence provenance. External review
   must include an allowed source, clean verdict metadata, and the review scope
   from `{native_harness_root}/git-hooks/pre-commit --print-review-scope`.
8. Run the hooks again and expect `commit-gate: ok`.
9. Stage a broken memory index link or an unindexed memory data file and expect
   the memory integrity command to block the commit.
10. Attempt to mark external review with a reviewer/evidence string or evidence
   file body containing weak-provenance phrases such as "limited review",
   "limited external review", "fallback", "unavailable", or "no separate
   reviewer"; expect the marker or evaluator to reject it. Also verify neutral
   phrases such as "changes are limited to native workflow state" are not
   rejected merely for containing the word "limited".
9. Verify no `.harness/` directory was created unless `.harness` was explicitly
   selected as the target's native harness root.
