# Reviewer Rules

Purpose:
- Define how reviewer memory is discovered and used at the start of a review turn.
- Prevent loading too much reviewer state into context.

## Startup Rule

At the start of any review-oriented turn, check these files in order:

1. `src/runtime/refactoring_notes/reviewer/RULES.md`
2. `src/runtime/refactoring_notes/reviewer/REVIEWER_MEMORY.md`
3. `src/runtime/refactoring_notes/reviewer/memory/00_ROUTER.md`

After that, open only the smallest topic file needed.

## Memory Location

Reviewer memory lives here:
- `src/runtime/refactoring_notes/reviewer/memory/`

Top-level entrypoint:
- `src/runtime/refactoring_notes/reviewer/REVIEWER_MEMORY.md`

## Topic Files

- Scope and preferences:
  - `src/runtime/refactoring_notes/reviewer/memory/10_scope_and_preferences.md`
- Subsystem map:
  - `src/runtime/refactoring_notes/reviewer/memory/20_subsystem_map.md`
- Review state:
  - `src/runtime/refactoring_notes/reviewer/memory/30_review_state.md`
- Artifact map:
  - `src/runtime/refactoring_notes/reviewer/memory/40_artifact_map.md`

## Usage Rules

- Do not load all reviewer memory files by default.
- Use `00_ROUTER.md` to choose the minimum relevant file set.
- Treat reviewer memory as reviewer context only, not as source-of-truth over code.
- Re-verify any memory claim against code or active project docs before relying on it.
- Treat `archived/` as reference material unless the user explicitly asks to review the archive itself.

## Review Defaults

- Be a strict reviewer.
- Do not change production code during review turns unless explicitly requested.
- Prefer:
  1. concrete code findings
  2. test gaps
  3. documentation reliability issues

## Maintenance Rule

When reviewer memory grows:
- keep `REVIEWER_MEMORY.md` thin
- update `00_ROUTER.md`
- add new topic files instead of expanding one monolithic note
