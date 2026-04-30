# Content-Addressed Proofs for Review/Test Gates

> Design pattern. Optional but recommended for any harness whose commit gate
> needs to know "did the user actually review/test what they're about to commit?"
> without relying on timestamps, command-shape regex, or other observation-based
> inference.

## Problem

Most harness gates observe artifacts (timestamps in `workflow_state.json`,
regex matches against bash command shapes) and infer facts ("review happened",
"tests are fresh", "plan synced"). Every observation has an escape hatch the
agent isn't trying to exploit but finds anyway:

- Timestamps can be touched without doing the work.
- Regex on command shape blocks one phrasing and lets another through.
- "Last review at T" tells you something happened at T, not what content it
  reviewed. Stage more changes after T → gate still clears.

## Solution shape

When `/review`, `/test-unit`, etc. complete cleanly, the skill writes a
**proof file** keyed by the *content hash* of what it just verified — the
`git write-tree` SHA of the staged index. The commit gate checks
`.claude/proofs/<staged-tree-sha>-<kind>.json` for existence.

Tree changes → proof key changes → automatic invalidation. No regex, no
timestamp reasoning, no "what command pattern counts as a test run".

Same shape as one-shot bypass tokens (see `skill_templates/bypass-gate/`),
which already bind to staged_tree and head_sha. This generalizes that pattern
to the gate-clearance side of the same coin.

## Scope contract — the critical design call

A proof covers **the staged index content**, not the working tree.
Concretely: `git write-tree` (the same SHA bypass tokens use).

This means:

- Staged content has a proof → gate clears.
- Stage more changes → tree SHA changes → proof key no longer matches → gate blocks.
- Unstage and re-stage same content → same SHA → same proof matches.
- Identical content reachable two ways (e.g., revert + re-edit) → same proof
  matches. **This is correct** — the proof is about what bytes are about to
  commit, not how they got there.

**Behavior change in `/review recent`**: today many implementations review
"working tree + staged" together. Per this design, `/review recent` reviews
the staged tree only and emits a proof keyed by that tree. If the user wants
a working-tree review they stage first, OR pass an explicit `wt` flag for
ad-hoc inspection that emits no proof.

This is a deliberate alignment: *the gate cares about what's about to commit;
reviews that don't match commitable content shouldn't clear gates.*

### Scope-binding rules — never relax

The proof key MUST be the tree of the content that was actually verified.
Two failure modes the pattern forbids:

1. **`recent` with mixed staged + unstaged** — if the external reviewer has
   no `--cached` mode (it reviews staged + unstaged together), minting a
   proof keyed by the staged tree would over-claim: unstaged edits could
   mask staged bugs, but the proof would say "the staged tree was reviewed."
   Resolution: `/review recent` HARD STOPS when both staged and unstaged are
   non-empty. User stages everything they want reviewed (or stashes), then
   reruns.
2. **`/review commit <SHA>` while the index has unrelated staged changes** —
   `writeProof()` defaults to `getStagedTree()`. A naive call would mint a
   proof keyed by the staged tree, even though the reviewer actually
   reviewed the commit's tree. Resolution: `writeProof(kind, evidence,
   {treeSha})` accepts an explicit tree override; the skill computes
   `git rev-parse <SHA>^{tree}` and passes it.

The single invariant: **the proof's tree key === the tree the reviewer
actually inspected**. Any future kind (test-unit, smoke, perf) follows the
same rule: if the verified content is not the staged index, the skill MUST
pass the explicit tree to writeProof.

## Proof file schema

Path: `.claude/proofs/<staged-tree-sha40>-<kind>.json`

```json
{
  "kind": "review" | "unit" | "smoke" | "perf" | "audit-logs" | "audit-review",
  "at": "2026-04-16T16:23:49+00:00",
  "scope": {
    "staged_tree": "c73112ee17e6960690d5022573ebd6eb18614ee5",
    "head_sha":    "364bb18..."
  },
  "session_id": "unknown",
  "evidence": {
    "report_path": "<optional path to the review/test report>",
    "rounds": 1,
    "verdict_text": "<first 200 chars of the reviewer's clean verdict>",
    "self_findings": 0,
    "external_findings": 0
  }
}
```

`evidence` is informational for audit. The gate's check is **purely existence
by tree-sha + kind**. No content parsing.

## Lifecycle

| Event | Effect |
|-------|--------|
| Skill writes proof | `.claude/proofs/<tree>-<kind>.json` created (atomic write via `.tmp` + rename) |
| Stage changes (tree SHA changes) | Proof key no longer matches → gate blocks until re-run |
| `git commit` succeeds | post-commit hook prunes proofs whose `staged_tree` doesn't match new HEAD tree |
| 24h elapsed | scheduled prune drops proofs older than 24h regardless of tree match |

## Layered enforcement

A single early-warning check is not enough. `git commit -a` rebinds the
staged tree AFTER the platform's PreToolUse hook runs — the hook verifies
the pre-`-a` tree; the actual commit lands the post-`-a` tree. PreToolUse
cannot authoritatively gate a tree it cannot see.

**Two layers, with explicit roles:**

| Layer | Where | Role | Scope |
|-------|-------|------|-------|
| Early-warning | platform PreToolUse on `git commit` (e.g. `commit-gate.cjs`) | Fast actionable error before user types message | Pre-`-a` staged tree |
| **Authoritative** | `.claude/git-hooks/pre-commit` (wired via `core.hooksPath`) | Cannot be bypassed by tree mutation between PreToolUse and commit | Post-`-a` actual commit tree |

Both layers consult the SAME logic: proof exists for tree + kind → clear;
otherwise → block (modulo a matching active bypass token). The early-warning
layer can also set an observability sentinel (e.g. `state.last_proof_tree`);
the authoritative layer is stateless.

The early-warning layer's review check:

```
gate check pseudocode (commit-gate hook):
  stagedTree = git write-tree
  if proof exists for (stagedTree, kind):
    clear, set state.last_proof_tree (observability sentinel only)
  else:
    BLOCK — no timestamp fallback
```

The authoritative layer (`verifyCommit` in the proofs library):

```
authoritative check pseudocode (.claude/git-hooks/pre-commit):
  committedTree = git write-tree   (already includes commit -a effects)
  if no source/harness staged: exit 0
  if proof exists for (committedTree, kind): exit 0
  if active bypass token matches scope (kind + tree, not expired): exit 0
  exit 1 with helpful error
```

**Bypass-token coordination** — checked in BOTH PreToolUse (commit-gate matches
against current scope and earmarks for consume) and the git pre-commit hook
(existence check, no consume). Consumption only happens in PostToolUse after a
successful commit. The git pre-commit hook intentionally does NOT consume
because it cannot know whether the commit will then succeed (post-message
hook may reject, etc.).

**Bootstrap (one-time per checkout):**
`git config core.hooksPath .claude/git-hooks` — handled idempotently by
`/commit` Step 0. The hook script itself lives in the repo so a fresh clone
gets it on the first commit attempt after running setup.

## Why skills, not hooks, write proofs

- Skills know when they're truly done. Hooks observing `/review` finishing
  can't distinguish "clean verdict" from "agent abandoned mid-skill".
- Same reason bypass tokens are written by `/bypass-gate` skill, not by a
  hook detecting "user said bypass".
- The proof is the skill's *output*, not a derived observation.

## Files involved (reference layout)

| File | Role |
|------|------|
| `.claude/hooks/lib/proofs.cjs` | `writeProof`, `findProof`, `getStagedTree`, `getHeadSha`, `pruneProofs`, `verifyCommit` |
| `.claude/git-hooks/pre-commit` | Bash wrapper invoking `proofs.cjs verify-commit <kind>`. Wired via `core.hooksPath`. |
| `.claude/commands/review.md` (skill) | Step 0: capture `git write-tree`. Final step: on clean verdict, invoke `proofs.cjs write review '<evidence-json>'`. |
| `.claude/commands/commit.md` (skill) | Step 0 idempotently sets `core.hooksPath = .claude/git-hooks`. |
| `.claude/hooks/workflow/review-gate.cjs` | Proof check at top of `review_pending` clearance logic. `isProofMint` exemption gated on `state.review_in_progress`. |
| `.claude/hooks/workflow/commit-gate.cjs` | Proof check; on success sets sentinel. NO timestamp fallback — proof or block. |
| `.claude/hooks/workflow/state.cjs` | `last_proof_tree: null` added to DEFAULTS. |
| `.gitignore` | Add `.claude/proofs/` (process state, not source of truth) |

## Portability notes

This pattern assumes:

1. **Git is the version-control system.** `git write-tree` is the content-hash
   primitive. For other VCSes, substitute the equivalent (`hg manifest`, etc.)
   and adapt the lifecycle table.
2. **The git pre-commit hook is the local commit enforcement layer.** This works
   on platforms that use Git, but it is not a hostile-local-actor security
   boundary: an actor who disables or rewires `core.hooksPath` can prevent local
   hooks from running. Pair it with `prepare-commit-msg` for `--no-verify`
   coverage and use CI/server-side/protected-branch enforcement when that
   threat model matters. Wire it via `git config core.hooksPath
   .claude/git-hooks` from the `/commit` skill (or document a manual setup
   step). This is the layer that cannot be bypassed by tree mutation during a
   normal hook-invoking commit.
3. **The PreToolUse-style early-warning layer is optional.** Only some agent
   platforms (Claude Code, etc.) support intercepting tool calls before they
   run. On platforms without it, the git pre-commit hook is the only
   enforcement — that's still safe; it just costs the agent one extra
   command-fail to learn the gate is unmet. Document the absence in
   `POST_INIT.md` Step 5b (anti-bypass audit).
4. **Atomic file writes are available** (`.tmp` + rename, or equivalent).
5. **Proofs go in a directory the VCS ignores.** `.claude/proofs/` is
   gitignored deliberately — these are process state, not source of truth.

### Per-platform mapping

| Platform | Early-warning layer | Authoritative layer | Bypass token Write guard |
|----------|---------------------|---------------------|-------------------------|
| Claude Code | `.claude/hooks/workflow/commit-gate.cjs` (PreToolUse) | `.claude/git-hooks/pre-commit` | `edit-test-gate.cjs` denies non-skill Writes |
| Cursor / Windsurf | (none) | `.claude/git-hooks/pre-commit` | Convention only — user must trust the agent |
| Aider | (none) | `.claude/git-hooks/pre-commit` | Convention only |
| Plain-prompt agents | (none) | `.claude/git-hooks/pre-commit` | Convention only |

The git pre-commit row is identical across platforms — that's the point. Only
the early-warning convenience and Write-guard rigor differ. Adopt the
authoritative layer first; add early-warning when the platform supports it.

## Risks

| Risk | Mitigation |
|------|------------|
| Bug in `getStagedTree()` returns wrong SHA → all gates block | Smoke-test before flipping over. Keep the older path (timestamp-based) parallel during rollout, then drop. |
| Proof emission silently fails (disk full, permission) → gate blocks even after clean review | Skill prints proof path on success; agent verifies file exists before reporting "clean". |
| User stages, /reviews, then unstages a file → proof for "more" tree won't satisfy a "less" tree | This is correct. Re-run /review on the now-smaller staged content. Probably surprising the first time; documented in skill. |

## Rollout posture

Skill proof emission can roll out per-skill. Start with `/review` (highest
value: review is the most common subverted gate). Add `/test-unit` once stable.
The git pre-commit hook initially enforces only the kinds whose skills mint
proofs reliably; future kinds are added by chaining additional `verify-commit
<kind>` lines into the hook.

## What this doesn't fix

- Plan-sync gate brittleness — plan files aren't content-stable in the same
  way (markdown edits all over, not "did you run X"). Different design needed.
- Retroactive evidence (sessions before the proof system shipped) — by design,
  pre-rollout work needs a re-run to mint a proof. Document this in the
  rollout PR.
