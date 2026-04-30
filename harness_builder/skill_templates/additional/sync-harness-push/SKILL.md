<!--
Skill Template: sync-harness-push (subskill of sync-harness)
Pattern: Maintenance

PORTING INSTRUCTIONS:
1. Replace ALL {placeholder} variables — including {harness_builder} —
   with project-specific values.
2. SUBSKILL: port with sync-harness.md + sync-harness-pull.md. Install
   alongside the router so the router can load it by path; do not expose
   as a top-level command. See sync-harness.md for the per-platform
   install table. (On Claude Code it WILL become a slash command; the
   "Do not invoke directly" warning + the CP1/CP2 preconditions in the
   file header are the defense.)
3. `---description---` frontmatter is a Claude Code convention — adapt
   command metadata to your tool's equivalent. The workflow below
   (phases, checkpoints, filter, verification) is platform-agnostic.

This template is NOT ready to use as-is. It must be adapted.
-->

---
description: "Subskill of sync-harness. push direction: current harness → portable builder. Assumes sync-harness.md has completed CP1 and CP2."
---
# Sync Harness — Push (current → builder)

**Subskill of `sync-harness`. Do not invoke directly.** Assumes
`sync-harness.md` is already loaded, CP1 (direction = push) is confirmed,
and CP2 (builder scan) has produced one of:
- NONE — no builder found → enter Phase 2a (CREATE)
- EXISTS — exactly one builder → enter Phase 2b (UPDATE)

The Interaction Contract (CP1-CP7) from the router applies here. Every
phase below operates IN MEMORY until CP6; disk writes happen only after
CP6 is explicitly approved.

---

## Phase 2a: CREATE (no builder found)

Goal: materialize a new builder whose *shape* matches the canonical shipped
layout, whose *content* is filtered from the current harness.

**Before any build step: run the CREATE scope interview (Checkpoint CP3).**
Ask the user each of the following and record the answers. Do NOT proceed
to the build steps until every question is answered:

- **Q1. Target path** for the new builder (default: `{harness_builder}`).
- **Q2. Categories to port.** Present the list
  `{skills, gates, hooks, agents, starters, workflow, interview_guides}`
  and confirm each. Skipped categories leave empty slots in the final
  report — do not back-fill them silently.
- **Q3. Per-skill generality call.** For each file in `.claude/commands/`,
  present the file name and a one-line purpose; ask "general (port) or
  project-specific (omit)?". Project-specific skills are NEVER ported.
- **Q4. Per-gate generality call.** Same question for each file in
  `.claude/gates/`.
- **Q5. `POST_INIT.md` / `PRINCIPLES.md` source.** Offer two options:
  (a) copy from a cached original builder (if a location is known),
  (b) regenerate fresh from current harness decisions. User picks one.
- **Q6. Starter SHAPE confirmation.** For each starter
  (`session_state.md`, `captains_log.md`, `gotchas.md`, `lessons_learned.md`,
  `memory.md`, `memory_index.md`, etc.), confirm that only the scaffold
  — section headers, placeholders, empty tables — is extracted. Project
  content is NEVER copied.

**Build steps (operate IN MEMORY until CP6):**

1. **Use the canonical file manifest as the target shape.** The manifest
   below is the canonical BASELINE, not a ceiling. Each file is classed as:
   - `required` — canonical must-have. Missing files are flagged at CP6;
     the user may confirm "skip" per-row (not hard-blocked — a project may
     legitimately not need a given skill), but every skipped required file
     is recorded in the CP7 report.
   - `interview-driven` — user-selected during Q3/Q4 (per-skill and
     per-gate generality calls). Absent files appear in the CP7 report as
     "deliberately omitted", not as errors.
   - **Extensions beyond this manifest ARE allowed.** Projects often ship
     additional skills, gates, or starters. How extensions are confirmed
     depends on mode: in CREATE (Phase 2a), they are opted in per-file
     during the CP3 scope interview (Q3/Q4 per-skill / per-gate generality
     calls). In UPDATE (Phase 2b), they enter the diff as `structural`
     rows and require a second confirmation at CP4, same as any other
     structural change.

   ```
   top-level         (req): README.md, harness-init.md, POST_INIT.md,
                            PRINCIPLES.md, memory_system.md

   workflow/         (req): workflow.md
   agents/           (req): reviewer.md, test_auditor.md
   gates/            (req): commit.md, integration.md, proactive-review.md,
                            research.md, test-audit.md

   hooks/docs/       (req): porting_guide.md
   hooks/claude-code/ (int): see hooks/docs/porting_guide.md §Hook Compatibility
                             Matrix for the full menu (req vs int per hook).
                             Platform-specific; may be git hooks / CI / other.

   memory/           (req): memory.md, memory_index.md, gotchas.md,
                            lessons_learned.md
   memory/           (int): agent_lessons.md, implementation_status.md
   dev_notes/        (req): captains_log.md, session_state.md, master_plan.md,
                            milestone_readme.md
   dev_notes/        (int): captains_log_index.md
   design/           (int): architecture.md, design_decisions.md
   spec/             (int): spec.md
   test/             (int): test_plan.md

   infra_templates/  (req): INDEX.md
     interview_guides/ (req): categories.md

   skill_templates/  (req): INDEX.md
     resume/            (req): SKILL.md       # session
     test-unit/         (req): SKILL.md       # validation
     review/            (req): SKILL.md       # validation
     optimize-harness/  (req): SKILL.md       # harness
     sync-harness/      (req): SKILL.md       # harness (router)
     sync-harness-push/ (req): SKILL.md       # harness (subskill)
     sync-harness-pull/ (req): SKILL.md       # harness (subskill)
     lint-memory/       (req): SKILL.md       # harness
     sync-docs/         (req): SKILL.md       # harness
     test-router/       (int): SKILL.md       # validation
     test-perf/         (int): SKILL.md       # validation
     test-audit/        (int): SKILL.md       # validation
     deploy/            (int): SKILL.md       # validation
     research/          (int): SKILL.md       # investigation
     debugger/          (int): SKILL.md       # investigation
     perf-diagnose/     (int): SKILL.md       # investigation
     perf-tune/         (int): SKILL.md       # optimization

   Legend: (req) = required, (int) = interview-driven
   Categories (session / validation / investigation / optimization / harness)
   are logical groupings, NOT directories — skills live flat under
   skill_templates/<name>/SKILL.md.
   ```

   Missing slots: leave empty and list in the final report — do not
   fabricate content.

2. **Slot current content into the shape.** Operational files (skills,
   gates, hooks, agents) port body as-is — Phase 3 strips project
   specifics. Starters port SHAPE only (headers, placeholders, example
   rows) — never real session history, memory contents, or lessons.

   Paths below are Claude Code conventions; substitute your platform's
   equivalents (Cursor prompt templates, Aider convention files, git
   hooks / CI, etc.) where noted.

   | Source in current harness | Destination in builder |
   |---------------------------|------------------------|
   | `.claude/commands/<name>.md` | `skill_templates/<name>/SKILL.md` (flat; categories are logical, not directories) |
   | `.claude/gates/*.md` | `gates/` |
   | `.claude/hooks/workflow/*.cjs` | `hooks/claude-code/` |
   | `agents/*.md` (custom role definitions, if any) | `agents/` |
   | Starter SHAPE from `{memory}/` (T0/T1) | `memory/` |
   | Starter SHAPE from `{spec}/` | `spec/` |
   | Starter SHAPE from `{design}/` | `design/` |
   | Starter SHAPE from `{dev_notes}/` | `dev_notes/` |
   | Starter SHAPE from `{test_dir}/TEST_PLAN.md` | `test/test_plan.md` |
   | `WORKFLOW.md` | `workflow/workflow.md` |
   | `{memory}/MEMORY.md` system description | `memory_system.md` (builder root) |
   | Setup interview questions used by this project | `infra_templates/interview_guides/categories.md` |

3. **Generate `harness-init.md`.** Derive the interview steps from what
   this project actually asked. Do NOT copy project-specific answers.

4. **Generate `POST_INIT.md` and `PRINCIPLES.md`.** These do not exist in
   the current harness (they are builder-only files), so they must be
   generated. Two sources are acceptable, in order of preference:
   - A cached copy of the original builder the current harness was set up
     from (look in git history, the project's dependency cache, or the
     path the user originally downloaded from).
   - Fresh generation from the current harness's decisions and
     methodology — `POST_INIT.md` from the native-unfolding steps the
     project went through, `PRINCIPLES.md` from the standing directives
     in `CLAUDE.md`.
   Never omit these files — they are canonical and required for a valid
   builder.

5. **Proceed to Phase 2c (Finalize).**

---

## Phase 2b: UPDATE (builder found)

Goal: update the existing builder with improvements from the current
harness, without rewriting it and without losing the builder's portable
shape.

1. **Diff current harness against builder, file-by-file.** Use the same
   source→destination mapping table from Phase 2a step 2 to pair every
   current-harness file with its builder counterpart.

   **Before diffing: check the existing builder against the canonical
   manifest (Phase 2a step 1).** Two cases to handle:
   - `required` files MISSING from the builder → enter the Phase 2b diff
     as `structural` rows (fix: add them from the current harness this
     run, subject to the usual filter + CP4 + CP6 gates).
   - Extension files present in the builder but NOT in the manifest and
     NOT produced from the current harness this run → leave them
     untouched and list them in the CP7 report as "extensions preserved".
     UPDATE must never strip user extensions silently — if the user
     wants to remove an extension, that's a separate explicit action.

   For each pair:
   - Read both files.
   - Apply the reverse of the portability filter to the builder version
     in memory (substitute `{placeholder}` → project values from
     `PROJECT.md §Project Paths`) before comparing — otherwise every
     file will look "different" just because of placeholders.
   - Classify the real difference:

   | Class | Meaning |
   |-------|---------|
   | `content` | Improvement inside an existing file (new step, clearer pitfall, better example) |
   | `structural` | New file, removed file, renamed/moved file, workflow cycle change, directory reorganization, new category of skill/gate |
   | `project-only` | Difference is a project-specific customization that must NOT go to the builder (filtered by Phase 3) |
   | `noop` | Files already equivalent after placeholder substitution |

2. **Classification review (Checkpoint CP4).** Before producing the summary
   table, present the raw classifications to the user as a plain list
   (`file → class`). Allow the user to reclassify any row. Misclassification
   is the single biggest failure mode of this subcommand — the `content` vs
   `project-only` call decides whether a customization leaks into the builder
   — so the user MUST see and approve it. When in doubt, demote to
   `project-only`.

3. **Present a summary table** to the user:

   ```
   # | File                              | Class       | Structural? | Summary
   --+-----------------------------------+-------------+-------------+---------------------------
   1 | skill_templates/review/SKILL.md   | content     | no          | Added "multi-round" step
     |                                   |             |             | to Step 5
   2 | workflow/workflow.md              | structural  | YES         | Full cycle adds PERF-CONFIRM
     |                                   |             |             | as mandatory (was optional)
   3 | skill_templates/optimize-harness/ | content     | no          | New pitfall row about
     | SKILL.md                          |             |             | forgotten {placeholders}
   ```

4. **Row selection.** User picks which rows to carry forward.
   - Content rows: user confirms as a batch or by row numbers.
   - Structural rows: require a separate confirmation
     ("Confirm structural changes to the builder: Y/N"). Structural changes
     alter the shape other projects will inherit — never slip them in.
   - `project-only` rows are never offered — they are reported as
     "filtered out" so the user can see the filter is working.
   This is a scope decision, not CP6; selected rows are still subject to
   the filter and the final pre-write approval below.

5. **Proceed to Phase 2c (Finalize).**

---

## Phase 2c: Finalize — common tail for CREATE and UPDATE

All steps operate IN MEMORY until CP6; disk writes happen only after
CP6 is explicitly approved.

1. **Run Phase 3 (portability filter + Generality test)** on the
   in-memory set. Escalate every ambiguous item to CP5 — one question
   per item, never batched.
2. **Run Phase 4 (verification)** on the filtered result.
3. **Pre-write approval (Checkpoint CP6).** Present the final list
   with a one-line summary per file and diffs available on request.
   User approves per row or batch. Files not approved are discarded.
   Nothing has touched the filesystem before this checkpoint.
4. **Write approved files to disk.** On UPDATE, never rewrite an
   unchanged file.
5. **Post-write report (Checkpoint CP7).** Present verification results
   and the full list of files actually written, including slots left
   empty (CREATE: content rejected or slot absent; UPDATE: `required`
   files explicitly skipped at CP6).

---

## Phase 3: Portability filter (MANDATORY on every push)

Strip project-specific content from every file going into the builder.
Not optional — skipping this is the failure mode this skill prevents.

Strip / replace:

| Kind | Action |
|------|--------|
| Project name, team name, platform/vendor names | → `{project_name}`, `{platform}` |
| Absolute paths, repo-specific directories | → `{memory}`, `{dev_notes}`, `{spec}`, `{design}`, `{investigations}`, `{implementation}`, `{harness_builder}`, `{test_dir}` |
| Project-specific skills (domain-specific debuggers, vendor tools) | Omit entirely — do not port |
| Project-specific thresholds (perf budgets, test counts, session numbers, memory sizes) | Replace with placeholder or clearly-marked example value |
| Project-specific CONTENT inside gotchas.md, lessons_learned.md, evidence files | Omit the content; keep the empty scaffold template |
| Auto-memory slug paths | → generic `~/.claude/projects/{slug}/memory/` |
| Git remotes, CI URLs, internal hostnames | Omit or → `{ci_url}` |
| Hardcoded hook paths tied to this repo layout | → `{hook_path}` or relative path |
| Domain-specific technical vocabulary (hardware names, vendor APIs, framework-specific terms, domain jargon baked into examples or pitfalls) | → `{domain_term}` / `{vendor_api}` / rewrite the example in generic terms |

**Verify the filter worked (pattern sweep):** `grep` every modified
file for zero hits on (a) literal project name, absolute repo path
prefix, platform-specific identifiers; (b) bare numeric thresholds that
used to be project-specific; (c) known domain vocabulary from Q3/Q4 and
the scope interview. Report leaks and stop before writing if any found.

**Generality test (semantic filter, runs AFTER the pattern sweep).** For
every surviving line, ask: *could this advice, example, or rule apply
to a project that is NOT this one?* If "no" or "not obviously", the line
is project-specific and must be stripped or generalized. Pattern filters
catch literals; this test catches methodology leaks they cannot see.

Rules:
- **Err toward OMISSION when in doubt.** The filter prevents leaks, it
  doesn't preserve content.
- **Escalate ambiguities to CP5 one at a time.** Present the line and
  its context, ask "keep / generalize / omit?". Never batch — batched
  prompts produce rubber-stamp approvals and defeat the test.
- **Record decisions and reuse within the run** — if the same line or
  pattern recurs, don't re-ask.

---

## Phase 4: Post-push verification

Builder-scoped integrity audit (inspired by `lint-memory` but
operating on template structure, not on project memory):

1. **Placeholder coverage** — every `{placeholder}` in modified content
   is explained in the file's `PORTING INSTRUCTIONS` header or listed
   in `infra_templates/INDEX.md` / `skill_templates/INDEX.md`.
   Undocumented placeholders are loopholes.
2. **Orphan check** — every file in the builder is referenced from
   `README.md`, `harness-init.md`, or an INDEX.md.
3. **Cross-reference integrity** — every internal link and relative
   path in modified files resolves.
4. **INDEX.md freshness** — new skill directories in `skill_templates/`
   are listed in `skill_templates/INDEX.md`; new template files anywhere
   else in the builder (e.g. `gates/`, `hooks/`, `memory/`, `spec/`,
   `design/`, `dev_notes/`, `test/`, `workflow/`, `agents/`) are listed
   in `infra_templates/INDEX.md` with the correct path and purpose.
5. **Portability leak re-check** — re-run the Phase 3 grep sweeps over
   the full modified set as a safety net.
6. **Canonical coverage** — every `required` file from the Phase 2a
   manifest exists in the builder OR was explicitly skipped at CP6.
   Absent `interview-driven` files appear in the CP7 report as
   "deliberately omitted". Extension files (present but not in the
   manifest) appear as "extensions preserved" — allowed, but the user
   must have confirmed them at CP4 as structural additions if added
   this run.

CP7 report includes: created / modified / unchanged files, structural
changes, filter leaks fixed, per-check verification results, and any
slots left empty (required skipped at CP6, interview-driven omitted,
or source content absent).

---

## Push Pitfalls

| Pitfall | Fix |
|---------|-----|
| Running `push` without the portability filter | Phase 3 is mandatory — never skip, even for "obviously safe" edits |
| Bringing a project-specific skill into the builder | Filter strips it; if in doubt, omit |
| Silent structural change to the builder | Structural rows in Phase 2b need a second confirmation before apply |
| Losing `{placeholders}` on outward sync | Filter re-inserts them; verify with grep for absolute paths, project name, numeric thresholds |
| Renaming files to project conventions while pushing | Builder stays generic. Rename on pull, not push |
| Dropping `POST_INIT.md` or `PRINCIPLES.md` during CREATE | Both are canonical — always present in a new builder, even if regenerated |
| Copying the project's real session history / memory into builder starters | Starters port SHAPE only — headers, placeholders, empty scaffolds. Never session content |
| Treating `{placeholder}` differences as real diffs in Phase 2b | Apply the reverse filter to the builder version in memory before comparing |
| Batching ambiguity decisions in the Generality test | One question per uncertain item; batching produces rubber-stamp approvals |
| Writing to disk before CP6 approval | All phases operate in memory; the write step is explicit and gated on CP6 |
| Methodology leaks or domain vocabulary the pattern filter cannot see | Phase 3 strip table has rows for both; Generality test is the semantic backstop and escalates ambiguities to CP5 |
| Skipping the CREATE scope interview "because defaults are fine" | Q1-Q6 are mandatory — per-skill and per-gate generality calls are the point of the interview |
| Producing a sparse builder because the current project lacks canonical files | Phase 2a step 1 manifest defines the canonical baseline; CP6 flags missing `required` files for explicit per-row skip; Phase 4 check 6 verifies coverage |
| Silently stripping user extensions from an existing builder during UPDATE | Phase 2b step 1 pre-check preserves extensions beyond the manifest; they appear in CP7 as "extensions preserved" |
| Treating the canonical manifest as a hard ceiling that blocks legitimate project-specific additions | Extensions ARE allowed — in CREATE via the CP3 scope interview (Q3/Q4), in UPDATE via CP4 structural rows with second confirmation |
