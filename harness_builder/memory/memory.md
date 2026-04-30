<!--
Starter Template: T0 Identity Memory (MEMORY.md)
Used by harness-init.md Step 7 to initialize the tier-0 identity file.
Replace ALL {placeholder} variables with project-specific values.
-->

# {project_name} — Agent Memory

> Tier 0: Identity + pointers. Always loaded at session start.

## Project Identity
{one_line_description}. {language}. M0 in progress.

## Current Status
- **Milestone**: M0 Foundation — IN PROGRESS
- **Tests**: see session_state.md for latest counts

## Memory Architecture

Memory lives in two tiers. Other project files (spec, design, logs) are
cited by memory but are NOT memory — see `architecture.md §1` for the
full taxonomy.

| Tier | Role | Location | Loading |
|------|------|----------|---------|
| **T0: Identity** | Who am I, what's the status | `{memory}/` | Every session start |
| **T1: Operational** | Bug patterns, validated rules | `{memory}/` | On demand via retrieval cues |

Other project roots referenced by memory cues (not memory tiers):

| Root | Contains | Loading |
|------|----------|---------|
{| `{spec}/` | Behavioral spec — WHAT/WHY | When working on a subsystem |}
{| `{dev_notes}/` | Session logs, plans, investigations | Debugging, resume |}
{| `{reference}/` | External comparisons | Via `/research` |}

<!-- Per the `{| ... |}` row-brace idiom (see harness-init.md §Skill Porting Protocol):
     Spec row applies if Step 2d accepted spec/ or design/. Dev notes always applies.
     Reference applies if reference codebase was captured in Step 1 Q9.
     Simple-app profiles delete braced rows. Otherwise strip `{|` and `|}` braces. -->

### Fixed Files (created at init)

| File | Tier | Location | Purpose |
|------|------|----------|---------|
| `MEMORY.md` | T0 | `{memory}/` | This file — identity, status, pointers |
| `MEMORY_INDEX.md` | T0 | `{memory}/` | Topic-organized retrieval index into all tiers |
| `gotchas.md` | T1 | `{memory}/` | Bug prevention patterns |
| `captains_log.md` | — | `{dev_notes}/` | Session narrative — what happened, key decisions |
| `session_state.md` | — | `{dev_notes}/` | Milestone tracking — current phase, test counts |

### Emergent Files
T1 topic files (e.g., `hardware.md`, `api_patterns.md`) are NOT pre-created.
The agent creates them when it discovers knowledge that is (1) needed repeatedly,
(2) not obvious from the code, (3) hard to rediscover.

**How to create**: Choose a descriptive name (`<topic>.md`), write to `{memory}/`,
add to §Tier 1 Files table above, add retrieval cues to MEMORY_INDEX.md.
If your platform has auto-memory, write there first then mirror to repo.

## Tier 1 Files

| File | Contains | When to Load |
|------|----------|-------------|
| `gotchas.md` | Bug prevention patterns | Before any code change |
| `gotchas_archive.md` | Retired gotcha entries (preserved reasoning) | When investigating a pattern that may have been seen before |
| `architecture.md` | Memory system blueprint (categories, tiers, layout, naming, canonical side, lifecycle) | When editing memory files or debugging memory ops |
| `content_contracts.md` | Per-file-kind grammar for memory surfaces | `/lint-memory contracts`, editing bookkeeping files |
| `memory_consolidation.md` | How memory stays coherent (compile/promote/correct/retire ops, cadence, thresholds) | `/consolidate-memory`, `/optimize-harness` |
| `feedback_README.md` | Feedback file convention, frontmatter contract, lifecycle | When writing or reviewing `feedback_*.md` files |
| `agent_lessons.md` | Cross-project transferable development insights | `/optimize-harness full`, retrospectives |
| `implementation_status.md` | Subsystem implementation tracking (status, test counts) | `/sync-docs`, milestone planning |
| `lessons_learned.md` | Unpromoted methodology insights | `/optimize-harness quick` |
<!-- Add rows as T1 files emerge -->

## Retrieval
**All retrieval cues are in MEMORY_INDEX.md** — topic-organized, cross-tier.
Load it when you need to find what to read before a task.
Before editing a domain or feature area, use it as a narrow recall query:
match feature, path, or behavior cues; read only matching memory pointers.
In your completion, name the matched pointer or say no durable memory matched.

When answering current project rules or policy, cite the MEMORY_INDEX cue or
memory file that led you there, plus the primary docs/source. This keeps memory
retrieval auditable without making memory duplicate the authoritative spec.

When the user asks you to read a durable doc/ref/spec/reference because it
matters to the work, add a MEMORY_INDEX.md retrieval row in the same session
unless the file is clearly transient. Good candidates: specs, architecture,
design notes, contracts, vendor/reference docs, and long-lived repo guidance.
Do not index test run logs, generated build output, one-off scratch notes, raw
command output, or temporary reports unless the user explicitly promotes them.

## Skills & Tools

| Skill | When | What |
|-------|------|------|
| `/resume` | Session start, compaction | Load state, confirm build, set direction |
| `/workflow` | Explicit user request | Pause, activate, or inspect workflow enforcement mode |
| `/test-unit` | After code changes | Build + run tests |
| `/review` | Feature complete | Code review (+1 self, +2 external) |
| `/commit` | Instead of raw `git commit` | Runs gates, drafts message |
| `/optimize-harness` | Lessons exist or milestone close | Harness self-optimization |
{| `/bypass-gate` | Explicit user authorization only | Mint one-shot gate-skip token; include only when native enforcement consumes bypass tokens |}
{| `/sync-memory` | After memory edits | AUTO-MEMORY mode only: sync auto-memory ↔ repo memory |}
{| `/lint-memory` | Milestone close | Memory consistency audit |}
{| `/consolidate-memory` | Feedback accumulated | Compile/promote/correct/retire ops |}
{| `/sync-docs` | Docs may be stale | Code -> docs consistency |}
<!-- Add rows as skills are created; strip {| ... |} wrappers for skills that
     were actually ported during init. -->

## Memory Hooks

If the selected platform supports background hooks and they were installed,
auto-sync and recall can run without manual invocation. On platforms without
real-time hooks, use the native procedure/commit-gate fallback documented in
the procedure manifest.

| Hook | Trigger | What it does |
|------|---------|-------------|
{| `memory_sync.mjs` | Every Edit/Write/ApplyPatch to memory paths | AUTO-MEMORY mode: auto-syncs canonical→mirror; flags wrong-direction edits |}
{| `recall.mjs` | Prompt/edit path + compact reset | Emits sparse keyword hints from MEMORY_INDEX.md into context |}
{| `recall_on_error.mjs` | Real failed tool/shell event with known code | Soft recall nudge for known error codes |}
{| `pre_compact_save.mjs` | Before context compaction, if platform supports it | Snapshots working state |}

See `memory_system.md §Wiring` for registration details.

**Rule**: If a skill exists for your task, USE IT. Don't reconstruct steps from memory.

## User Preferences
<!--
  Populated as preferences are discovered during sessions.
  Each entry is a one-line link to a feedback_<topic>.md file in {memory}/
  (or auto-memory if your platform has one). Example:

  - [Smoke test definition](feedback_smoke_test_definition.md) — "smoke" = unit + integration, never just integration
  - [Update = rewrite](feedback_update_means_rewrite.md) — read fully, rewrite in-place; never append

  See memory_system.md §Feedback File Lifecycle for the full capture → promotion flow.
-->
