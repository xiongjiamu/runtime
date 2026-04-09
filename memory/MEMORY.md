# runtime — Agent Memory

> Tier 0: identity and pointers. Load at session start.

## Project Identity
CANN runtime and diagnostics components for Ascend NPU. This trial project's active goal is refactoring the stream class under `src/runtime/` into a smaller design while keeping unit tests passing.

## Current Status
- **Milestone**: M0 Foundation — harness initialized, refactor work pending
- **Tests**: see `dev_notes/session_state.md`

## Memory Architecture

| Tier | Role | Location | Loading |
|------|------|----------|---------|
| **T0: Identity** | Who we are, current status, retrieval index | `memory/` | Every session start |
| **T1: Operational** | Bug patterns and durable implementation rules | `memory/` | Before risky edits and via retrieval cues |
| **T2: Design** | Architecture and design rationale | `src/runtime/`, `design/` | When changing runtime structure |
| **T3: Episodic** | Session history and investigations | `dev_notes/`, `investigations/` | Resume, debugging, refactor tracing |

## Fixed Files

| File | Tier | Location | Purpose |
|------|------|----------|---------|
| `MEMORY.md` | T0 | `memory/` | Identity, status, skill inventory |
| `MEMORY_INDEX.md` | T0 | `memory/` | Retrieval index into all tiers |
| `gotchas.md` | T1 | `memory/` | Bug prevention patterns |
| `captains_log.md` | T3 | `dev_notes/` | Session narrative |
| `session_state.md` | T3 | `dev_notes/` | Milestone and test status |

## Emergent Files

Create additional Tier 1 files in `memory/` only when the knowledge is repeatedly useful, not obvious from code, and expensive to rediscover. Index every new file in `memory/MEMORY_INDEX.md`.

## Tier 1 Files

| File | Contains | When to Load |
|------|----------|-------------|
| `gotchas.md` | Refactor and runtime bug patterns | Before editing runtime code |

## Retrieval

Use `memory/MEMORY_INDEX.md` as the query layer. Load only the files relevant to the current task.

## Skills & Tools

| Skill | When | What |
|-------|------|------|
| `/resume` | Session start, compaction | Recover state, check build/test baseline |
| `/test-unit` | After code changes | Build and run unit validation |
| `/review` | Before commit, after feature work | Independent code review |
| `/research` | Before risky runtime edits | Structured investigation and evidence capture |
| `/sync-docs` | Docs may have drifted | Align docs with code and test state |
| `/lint-knowledge` | Milestone close or cleanup | Audit memory integrity |
| `/optimize-harness` | Lessons emerge | Improve directives, skills, or hooks |
| `/extract-harness` | Template maintenance | Sync project improvements to `harness_builder_lite/` |

## User Preferences

- Keep harness paths at `memory/` and `dev_notes/`.
- Trial success is the stream refactor plus passing unit tests.
- Runtime implementation work centers on `src/runtime/`.
- Native workflow-state commands live under `scripts/harness/`.
