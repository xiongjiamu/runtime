# Git Hooks

Repo-native enforcement for Codex and any other tool that commits through Git.

## Hooks

- `pre-commit`: blocks commits when workflow state says tests or review are stale

## State Source

The hook reads `.claude/workflow_state.json`, which is updated by the documented workflow.

## Native State Commands

- `scripts/harness/test-unit.sh [scope]`
- `scripts/harness/record-review.sh <self|external|both> [scope] [round]`
- `python3 scripts/harness/update_state.py mark-edit`

## Installation

This repo should use:

```bash
git config core.hooksPath .githooks
chmod +x .githooks/pre-commit
```

Once configured, Git will execute the repo hook regardless of assistant platform.
