# Runtime Harness Memory System

This project uses REPO-ONLY memory.

## Canonical Location

All durable memory lives in `memory/` and is versioned with the repository. There is no active agent-side auto-memory store and no active `/sync-memory` command in this Codex configuration.

## Required Startup Reads

At cold start or after context compaction:

1. Read `memory/MEMORY.md` for current status and tier pointers.
2. Read `memory/MEMORY_INDEX.md` for retrieval cues.
3. Load only the topic files that match the current task.

When answering current project rules, cite the memory/index route used plus the primary docs or source path. A correct answer that bypasses `memory/MEMORY_INDEX.md` is not auditable recall.

## Write Rules

- Write reusable bug-prevention patterns to `memory/gotchas.md`.
- Write process/method lessons to `memory/lessons_learned.md`.
- Write durable user feedback as repo-visible, non-private memory following `memory/feedback_README.md`.
- Add every new durable topic or new section to `memory/MEMORY_INDEX.md`.
- If the user asks the agent to read a durable doc, reference, or spec, add a retrieval row to `memory/MEMORY_INDEX.md` unless the file is transient output such as a test log, generated artifact, or scratch note.
- Do not store private credentials, private user data, or local-only secrets in repo memory.

## Integrity Rules

The commit gate may run `.codex/git-hooks/check-memory-integrity.cjs` when staged files touch memory or retrieval surfaces. Broken links, unindexed memory files, or missing core memory files block commit until fixed.
