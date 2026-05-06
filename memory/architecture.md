# Runtime Memory Architecture

## Layout

All memory files live flat under `memory/`. Avoid subdirectories unless a future harness review explicitly adds an allow-list.

## Naming

- Fixed files use exact names: `MEMORY.md`, `MEMORY_INDEX.md`, `gotchas.md`, `lessons_learned.md`.
- Feedback files, when needed, use `feedback_YYYYMMDD_topic.md`.
- New topic files use lowercase descriptive names, for example `allocator_patterns.md`.

## Canonical Side

REPO-ONLY mode means the repo file is canonical for every memory category. If another tool or agent keeps private notes, those notes are not authoritative until summarized into `memory/`.

## Retrieval

`memory/MEMORY_INDEX.md` is the query layer. Do not read every memory file by default; match cues to task scope.

## Write Discipline

Update existing files by integrating and rewriting the relevant section. Avoid appending disconnected notes at the end.
