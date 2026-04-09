# runtime — Design Decisions

Naming conventions, structural rationale, and architectural defaults for this trial.

## Naming Conventions

| Pattern | Convention | Example |
|---------|-----------|---------|
| Runtime subsystem notes | Use the runtime noun plus concern | `stream_scheduler`, `stream_state` |
| Investigation files | Use a concise topic slug | `investigations/stream_lifecycle.md` |
| Refactor decisions | Record invariant first, then consequence | `Stream ownership stays single-rooted; helpers cannot hide lifecycle transitions.` |

## Architectural Defaults

- Keep `src/runtime/` changes local unless a proven cross-module contract requires broader edits.
- Split large classes by responsibility, not by arbitrary helper extraction.
- Preserve externally visible runtime behavior unless tests and callers are updated together.
- Record any new lifecycle invariant here before depending on it in code.

## Current Refactor Direction

- First extraction target: move the argument-recycle queue mechanics out of `Stream` into a dedicated helper while leaving release-policy behavior in `Stream` and `DavidStream`.
- Do not start with sync, abort, or capture logic; those paths are wider and carry higher behavioral risk.
