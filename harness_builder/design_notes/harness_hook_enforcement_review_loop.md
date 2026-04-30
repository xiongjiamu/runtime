# Circuit-Breaker Diagnosis — Hook Enforcement Review Loop (2026-04-16)

> **Note on hook names**: this historical record uses the pre-rename names
> `skill-gate.cjs` (now `skill-presence-block.cjs`) and `skill-reinject.cjs`
> (now `skill-presence-nudge.cjs`). Renames happened M34 P3 (2026-04-17).

## Context

`/review recent` on the pre-commit staged tree for `.claude/harness_builder/`
— a ~20-file harness-builder sweep that spans 5 hook files (commit-gate,
review-gate, edit-test-gate, skill-gate, plan-sync-gate), harness-init.md,
POST_INIT.md, the bypass-gate and resume skill templates, and memory/workflow
prose. Seven rounds of codex review. Each round converged the triaged findings,
staged the fixes, and reran — and each round surfaced a **new** P1/P2 finding
in an **adjacent** part of the enforcement layer.

## Round-by-round findings

| Round | Finding | Locus |
|-------|---------|-------|
| R1 | Path-anchored regex misses absolute paths (F1) | plan-sync-gate.cjs |
| R1 | Skill-verifier references target-repo path that doesn't exist (F2/F3) | harness-init.md |
| R2 | commit-gate doesn't consume bypass tokens (F4) | commit-gate.cjs |
| R3 | Stale-review guard skips entire gate when last_review still set (F5) | review-gate.cjs |
| R3 | Empty-verdict branch says "clean" but regex requires text (F6) | review-gate.cjs |
| R4 | Empty-verdict doesn't check reviewer exit code (F7) | review-gate.cjs |
| R5 | PostToolUse Skill /review clears gate unconditionally — aborted reviews pass (F8) | review-gate.cjs |
| R5 | plan-pivot debt not enforced at commit-time (F9) | commit-gate.cjs |
| R5 | HARNESS_BUILDER default doesn't match README install path (F10) | harness-init.md |
| R6 | edit-test-gate ALSO clears review_pending unconditionally (F11) | edit-test-gate.cjs |
| R6 | skill-gate doesn't clear review_in_progress on PostToolUse (F12) | skill-gate.cjs |
| R7 | Removing F11's unconditional clearing deadlocks fallback review path (F13) | review-gate.cjs |
| R8 | F12's clearing of review_in_progress on Skill PostToolUse breaks proof-mint (F14 — direct contradiction of F12) | skill-gate.cjs |
| R8 | F15 (rejected) — attempt to bake project-specific plan layout into the generic hook | plan-sync-gate.cjs |
| R9 | /test-unit Skill PostToolUse clears test debt on mere skill invocation — same pattern as F8 but for test state (F16) | edit-test-gate.cjs |
| R9 | F17/F18 (rejected as framed) — codex flagged incomplete coverage of a project-specific layout that shouldn't have been in a generic hook. Reverted F15 instead. | plan-sync-gate.cjs |

## Pattern across rounds

**Review/enforcement state is distributed across five hooks with no single
owner.** `review_pending`, `last_review`, `review_in_progress`, and the bypass-
token lifecycle are each touched by two or more hooks. Each round's fix was
correct in isolation but exposed the next hook's shared-state coupling:

- F4 → added bypass consumption (commit-gate)
- F5/F6/F7/F8 → tightened review-gate's clean detection
- F11 → removed the "escape hatch" path in edit-test-gate
- F13 → that escape hatch was the *only* clean-signal path for the
  non-proofs fallback configuration; removing it deadlocked the gate

A proper refactor would centralize review-state transitions in `review-gate.cjs`
alone and reduce the other hooks to mere consumers (read-only). Same for the
review_in_progress flag. The current template carries this coupling forward
from the canonical reference hook set; it's inherent to the architecture
being ported, not introduced by this sweep.

## Suspected root cause

The template's review clearance has **two operator-selectable semantics**
(timestamp-mode default, proofs-mode upgrade) but only **one clearing path**
is centralized. In proofs-mode the signal is strong and concentrated in the
content-addressed proof file. In timestamp-mode the signal is weak and
scattered across any hook that sees a `/review` skill PostToolUse.

The R7 fix (fall back to unconditional clearing when proofs not installed)
preserves both configurations at the cost of acknowledging the
timestamp-mode weakness in code comments and the /review skill docs.

## Decision

**Land the partial fixes.** Proceeding with current staged tree
(`2a2f6cec…` + F13 fix). The eight findings resolved are genuine improvements
over pre-sweep state: bypass tokens now work end-to-end, plan-pivot debt now
blocks commit, stale-review and empty-verdict cases are handled, skill-verifier
auto-detects install path, HARNESS_BUILDER default matches README. The
remaining coupling (review state spread across hooks) is a documented
architectural property, not a bug the current sweep introduced.

## Follow-up plan

Open a design note for a future refactor:

- Centralize all `review_pending` / `last_review` / `review_in_progress`
  transitions in `review-gate.cjs`. Other hooks read these flags only.
- Add a dedicated "review converged clean" sentinel (file or state field)
  that the /review skill writes on clean verdict. This is the timestamp-mode
  analog of proof-minting and gives non-proofs environments an equally
  concentrated signal.
- Audit the same pattern for `dirty` / `edit_count` / `skill_in_progress`
  which show the same multi-writer coupling in the canonical reference. R9
  confirmed the pattern extends to test state: `last_unit_test` / `dirty`
  are cleared on /test-unit **Skill invocation** (F16) with no verification
  that the inner Bash test actually ran and passed. The fix mirrors F8 —
  detect the successful test run via Bash exit code, not skill-return.
- plan-sync-gate path coverage is **intentionally** minimal/generic in the
  builder: `PLAN_PATH = plans/<id>/README.md` and `GUARDED_DIRS = [src/,
  plans/]`. Projects that use a different plan layout must adapt BOTH via
  PORTING (the comment above each constant calls this out). Do NOT extend
  the default regex to cover every plausible nesting — baking specific
  project conventions into the builder is a recurring leak pattern (see
  feedback_builder_uses_spec_only.md for the prior instance). F15/F17/F18
  were all flavors of this mistake and have been reverted.

These are structural changes that don't fit in a pre-commit review-loop
turn. Tracking in the builder's own sweep log so the next
`/optimize-harness` pass picks them up.
