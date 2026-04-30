<!--
Skill Template: sync-harness-pull (subskill of sync-harness)
Pattern: Maintenance

PORTING INSTRUCTIONS:
1. Replace ALL {placeholder} variables — including {harness_builder} —
   with project-specific values.
2. SUBSKILL: port with sync-harness.md + sync-harness-push.md. Install
   alongside the router so the router can load it by path; do not expose
   as a top-level command. See sync-harness.md for the per-platform
   install table. (On Claude Code it WILL become a slash command; the
   "Do not invoke directly" warning + the CP1/CP2 preconditions in the
   file header are the defense.)
3. `---description---` frontmatter is a Claude Code convention — adapt
   command metadata to your tool's equivalent. The workflow below
   (phases, checkpoints, conflict handling, verification) is
   platform-agnostic.

This template is NOT ready to use as-is. It must be adapted.
-->

---
description: "Subskill of sync-harness. pull direction: portable builder → current harness. Assumes sync-harness.md has completed CP1 and CP2 with an existing builder."
---
# Sync Harness — Pull (builder → current)

**Subskill of `sync-harness`. Do not invoke directly.** Assumes
`sync-harness.md` is already loaded, CP1 (direction = pull) is confirmed,
and CP2 (builder scan) has found an existing builder. If no builder was
found, the router halted — pull has nothing to do.

The Interaction Contract (CP1-CP7) from the router applies here. Every
phase below operates IN MEMORY until CP6; disk writes happen only after
CP6 is explicitly approved.

---

## Phase 1: Read the builder

Load, without applying anything:
- `{harness_builder}/README.md`
- `{harness_builder}/harness-init.md`
- `{harness_builder}/POST_INIT.md`
- `{harness_builder}/PRINCIPLES.md`
- `{harness_builder}/memory_system.md`
- `{harness_builder}/workflow/` (recursive)
- `{harness_builder}/agents/` (recursive)
- `{harness_builder}/gates/` (recursive)
- `{harness_builder}/hooks/` (recursive)
- `{harness_builder}/memory/`, `{harness_builder}/spec/`, `{harness_builder}/design/`, `{harness_builder}/dev_notes/`, `{harness_builder}/test/` (tier-aware starters)
- `{harness_builder}/infra_templates/` (recursive — catalog + interview guides)
- `{harness_builder}/skill_templates/` (recursive — each skill is `<name>/SKILL.md`)

---

## Phase 2: Compare builder against current harness

For each template file, check the corresponding file in the current
harness. Classify:

| Class | Meaning |
|-------|---------|
| `new` | Template exists in builder, no counterpart in current harness |
| `improved` | Counterpart exists; builder version has additional/better content |
| `structural` | Builder layout has shifted (new category, renamed file, reorganized directory, workflow cycle change) |
| `diverged-intentional` | Current harness has project-specific customization the builder does not have — SKIP, do not offer as an "improvement" |
| `noop` | Already equivalent after placeholder substitution |

When classifying: if a difference looks like it might be an improvement
but also overlaps a known project customization, mark it `structural` and
flag for user review — do not silently reclassify.

**Classification review (Checkpoint CP4).** After the raw classification
is complete, present it to the user as a plain `file → class` list BEFORE
the summary table in Phase 3. The user may reclassify any row. This
catches silent misclassifications — especially `improved` items that
should have been `diverged-intentional` (project customization the user
wants to keep). When in doubt, demote to `diverged-intentional`.

---

## Phase 3: Per-improvement summary table

Present the candidate intake list as a table. One row per file, with a
1-2 line "What will change" — not a full diff.

```
# | Template                          | Target in current harness       | Class      | Structural? | What will change                               | Risk
--+-----------------------------------+---------------------------------+------------+-------------+------------------------------------------------+------
1 | skill_templates/resume/SKILL.md   | .claude/commands/resume.md      | improved   | no          | Adds workflow state stale-check step 6b        | low
2 | skill_templates/lint-memory/      | (missing)                       | new        | no          | New skill: cross-ref integrity audit           | low
  | SKILL.md                          |                                 |            |             |                                                |
3 | workflow/workflow.md              | WORKFLOW.md                     | structural | YES         | Full cycle adds mandatory PERF-CONFIRM step    | medium
```

`diverged-intentional` rows are listed in a separate "Skipped (project-specific)"
section so the user sees the filter working. `noop` rows are omitted.

---

## Phase 4: User selection

Prompt:
> Enter row numbers to apply (e.g. `1,3`), `all`, or `none`.
> Structural rows require a separate confirmation.

Rules:
- Never pre-select anything.
- Never accept `all` as the default.
- If the user picks structural rows, ask a second time:
  "Confirm structural changes to the current harness: Y/N".
- Allow the user to exclude specific rows ("all except 3").

---

## Phase 5: Preview and apply

For each selected row, show the actual diff that will be applied —
including the reverse of the portability filter that happens on inward
sync. Placeholder substitution uses values from `PROJECT.md §Project
Paths` (the same source of truth that `harness-init.md` populated at
setup time). The user sees the final text that will land in the
current harness.

**Conflict handling.** If the target file in the current harness has
been modified since the last `pull` / setup (detect via git blame,
timestamp, or content divergence from the pre-filtered builder version),
do NOT silently overwrite. Present the conflict to the user with both
versions and ask: keep local, take builder, or merge manually. Record
the choice in the apply report.

**Pre-write approval (Checkpoint CP6).** After the preview and any
conflict resolution, confirm the final set per row or batch. Nothing
touches disk before this checkpoint.

**Write approved files to disk.**

---

## Phase 6: Post-pull verification

After files land, audit the current harness to catch leaks the filter
reverse-substitution and intake process could miss:

1. **Placeholder substitution complete** — grep modified files for
   residual `{placeholder}` tokens (pattern `{[a-zA-Z_]+}`). Expect
   zero hits, or only genuine template markers inside documented
   examples. A leak means `PROJECT.md §Project Paths` is missing an
   entry — flag it and ask the user how to substitute before the file
   is used.
2. **Cross-reference resolution** — every internal link and relative
   path in pulled files resolves to a file that exists in the current
   harness. Dangling pointers are NOT auto-fixed — surface them in the
   CP7 report as "pulled `X` references missing `Y` — pull `Y` or edit
   `X`". This catches the case where a pulled skill depends on a gate
   the user chose not to pull.
3. **Skill / gate registration** — new skills landed in
   `.claude/commands/` (or your platform equivalent) appear in
   `CLAUDE.md §Skills`; new gates are referenced from the STOP gates
   table. Missing registrations go into the CP7 report as explicit
   user action items, not silent reminders.

**Post-write report (Checkpoint CP7).**
- Files created / modified / conflicts deferred.
- Verification results per check (residual placeholders / dangling
  refs / missing registrations).
- If any skill was added, remind the user to register it in `CLAUDE.md`
  §Skills and to run `/optimize-harness quick` so the index and triggers
  stay in sync.

---

## Pull Pitfalls

| Pitfall | Fix |
|---------|-----|
| Blind `pull` intake ("apply all") | Per-row selection. Never default to `all`. Never pre-select |
| Reclassifying a project customization as an "improvement" | `diverged-intentional` rows go to the Skipped section, never offered for intake |
| Full diff in the per-improvement table | Table shows 1-2 line summaries; full diffs appear in Phase 5 preview only |
| Silently overwriting a locally modified file on `pull` | Detect divergence before apply; surface as conflict and ask user how to resolve |
| Skipping CP4 classification review | Misclassified `improved` rows are the primary way project customizations get clobbered. CP4 is mandatory |
| Writing to disk before CP6 approval | All phases operate in memory; the write step is explicit and gated on CP6 |
| Forgetting to register a newly-pulled skill | Remind the user in the CP7 report to update `CLAUDE.md` §Skills and run `/optimize-harness quick` |
| Applying a structural row without a second confirmation | Structural = shape change. Always ask twice |
| Residual `{placeholder}` tokens left in pulled files | Phase 6 check 1 greps for `{[a-zA-Z_]+}` after write — leaks mean `PROJECT.md §Project Paths` is missing an entry |
| Dangling cross-references after partial intake (pulled skill depends on unpulled gate) | Phase 6 check 2 verifies internal links resolve in the current harness; dangling refs surface in CP7 as user action items |
| Silently leaving a newly-pulled skill unregistered in `CLAUDE.md` | Phase 6 check 3 makes registration an explicit check, not just a reminder |
