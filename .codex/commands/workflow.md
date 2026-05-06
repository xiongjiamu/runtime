---
description: "Pause, activate, or inspect workflow enforcement mode."
---

# Workflow

Use only when the user explicitly asks to pause, activate, or inspect workflow enforcement.

## Commands

```bash
WORKFLOW_STATE_PATH=".codex/workflow_state.json" \
node ".codex/git-hooks/set-workflow-mode.cjs" status

WORKFLOW_STATE_PATH=".codex/workflow_state.json" \
node ".codex/git-hooks/set-workflow-mode.cjs" pause --reason "<user-authorized reason>"

WORKFLOW_STATE_PATH=".codex/workflow_state.json" \
node ".codex/git-hooks/set-workflow-mode.cjs" activate
```

Paused workflow mode does not disable commit-scope freshness, memory integrity, state readability, or hook wiring. Do not pause or activate from `/commit`; this procedure is user-directed only.
