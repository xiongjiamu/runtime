# Runtime Memory

## Mode

REPO-ONLY. The canonical memory store is `memory/`.

## Current Status

- Milestone: M0 harness foundation.
- Native platform: Codex.
- Workflow state: `.codex/workflow_state.json`.
- Procedure manifest: `.codex/COMMANDS.md`.

## Tier 0

- `memory/MEMORY.md`: this pointer file.
- `memory/MEMORY_INDEX.md`: retrieval index.

## Tier 1

- `memory/architecture.md`: memory layout and naming contracts.
- `memory/content_contracts.md`: what belongs in each memory/document type.
- `memory/gotchas.md`: reusable bug and workflow prevention rules.
- `memory/memory_consolidation.md`: maintenance and cleanup process.

## Tier 3

- `dev_notes/session_state.md`: current session status.
- `dev_notes/captains_log.md`: chronological session log.
- `memory/lessons_learned.md`: process insights before promotion.

## Capture Triggers

Capture durable knowledge when a bug pattern repeats, a Runtime behavior is hard to rediscover, user feedback changes standing behavior, or docs/tests reveal a reusable rule.

When a user asks to read a durable document, reference, or spec, update `memory/MEMORY_INDEX.md` with retrieval cues unless the file is transient. When answering current project rules, name the memory/index route used and the primary project file that backs the answer.
