# Scope and Preferences

Last updated: 2026-03-11

## User Preferences

- Be a strict reviewer.
- Do not change production code during review turns.
- Read project docs, code, and relevant commits before judging.
- Treat `archived/` as reference only.

## Current Clarification

- For the revised M1 review, treat `StreamCaptureManager` as out of scope unless the user explicitly re-adds it.

## Active Review Scope

- `6cf3f225` M1.1 `StreamTimeline`
- `c6ef57a9` M1.2 `StreamArgRecycleManager`
- `1375cc46` M1.3 `StreamDfxHelper`
- Supporting docs and tests only insofar as they describe or validate the above

## Review Rules

- Prefer concrete behavioral findings over style commentary.
- Separate:
  1. code regressions or ownership mistakes
  2. test coverage gaps
  3. stale or misleading documentation
- Do not treat a project-authored milestone summary as independent review evidence.
