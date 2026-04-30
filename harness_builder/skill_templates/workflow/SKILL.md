<!--
Skill Template: workflow
Pattern: Procedure

PORTING INSTRUCTIONS:
1. Replace {workflow_state_path}, {native_helper_dir}, and {dev_notes}.
2. Save to the selected native procedure surface, for example
   .codex/commands/workflow.md or .opencode/commands/workflow.md.
3. Register `/workflow` in the resident rules file and procedure manifest.
4. Keep this as the only user-facing workflow-mode command; do not create
   separate `/workflow-pause` or `/workflow-activate` commands.

This template is NOT ready to use as-is. It must be adapted.
-->

---
description: "Pause, activate, or inspect workflow enforcement mode."
---
# Workflow — Enforcement Mode Control

Use this when the user explicitly wants to take manual control of advisory
workflow debt while keeping the rest of the harness installed.

This command does not disable the harness. In paused mode, commit-time memory
integrity, memory drift, state readability, hook wiring, and commit-scope
unit/review proof for staged verification-relevant files still apply.

## Arguments

`$ARGUMENTS`:

- `pause "<reason>"`: pause advisory workflow-debt gates.
- `activate`: reactivate advisory workflow-debt gates.
- `status`: print the current mode.
- Aliases: `stop`/`off` mean `pause`; `start`/`on` mean `activate`.

Canonical language is `pause` and `activate`. If the user says "stop workflow"
or "start workflow", echo the normalized action before changing state.

## Safety Rules

- Only pause or activate on explicit user request. Do not infer permission from
  a failing gate, time pressure, or your own judgment.
- Pausing does not clear debt. It suppresses advisory workflow-debt enforcement
  while paused, but it does not suppress commit-scope unit/review proof for
  staged verification-relevant files.
- Pausing is not `/bypass-gate`. Bypass is one gate for one commit. Workflow
  pause is a visible operating mode chosen by the user.
- Do not hand-edit `{workflow_state_path}`. Use the native helper.

## Step 1: Parse Intent

Map arguments as follows:

| User phrase | Normalized action |
|-------------|-------------------|
| `pause`, `paused`, `stop`, `off` | `pause` |
| `activate`, `active`, `start`, `on` | `activate` |
| `status` | `status` |

If the phrase is ambiguous, ask whether the user means to pause workflow
enforcement or stop the current task.

## Step 2: Run Helper

Status:

```bash
WORKFLOW_STATE_PATH="{workflow_state_path}" \
node "{native_helper_dir}/set-workflow-mode.cjs" status
```

Pause:

```bash
WORKFLOW_STATE_PATH="{workflow_state_path}" \
node "{native_helper_dir}/set-workflow-mode.cjs" pause \
  --reason "<verbatim user reason or explicit request>" \
  --by "user"
```

Activate:

```bash
WORKFLOW_STATE_PATH="{workflow_state_path}" \
node "{native_helper_dir}/set-workflow-mode.cjs" activate \
  --reason "user requested workflow activation" \
  --by "user"
```

For aliases, pass the user's word to the helper if convenient; it will normalize
`stop`/`off` to pause and `start`/`on` to activate.

## Step 3: Record Session Note

Update `{dev_notes}/session_state.md` with:

- new workflow enforcement mode
- user reason
- reminder that memory integrity remains active
- reminder that staged relevant files still require unit/review proof
- next intended action

Stage `{workflow_state_path}` and `{dev_notes}/session_state.md` if the user is
preparing a commit.

## Output

Report:

```text
Workflow enforcement: paused|active
Reason: ...
Memory integrity: still active
Tests/reviews: still required for staged verification-relevant commit scope
```

## Pitfalls

| Pitfall | Fix |
|---------|-----|
| Treating pause like `--no-verify` | Memory integrity, state sanity, and staged relevant unit/review proof still run |
| Activating and assuming debt is cleared | Run tests/review or let the gate block |
| Agent pauses because it dislikes a gate | Pause only on explicit user request |
| Creating separate pause/start commands | Keep one `/workflow` command with aliases |
