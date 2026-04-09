# Codex Entry Point

This repository uses a portable harness that keeps most of its content in cross-agent files.
For Codex, this file is the native auto-loaded router. Treat it as the first file to read in every new session.

## Read Order

Read these files in order before making changes:

1. [PROJECT.md](PROJECT.md)
2. [CLAUDE.md](CLAUDE.md)
3. [WORKFLOW.md](WORKFLOW.md)
4. [memory/MEMORY.md](memory/MEMORY.md)
5. [memory/MEMORY_INDEX.md](memory/MEMORY_INDEX.md)
6. [dev_notes/session_state.md](dev_notes/session_state.md)

If the task is structural or touches `src/runtime/stream` behavior, also read:

7. [src/runtime/ARCHITECTURE.md](src/runtime/ARCHITECTURE.md)
8. [design/decisions.md](design/decisions.md)

If prior investigation exists for the topic, read the matching file under [investigations/](investigations/).

## Native Convention

- `AGENTS.md` is the Codex-native entrypoint.
- `CLAUDE.md` remains the main harness directive file for cross-agent portability.
- `.claude/commands/` contains reusable procedural skills.
- `.claude/gates/` contains STOP-gate detail pages.
- `.claude/workflow/` contains workflow support material.
- `.githooks/` is the native enforcement layer for Git commits.

Codex should not rely on `CLAUDE.md` being auto-loaded. Use this file as the stable router.

## Required Workflow

- Start with the memory/status files before coding.
- For runtime refactors, prefer the documented split plan over ad hoc extraction.
- Run the repo’s validation flow after code changes.
- Update memory and narrative docs in the same session when conclusions become durable.
- Do not bypass repo Git hooks for normal commits. The native commit gate lives in `.githooks/pre-commit`.
- Use repo-native workflow state commands:
  - `scripts/harness/test-unit.sh [scope]`
  - `scripts/harness/record-review.sh self [scope] [round]`
  - `scripts/harness/record-review.sh external [scope] [round]`

## Current Project Goal

This is a trial project. The active goal is to refactor the stream class under `src/runtime/` into a smaller design while keeping unit tests passing.

## Skill Library

When a task matches one of these procedures, read the corresponding file under [.claude/commands](/home/administrator/runtime_04092026_codex_trial/.claude/commands):

- `resume`
- `test-unit`
- `review`
- `research`
- `sync-docs`
- `lint-knowledge`
- `optimize-harness`
- `extract-harness`

These are not auto-invoked by Codex tooling, so use this file to discover them.

## Review Semantics

This harness requires explicit `+1/+2` review state:
- `+1` self review
- `+2` external review

Both review records must be fresh for the current diff before commit.
