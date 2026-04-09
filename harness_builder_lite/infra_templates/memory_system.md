# Memory System Guide
#
# PORTING INSTRUCTIONS:
# Replace directory names below with your project's actual paths from PROJECT.md.
# Defaults: {memory} = memory/, {spec} = spec/, {design} = design/,
#           {dev_notes} = dev_notes/, {investigations} = investigations/,
#           {reference} = reference/

> Reference for the agent when it needs to create, maintain, or sync memory files.
> NOT loaded every session — consulted on demand when working with the memory system.

## Creating Emergent T1 Files

T1 topic files are NOT pre-created. They emerge when the agent discovers knowledge that:
1. Is needed repeatedly across sessions
2. Is NOT obvious from the code itself
3. Is hard to rediscover (external system behavior, platform constraints, undocumented APIs)

### When to Create

- You've looked up the same fact 2+ times across sessions
- You've hit the same gotcha pattern in a new area (→ gotchas.md entry, or new topic file if large)
- An external system interface has non-trivial behavior worth compiling

### How to Create

1. Choose a descriptive name: `{topic}.md` (e.g., `hardware.md`, `api_patterns.md`)
2. Write the file to `{memory}/`
3. If your platform has auto-memory, write there too (auto-memory is source of truth for T0+T1)
4. Add the file to MEMORY.md §Tier 1 Files table
5. Add retrieval cues to MEMORY_INDEX.md under relevant topics

### Examples by Project Type

| Project Type | Typical Emergent T1 Files |
|-------------|--------------------------|
| HW/embedded | `hardware.md`, `firmware_behavior.md` |
| Web app | `api_patterns.md`, `deployment_notes.md` |
| Data pipeline | `schema_knowledge.md`, `connector_quirks.md` |
| Library | `compatibility.md`, `api_decisions.md` |
| Protocol impl | `protocol_facts.md`, `interop_notes.md` |
| ML/AI | `training_notes.md`, `model_quirks.md` |

## Creating T2 Files (Semantic)

T2 files (specs, design docs, architecture) emerge when:
- You're explaining the same behavioral rule for the 3rd time → compile into a spec
- A subsystem has invariants that aren't obvious from code → write a design doc
- Multiple modules interact and the boundaries need documenting → architecture doc

Default T2 directories are `{spec}/` and `{design}/` (set during init, user can override).

## Creating T4 Files (Reference)

T4 files emerge during `/research` when comparing against external references.
Default directory is `{reference}/` (set during init, user can override).

Always register new T2/T4 files in MEMORY_INDEX.md under the relevant topic.

## Knowledge Lifecycle

Knowledge flows through the system in stages:

**Forward flow** (discovery → operational knowledge):
1. **Discover** — find a fact during a session
2. **Log** — record in captains_log.md (T3: what happened)
3. **Extract** — stable fact → appropriate T1 file (reusable knowledge)
4. **Index** — update MEMORY_INDEX.md so future sessions find it
5. **Promote** — if it changes behavior → CLAUDE.md directive or skill update (via `/optimize-harness`)

**Maintenance** (keep knowledge accurate):
6. **Update** — when a fact changes, rewrite the entry in-place (don't append)
7. **Retire** — when a fact is no longer true: remove from T1 file, remove from MEMORY_INDEX.md, note in captains_log.md why
8. **Audit** — `/lint-knowledge` checks for stale entries, orphan refs, contradictions

## Storage & Sync

Files live in two places: the **repo** (always available, version-controlled) and
optionally a **platform auto-memory** (auto-loaded at session start on platforms that
support it, e.g., Claude Code's `~/.claude/projects/*/memory/`).

| Tier | Repo location | Auto-memory | Why |
|------|--------------|-------------|-----|
| T0 | `{memory}/` | Optional | Small, always needed — benefits from auto-loading |
| T1 | `{memory}/` | Optional | Small, frequently needed |
| T2 | `{spec}/`, `{design}/` | No | Too large — loaded on demand by topic |
| T3 | `{dev_notes}/`, `{investigations}/` | No | Dynamic, append-heavy — grows too fast |
| T4 | `{reference}/` | No | Large analysis files — loaded via `/research` |

**If your platform has auto-memory** (Claude Code, etc.):
- Auto-memory is source of truth for T0 + T1
- Repo `{memory}/` is a synced copy for other agents and version control
- After updating T0/T1: sync auto-memory → repo

**If your platform does NOT have auto-memory** (Cursor, Aider, manual, etc.):
- Repo `{memory}/` is the sole source of truth
- Load MEMORY.md manually at session start (paste, `.cursorrules` ref, `read:` config, etc.)
