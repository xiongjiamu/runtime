---
description: "Promote lessons into the harness and keep the harness lean."
---
# Optimize Harness — Self-Optimization

Integrate methodology lessons into the operating files.

## Arguments
$ARGUMENTS — `quick` or `full`

## Quick Mode
1. Read `dev_notes/lessons_learned.md`
2. Fact-check each active lesson against the current repo state
3. Promote valid lessons into `CLAUDE.md`, `WORKFLOW.md`, `memory/gotchas.md`, or hooks
4. Run `/lint-knowledge quick`

## Full Mode
Do Quick mode, then also:
1. Check `CLAUDE.md` for noise and trim it
2. Verify every command in `.claude/commands/` still points to real files
3. Syntax-check `.claude/hooks/workflow/*.cjs`
4. Check that `PROJECT.md`, `WORKFLOW.md`, and `memory/MEMORY_INDEX.md` still agree

## Pitfalls
| Pitfall | Fix |
|---------|-----|
| Promoting a lesson without evidence | Fact-check first |
| Growing the harness without trimming | Remove stale rules when adding better ones |
