# Init Checks

Read-only verification scripts for `harness-init.md` and `POST_INIT.md`.

Run these from the target repository root. They may write temporary files under
`/tmp`, but they must not create, edit, delete, stage, or commit project files.
Adapt behavior with environment variables instead of editing the scripts in the
target project.

Common environment variables:

| Variable | Default |
|----------|---------|
| `RESIDENT_RULES` | first existing `AGENTS.md`, `CLAUDE.md`, `.cursorrules`, `.aider.conf.yml` |
| `NATIVE_ROOT` | first existing `.codex`, `.opencode`, `.claude` |
| `PROCEDURE_DIR` | `$NATIVE_ROOT/commands` |
| `PROCEDURE_MANIFEST` | `$NATIVE_ROOT/COMMANDS.md` |
| `NATIVE_HELPER_DIR` | `$NATIVE_ROOT/git-hooks` |
| `WORKFLOW_STATE_PATH` | `$NATIVE_ROOT/workflow_state.json` |
| `MEMORY_DIR` | `memory` |
| `HOOK_ROOT` | detected native hook/helper root |

`lib.sh` centralizes native-surface detection for the scripts. If more than one
native root exists, scripts prefer the root that contains live harness files
(`COMMANDS.md`, `commands/`, `git-hooks/`, or `workflow_state.json`) over an
empty or placeholder native directory.

Each script exits non-zero on a harness setup defect and prints the specific
missing or unwired item.
