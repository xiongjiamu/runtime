# Hook Details

Workflow state lives in `.claude/workflow_state.json`.

## Native Hooks

- `.githooks/pre-commit`: repo-native commit gate used by Git

## Portable Hook Artifacts

- `.claude/hooks/workflow/edit-test-gate.cjs`
- `.claude/hooks/workflow/commit-gate.cjs`
- `.claude/hooks/workflow/state.cjs`

## Operating Notes

- Codex-native enforcement is through `.githooks/pre-commit`.
- The `.claude/hooks/workflow/*.cjs` files are retained as portable reference artifacts for other agents.
- `pre-commit` reads `.claude/workflow_state.json`.
- Native state updates are done through:
  - `scripts/harness/test-unit.sh`
  - `scripts/harness/record-review.sh`
  - `python3 scripts/harness/update_state.py`

## Review State Model

- `last_self_review`: latest recorded +1 pass
- `self_review_fingerprint`: diff fingerprint covered by the latest +1 pass
- `last_external_review`: latest recorded +2 pass
- `external_review_fingerprint`: diff fingerprint covered by the latest +2 pass
- `unit_test_fingerprint`: diff fingerprint covered by the latest unit-test run
- `review_pending`: true until both review passes cover the current diff
