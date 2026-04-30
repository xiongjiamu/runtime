<!--
Skill Template: sync-harness (router)
Pattern: Router (dispatches to Maintenance-pattern subskills)

PORTING INSTRUCTIONS:
1. Replace ALL {placeholder} variables with project-specific values
2. Set {harness_builder} to the builder path used in your project
   (e.g., harness_builder/, tools/harness_builder/)
3. Adjust the scan paths in Phase 1 if your project keeps the builder
   outside the repo root
4. Port both subskills alongside this file — they are NOT optional:
     - sync-harness-push.md   (current → builder)
     - sync-harness-pull.md   (builder → current)
5. Install into your platform's skill/command discovery mechanism:
     - Claude Code:       .claude/commands/{name}.md (becomes a slash command)
     - Cursor / Windsurf: a prompt template the agent can load
     - Aider:             a convention file
     - Other:             whatever your tool uses for skill discovery
   See {harness_builder}/README.md §Platform Support for the full table.
6. $ARGUMENTS (below) and the `---description---` frontmatter are Claude Code
   conventions. On other platforms, adapt argument handling and command
   metadata to your tool's equivalent. Everything else in this skill — the
   git metaphor, the Interaction Contract, Phase 1 scan, dispatch, and the
   subskills — is platform-agnostic and works unchanged on any agent that
   can read files, pause for user input, and write files on approval.

This template is NOT ready to use as-is. It must be adapted.
-->

---
description: "Sync methodology between current harness and the portable builder. push = current → builder, pull = builder → current. Interactive throughout — no autonomous runs."
---
# Sync Harness — Bidirectional Methodology Sync (router)

Git metaphor: the portable `harness_builder` is the shared **remote**;
the current project harness is the **local** copy. `push` sends
generalized improvements up (always filtered for portability); `pull`
brings improvements down (selective, user picks every row). This
router parses the argument, runs the Interaction Contract and the
builder scan, then dispatches to exactly one subskill so each run
loads only the half it needs.

## Arguments

$ARGUMENTS — one of:
- `push` — current → builder
- `pull` — builder → current
- (no argument) — **Checkpoint CP1**: ask the user
  > Which direction?
  > 1. `push` — send improvements from this project's harness up to the portable builder
  > 2. `pull` — bring improvements from the portable builder down into this project's harness

Never default. The two directions have opposite portability rules and
cannot be silently combined.

---

## Interaction Contract — Never Run Autonomously

Human-in-the-loop BY DESIGN. A bad `push` leaks project content into
the shared builder — the cost is far higher than waiting for a user
decision. The agent MUST pause at every applicable checkpoint below.
Branches silent on a checkpoint are skipping it by design, not by
omission. If any checkpoint cannot be reached (no user available,
ambiguous input, conflicting answers), HALT and report — never proceed
on a default for anything that writes to disk. Every phase in the
subskills operates IN MEMORY until CP6; disk writes happen only after
CP6 is explicitly approved.

| # | Checkpoint | Applies to | Agent presents | User does |
|---|-----------|------------|----------------|-----------|
| CP1 | Direction | always | `push` vs `pull` choice (if no argument) | Picks one |
| CP2 | Scan result | always | Which builder was found (or that none was) | Confirms target; picks one if ambiguous |
| CP3 | CREATE scope interview | push + CREATE only | Q1-Q6: target path, categories, per-skill generality call, per-gate generality call, `POST_INIT.md`/`PRINCIPLES.md` source, starter SHAPE confirmation | Answers every question; overrides defaults |
| CP4 | Classification review | push + UPDATE, pull | Raw file-by-file class table BEFORE any summary (`content`/`structural`/`project-only`/`noop` for push UPDATE; `new`/`improved`/`structural`/`diverged-intentional`/`noop` for pull) | Confirms or reclassifies any row |
| CP5 | Filter ambiguity | push only | Every item the Generality test flags as uncertain, ONE AT A TIME (pull does not run the Generality test) | keep / generalize / omit |
| CP6 | Pre-write approval | always | Final set of files to write, with diffs | Approves per row or batch |
| CP7 | Post-write report | always | Verification results + list of files actually written | Acknowledges; may request rollback |

---

## Phase 1: Scan and dispatch

After CP1, look for a builder at one of:
- `{harness_builder}/` (configured path)
- `harness_builder/`, `tools/harness_builder*/`

Report the scan result to the user (**Checkpoint CP2**), then dispatch
per the table below. The router runs no phase beyond the scan — all
per-direction work happens in the subskill, and the router exits after
handing off.

| Direction + scan | Subskill | Entry | Notes |
|------------------|----------|-------|-------|
| `push` + NONE | `sync-harness-push.md` | Phase 2a (CREATE) | Materialize a new builder from the current harness |
| `push` + EXISTS | `sync-harness-push.md` | Phase 2b (UPDATE) | Diff current harness against existing builder |
| `push` + AMBIGUOUS | — | — | Ask user which builder to target, then retry as EXISTS |
| `pull` + EXISTS | `sync-harness-pull.md` | Phase 1 | Read builder, compare, classify, intake |
| `pull` + NONE | — | — | HALT: nothing to pull from |
| `pull` + AMBIGUOUS | — | — | Ask user which builder to target, then retry as EXISTS |

---

## Router-level Pitfalls

| Pitfall | Fix |
|---------|-----|
| Defaulting to a direction when no argument given | CP1 is mandatory — the two directions have opposite portability rules |
| Skipping CP2 because "the builder is obviously there" | An ambiguous or unexpected scan changes which subskill runs |
| Running both directions in one invocation | Each run picks exactly one. A bidirectional merge is two separate runs with a review in between |
| Loading both subskills at once | Load only the one dispatch selects — the split exists to keep context small |
| Treating the Interaction Contract as advisory in subskills | CP1-CP7 apply across subskills; a subskill that skips an applicable checkpoint is broken |
