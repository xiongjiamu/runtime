# Reviewer Memory Router

Last updated: 2026-03-11

Purpose:
- Keep reviewer memory searchable without flooding context.
- Route future review turns to the smallest relevant note set.

How to use:
- Read this file first.
- Then open only the topic file needed for the current task.
- Do not load every memory file by default.

## Topic Map

### Scope and user preferences
- `10_scope_and_preferences.md`
- Use when deciding review boundaries, tone, or what counts as in-scope.

### Runtime subsystem map
- `20_subsystem_map.md`
- Use when a review needs architecture context around `Runtime`, `Context`, `Device`, `Engine`, `Stream`, or `Task`.

### Current review state
- `30_review_state.md`
- Use when continuing prior review work, checking latest conclusions, or avoiding duplicate investigation.

### Artifact map
- `40_artifact_map.md`
- Use when locating where prior review outputs were written.

## Current Defaults

- Strict reviewer mode.
- Do not change production code during review turns unless explicitly asked.
- `archived/` is reference material, not current truth.
- Current clarified M1 review scope:
  - `6cf3f225` M1.1 `StreamTimeline`
  - `c6ef57a9` M1.2 `StreamArgRecycleManager`
  - `1375cc46` M1.3 `StreamDfxHelper`

## Fast Paths

If the user asks:
- "What are we reviewing?" -> `10_scope_and_preferences.md`
- "How does this subsystem fit together?" -> `20_subsystem_map.md`
- "What did you already conclude?" -> `30_review_state.md`
- "Where is the review doc/memory?" -> `40_artifact_map.md`
