# Hook Templates — Model-Agnostic Enforcement

Hooks enforce or surface workflow gates structurally. Without hooks, rules in
CLAUDE.md are "advisory" — the agent may follow them, but competing
instructions or context pressure can override. Not every hook should block:
edit-time hooks are usually low-latency warnings/state updates, while
commit-time hooks are the hard enforcement layer.

## Behavioral Specification (all platforms)

These behaviors should be enforced regardless of platform:

| Trigger | Action | Escalation |
|---------|--------|-----------|
| Source file edited | Track dirty state, count edits | Small loop: allow; large edit burst: warn; commit gate blocks delivery |
| Critical domain file edit | Check if research was done | BLOCK if no research reads (Gate 1) |
| Test skill verifies success | Explicitly mark tested after the real test command exits 0 | Primary path; no command-regex dependency |
| Test output detected | Mark tested, reset edit count | Fallback only; if tests pass: set review_pending |
| Test code modified | Set audit pending | Gate 6: requires /test-audit before commit |
| Commit attempted | Verify tests + review + audit | HARD DENY if prerequisites unmet |
| Review evidence verified | Clear review_pending | Proof/native provenance required for strong mode; Skill invocation alone is weak fallback |
| Context compaction | Re-inject CLAUDE.md directives | Keeps rules salient post-compaction |

## Hook Compatibility Matrix

For each `.cjs` hook shipped under `hooks/claude-code/`: what it ENFORCES, the
state fields it reads/writes, the platforms that can host an equivalent, and
what gate weakens (or disappears) if you skip it.

The `hooks/claude-code/` files are reference implementations for Claude Code.
Copying them into another platform's native-looking directory is not, by itself,
a port. A real port must adapt the platform contract and every path that forms
part of the state/proof/bypass/snapshot surface. At minimum audit:

- `STATE_PATH` in `state.cjs`
- proof directories
- bypass token directories
- pre-compact snapshot directories
- settings/hook registration paths
- skill command references that call helper scripts

Every remaining reference-platform path must be explicitly classified as
adapted, compatibility-only, or a bug.

| Hook | Enforces | State R/W | Hostable on | If skipped |
|------|----------|-----------|-------------|------------|
| `state.cjs` | Shared library — `readState`/`writeState`/`updateState`/`emit`/`deny` + helpers (`reconcileWithGit`, `isDiagnosticRead`, `readToolOutput`) | declares `DEFAULT_STATE` schema | Claude Code only (CommonJS module loaded by other hooks) | All other hooks fail to start |
| `edit-test-gate.cjs` + `mark-test-pass.cjs` | Source dirty tracking + test nudges; explicit test-success marker for skills | R: `dirty`, `edit_count`, `last_unit_test`. W: `dirty`, `edit_count`, `files_changed`, `last_edit`, `last_unit_test*`, `last_smoke_test*` | Claude Code (PostToolUse Edit/Write + test skill CLI marker); cursor `.cursorrules` + native helper; CI step "tests must be green for files in this commit" | Agent edits indefinitely without testing, or command-regex drift prevents test success from clearing debt |
| `review-gate.cjs` | "review needed" debt + sparse warning on larger edit/action bursts + content-addressed proof check | R: `last_review`, `review_pending`, `review_nudge_count`, `last_proof_tree`. W: same + `review_in_progress`, `last_harness_edit` | Claude Code (PostToolUse Edit/Write + PreToolUse Skill); pre-commit hook for the proof check ONLY (no escalation) | No early review-before-commit pressure; commit-gate/native git gate still blocks delivery |
| `commit-gate.cjs` | Pre-commit hard wall: tests fresh, review done, audits clean, no orphan truth files | R: `last_unit_test`, `last_unit_test_command`, `last_unit_test_evidence`, `last_unit_test_evidence_sha256`, `last_smoke_test`, `last_self_review*`, `last_external_review*`, `last_external_review_tree`, `review_pending`, `*_pending_audit` | Claude Code (PreToolUse Bash) AND git pre-commit (authoritative) | Lose pre-message early warning; native git pre-commit remains authoritative when installed |
| `skill-presence-block.cjs` (formerly `skill-gate.cjs`) | Skill-first: matched commands BLOCK with pointer to owning skill (e.g. `git commit` → `/commit`). BLOCK intensity of §2.3 rule re-injection. | R/W: `skill_in_progress`, `last_skill_name`, `last_skill_ts`. R: `review_in_progress` | Claude Code only (relies on `Skill` tool events); other platforms need wrapper scripts (e.g. `bin/test-perf`) + a lint that flags ad-hoc patterns | Agent reconstructs skill steps from memory after compaction, missing required setup |
| `plan-sync-gate.cjs` | Source edits inside a planned task must follow a plan-doc update first (snapshot-then-diff) | R/W: `plan_pivot_*` fields | Claude Code (PreToolUse Edit/Write); CI: plan file must be modified in same PR as `src/` changes | Plan documents drift out of sync with code; "what scope did this PR ship?" becomes unanswerable |
| `pre-compact-save.cjs` | At PreCompact: snapshot debts + last-known-good state into a recovery note | R: most debt fields. W: writes a separate recovery file | Claude Code only (PreCompact event has no equivalent on other platforms) | Post-compaction agent loses session state; "what was I doing?" answer comes from grep instead of a note |
| `skill-presence-nudge.cjs` (formerly `skill-reinject.cjs`) | At PostCompact: re-emit a "skills available" hint so the agent doesn't substitute ad-hoc work for a skill. NUDGE intensity of §2.3 rule re-injection. | R: nothing meaningful | Claude Code only (PostCompact event) | After compaction the agent forgets the skill catalog and reconstructs steps from CLAUDE.md only |

**How to read this table**:
- "If skipped" describes the failure mode you accept by NOT porting that hook.
  Each is recoverable via stronger written rules + CI, but with weaker latency
  (pre-commit instead of at-edit-time) and weaker scope (whole commit instead of one file).
- The state fields column is the contract for `state.cjs DEFAULT_STATE`. If you
  port one of these hooks but forget to declare its fields, the hook reads
  `undefined` and silently does nothing. `harness-init.md §9b Check 4a` runs a
  schema-drift script that catches this.
- New state writers should use `updateState(mutator)`. It holds the state lock
  across read-modify-write and writes via temp-file + atomic rename. The
  shipped writer hooks and skill-embedded writer snippets use this path. Do not
  add new `readState()` + mutate + `writeState()` writers; they are serialized
  only at write time and can still lose updates if another writer commits
  between the read and the write.

### State field ownership

Cross-cuts the matrix above. Use this to know which hooks compete to write the
same field, and to predict the blast radius if one hook is removed:

| Field | Written by | Read by |
|-------|-----------|---------|
| `dirty`, `files_changed`, `edit_count` | edit-test-gate | review-gate (escalation), pre-compact-save (recovery), commit-gate (last-resort check) |
| `last_unit_test`, `last_unit_test_command`, `last_unit_test_evidence`, `last_unit_test_evidence_sha256`, `last_smoke_test`, `last_smoke_test_kind`, `last_smoke_test_command`, `last_smoke_test_evidence` | `mark-test-pass.cjs` after a test skill verifies success; edit-test-gate Bash PASS detection is fallback only and must see exit code 0 | commit-gate, review-gate; native git gate also revalidates unit evidence body with configured regexes and sha binding |
| `review_pending`, `last_review` | review-gate after verified review evidence (proof, clean external-review verdict, or native +1/+2 provenance); timestamp-mode Skill invocation is a weak fallback only | Claude Code commit-gate |
| `last_self_review`, `last_self_review_by`, `last_self_review_evidence`, `last_external_review`, `last_external_review_by`, `last_external_review_evidence`, `last_external_review_tree` | native review marker helpers after self-review and external-review complete; external review must include the staged scope digest from the configured `pre-commit --print-review-scope` wrapper | native git gate / CI gate |
| `review_in_progress` | skill-presence-block (PreToolUse Skill `/review*`) | review-gate (suppress nudge during run) |
| `workflow_enforcement`, `workflow_enforcement_reason`, `workflow_enforcement_changed_at`, `workflow_enforcement_changed_by` | `/workflow` procedure via native `set-workflow-mode.cjs` helper | native git gate; Claude runtime hooks suppress advisory blocks/nudges while paused but keep state tracking and memory drift active |
| `test_code_pending_audit` | edit-test-gate: sets on test-file Edit/Write; clears on `/test-audit review` (or `full`) Skill invocation | commit-gate, pre-compact-save |
| `remote_test_pending_audit` | *no baseline setter* — set by a canonical audit-gate companion hook when remote test output is seen (see additional_patterns.md). Declared in `DEFAULT_STATE` so commit-gate can read it safely. Cleared by edit-test-gate on `/test-audit logs` (or `full`) Skill invocation. | commit-gate, pre-compact-save |
| `last_proof_tree` | review-gate (sets when a minted proof clears the gate — observability only in baseline) | commit-gate (proof check) — **canonical extension only**; baseline `commit-gate.cjs` is timestamp-based and does not consult this field. See `design_notes/content_addressed_proofs.md` for the proof-check port. |

## Platform Implementations

### Claude Code (recommended — strongest enforcement)

Use `.claude/settings.json` hooks with modular gate files:
- `PreToolUse` — gates that block actions (edit tracking, skill-first, research)
- `PostToolUse` — state tracking (edit counts, test detection, commit gates)  
- `PostCompact` — re-inject CLAUDE.md after context compaction

Reference implementations: `state.cjs`, `commit-gate.cjs`, `edit-test-gate.cjs`

### Git Hooks (any platform)

`pre-commit` hook checks for test and review evidence before allowing commit.
It must inspect both workflow state and the commit scope. State-only checks are
not enough: if an edit hook/helper is missed, `last_unit_test` and review fields
can remain green while staged source/test files changed. At minimum, compare
staged verification-relevant paths (source, tests, package/build manifests, and
project-specific equivalents) against the recorded test/review evidence time or
content proof, and block when staged content is newer/unproven.

The builder ships a reusable scaffold at
`infra_templates/native_git_gate/`. Prefer that scaffold over the minimal example
below when installing Codex, OpenCode, Cursor/Windsurf, Aider, or plain-prompt
harnesses. The scaffold is intentionally platform-neutral and configurable via
`WORKFLOW_STATE_PATH`, `GATE_RELEVANT_PATH_RE`, `GATE_EVIDENCE_PATH_RE`, unit
evidence validators, `BYPASS_ACTIVE_DIR`, and `BYPASS_CONSUMED_DIR`. Keep
generated evidence artifacts, operational `dev_notes/`, and the workflow state
file out of freshness comparisons; they are validated as evidence/state/session
context, not as product changes that require newer tests.

Minimal state-only example (non-authoritative; extend it with evidence-body
validation and review-scope binding before treating it as a gate):
```bash
#!/bin/bash
STATE="${WORKFLOW_STATE_PATH:-.claude/workflow_state.json}"
if [ -f "$STATE" ]; then
  # Check test evidence
  TEST_OK=$(python3 -c "import json; d=json.load(open('$STATE')); print(bool(d.get('last_unit_test') and d.get('last_unit_test_command') and d.get('last_unit_test_evidence')))")
  if [ "$TEST_OK" != "True" ]; then
    echo "ERROR: No complete test evidence found. Run tests before committing."
    exit 1
  fi
  # Check review evidence
  REVIEW_PENDING=$(python3 -c "import json; print(json.load(open('$STATE')).get('review_pending', False))")
  if [ "$REVIEW_PENDING" = "True" ]; then
    echo "ERROR: Review pending. Run /review before committing."
    exit 1
  fi
  # Check test audit (if applicable)
  AUDIT_PENDING=$(python3 -c "import json; d=json.load(open('$STATE')); print(d.get('test_code_pending_audit',False) or d.get('remote_test_pending_audit',False))")
  if [ "$AUDIT_PENDING" = "True" ]; then
    echo "ERROR: Test audit pending. Run /test-audit before committing."
    exit 1
  fi
fi
```

A stronger native implementation should either:

- bind test/review evidence to the staged tree/content hash, or
- compute the newest staged verification-relevant file timestamp/content proof
  and require test + review evidence to be newer than that staged scope.

**Note**: Git hooks enforce at commit time but cannot provide real-time nudges
(escalating edit warnings) or track state during the session. For full behavioral
coverage, combine with CI/CD stages or a platform-native hook/event system. Set
`WORKFLOW_STATE_PATH` to the project's declared native state file; do not assume
`.claude/workflow_state.json` is authoritative on non-Claude platforms.

### Cursor / Windsurf

Add to `.cursorrules` or system prompt:
```
BEFORE committing: verify tests pass, review complete, no secrets staged.
BEFORE editing domain-critical files: read spec first.
AFTER editing source: run unit tests before any other action.
```
Note: directive-based enforcement is weaker than structural hooks.

### CI/CD (all platforms)

Pipeline stages enforce the same gates:
```yaml
stages:
  - test      # Unit + integration tests must pass
  - review    # Code review required (human or AI)
  - audit     # Test quality audit for new/modified tests
  - deploy    # Only after all gates pass
```
