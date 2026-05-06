# Codex Harness Activation Record

## Active Surfaces

| Surface | Path | Status |
|---------|------|--------|
| Resident rules | `AGENTS.md` | active |
| Procedure manifest | `.codex/COMMANDS.md` | active |
| Procedures | `.codex/commands/` | active |
| Workflow state | `.codex/workflow_state.json` | active |
| Commit gate | `.codex/git-hooks/` | active through `core.hooksPath` |
| Memory | `memory/` | REPO-ONLY |

## Decisions

- Platform: Codex.
- Workflow cycle: full.
- Memory mode: REPO-ONLY.
- Runtime hooks: not active; no native Codex event firing is proven.
- Bypass command: omitted; no active bypass-token consumer is enabled.

## Verification Summary

- Native entrypoint, procedure manifest, helper wiring, memory mode, memory integrity, hook syntax, and command inventory passed.
- The native git gate blocks protected staged files when unit-test or review evidence is missing.
- The native git gate passes in a temporary index when unit-test evidence, self review, external review, memory files, and review-scope proof are all present.
- `prepare-commit-msg` routes to the same gate as `pre-commit`.
- Workflow pause does not bypass protected staged-file freshness or memory integrity.
- Weak external-review provenance, same-reviewer +1/+2 evidence, and failed unit-test logs are rejected.

## Current Gaps

- Real Runtime module UT evidence has not been stamped in `.codex/workflow_state.json`.
- Full product build has not been run as activation evidence.
- Local Git hooks cannot protect against a user who rewires or disables `core.hooksPath`; use CI or server-side enforcement for that threat model.
