# Changelog

All notable changes to the Harness Builder are documented here.
Format follows [Keep a Changelog](https://keepachangelog.com/).

---

## [Unreleased]

### Fixed
- Added `INIT.md` as the setup entrypoint. It extracts the README quick start
  into exact operator/setup-agent prompts, requires confirmation at init and
  post-init step boundaries, and defines a benchmark mode that may assume
  yes/default while still recording each confirmation point.
- Test evidence markers now require command/evidence provenance. The shipped
  marker records unit and secondary-test provenance fields, commit gates reject
  bare unit timestamps, and the `/test-unit` template captures a log path before
  stamping state.
- Native git gate now treats staged deletions as verification-relevant, includes
  harness/platform surfaces in its default scope, requires distinct +1/+2 review
  provenance, and ships a matching `mark-review-pass.cjs` helper.
- Claude Bash test fallback now requires an explicit exit code 0 before stamping
  unit-test evidence.
- Native procedure discovery now has a manifest/router template and init/post-init
  checks require it to classify mandatory, conditional, subprocedure, and
  compatibility-only procedures.
- Memory setup now includes REPO-ONLY lint checks, explicit architecture-file
  audit requirements, and a standing durable-reference indexing directive in
  resident rules, MEMORY.md, MEMORY_INDEX.md, and architecture guidance.
- Review procedure template now stamps native +1/+2 review evidence when the
  native git gate is adopted, and `/lint-memory` is mode-aware so REPO-ONLY
  installs do not require AUTO-memory mirror checks.
- Workflow effectiveness review now requires executable backing for stated
  workflow/domain claims, and compatibility-only procedures must be omitted or
  reduced to non-executable status notes.
- `optimize-harness`, `consolidate-memory`, and `lint-memory` templates now use
  native procedure/helper placeholders and memory-mode-specific feedback roots
  instead of active Claude/AUTO-memory assumptions.
- POST_INIT native enforcement now requires an explicit capability statement
  separating real-time, commit-time, and procedure-only coverage.
- POST_INIT native verification now requires active project harness files to be
  scrubbed of builder/setup provenance after unfolding.
- Builder lifecycle now treats `harness_builder/` as setup input rather than a
  target-project artifact, keeps cleanup as a final POST_INIT responsibility
  instead of an init-time failure.
- `reconcileWithGit()` now runs noninteractive git reads with stdin ignored so
  stale edit debt can reconcile reliably in generated harnesses.
- Native git gate now supports a memory integrity command for staged
  memory-only changes, and POST_INIT verification checks broken memory links,
  unindexed durable memory data, support-only allowlists, and memory-mode
  boundary violations.
- Native review evidence now records and validates external-review source and
  clean verdict metadata. The marker/gate reject same-context, fallback,
  limited, unavailable, or "no separate reviewer" provenance instead of allowing
  weak +2 review records to satisfy the commit gate.
- Native external-review validation now also checks evidence file bodies for
  weak-provenance disclaimers, and builder setup/review guidance forbids
  stamping benchmark/operator confirmation as a real +2 review artifact.
- Native git gate setup now treats the pre-commit wrapper as the canonical
  preflight command for generated commit procedures, avoiding direct evaluator
  runs that omit wrapper-provided memory-integrity and bypass environment.
- `INIT.md` now requires target cwd/git-root verification before any setup
  writes and an early progress record, reducing the risk of accidentally
  unfolding a sample harness into the builder repository itself.
- Native git gate helpers now fail fast unless `WORKFLOW_STATE_PATH` is
  explicitly configured, preventing accidental `.harness/` fallback state
  creation. The native git gate template also ships `mark-test-pass.cjs`.
- Native git gate scaffolds are now documented as security-critical helpers.
  Init and post-init guidance forbids shortening/reimplementing them during
  unfolding unless the replacement proves capability parity for state-path
  explicitness, staged freshness, memory integrity, weak review provenance,
  bypass semantics, bounded git reads, and atomic/locked marker writes.
- Native git gate direct runs now warn when no staged verification-relevant
  files are evaluated but unstaged verification-relevant changes exist, reducing
  misleading manual readiness checks without changing commit-scope semantics.
- Post-init final verification now requires machine-checkable bounded cleanup:
  no temporary builder package, no fallback `.harness/`, no empty setup-only
  native directories, `git status --short` evidence, and timestamp/elapsed-time
  reporting.
- Knowledge-capture guidance now requires durable rule changes to update every
  retrieval surface that encodes the rule, including memory, MEMORY_INDEX cues,
  domain/spec docs, workflow/procedure reminders, and architecture recall
  examples.
- Native git gate now ships `recalculate-state.cjs` so POST_INIT Step 3 can
  copy/configure a bounded advisory state recalculator instead of asking setup
  agents to invent one during unfolding.
- POST_INIT Step 3 now forbids stamping authoritative self/external review
  evidence merely to prove marker plumbing; review marker smoke tests must use
  temporary state or expected-rejection fixtures. Native review weak-provenance
  checks now reject post-init, benchmark/operator, setup-agent, and helper
  plumbing evidence.
- README is now a concise builder/package overview instead of a duplicate setup
  walkthrough, and INIT explicitly tells setup agents to read README before
  executing the unfolding procedure.
- INIT now has an explicit Verbatim Prompt Rule: prepared prompt blocks must be
  copied word-for-word and line-for-line, with only builder-path prefix
  substitution allowed.
- POST_INIT now mirrors the same Verbatim Prompt Rule for every `User prompt`
  block and states that Goal/Expected outcome text is operator-side
  verification context, not prompt text to improvise around.
- INIT and POST_INIT now close the "run/continue the file" loophole: direct
  requests still require identifying the next prepared prompt, quoting it
  exactly, and waiting for confirmation instead of inferring a shorter task.
- Native `mark-test-pass.cjs` now fails closed for authoritative unit-test
  evidence unless the unfolded project configures an accepted command regex and
  passing-evidence regex, preventing arbitrary existing files from clearing test
  debt.
- Native `mark-test-pass.cjs` now clears `test_pending` when authoritative unit
  evidence is stamped.
- Native commit evaluation now reads workflow state and repo-local review
  evidence from the staged commit/index, preventing unstaged state or evidence
  files from satisfying the gate for a commit that will not contain them.
- Harness sync templates are removed from the unfolding/integration path for
  this release. They are retained only under `skill_templates/additional/` as
  disconnected additional material and are not counted by skill inventory,
  manifests, workflow docs, or post-init checks.
- INIT now provides exact initial setup confirmation text so setup agents do not
  invent a confirmation phrase before running `harness-init.md`.
- INIT now requires the pre-write isolation report to be printed before the
  setup agent may request initial setup confirmation.

## [0.3.4] — 2026-04-24

### Fixed
- **memory_system.md**: AUTO-MEMORY mode description now correctly states T1
  files are repo-canonical (was incorrectly claiming auto-memory is source of
  truth for T0 + T1); "Creating T2/T4 Files" section renamed to "Creating
  Companion Root Files" (companion roots are project artifacts, not memory tiers)
- **memory_index.md**: Feedback by Context table rows moved outside HTML comment
  block — consumers could grep the heading but never found the table structure
- **README.md**: `implementation_status.md` tier label corrected T0 → T1
- **POST_INIT.md**: Step 3b report tier list `T0 / T1 / T2 / T3 / T4` →
  `T0 / T1 + companion roots`
- **harness-init.md**: Directive #11 moved to correct position after #10 (was
  inserted between #8 and #9); architecture.md reference expanded from `§5`
  to `§3 layout, §4 naming, §5 canonical side`
- **memory.md**: Fixed Files table `captains_log.md` and `session_state.md`
  tier labels changed from `T3` to `—` (companion root files, not memory tiers)
- **workflow.md**: Added spec-correction trigger row to Knowledge Capture table
- **debugger/SKILL.md**: Step 6.2 now specifies canonical side for MEMORY.md
  writes (auto-memory in AUTO-MEMORY mode, `{memory}/` in REPO-ONLY)
- **PRINCIPLES.md**: `§10b` → `§11` to align with CLAUDE.md directive numbering

## [0.3.3] — 2026-04-24

### Added
- **KNOWLEDGE-CAPTURE** step in both workflow cycles (full + lite) — the memory
  write path was entirely missing; agents now have explicit triggers for when and
  where to write learned knowledge
- **Directive #11 (Knowledge Capture)** in the CLAUDE.md template universal
  directives table — routes by type: bug pattern → `gotchas.md`, methodology →
  `lessons_learned.md`, user correction → `feedback_*.md`, undocumented behavior
  → emergent T1 file; points agent at `architecture.md §5` for canonical-side
  routing
- **PRINCIPLES.md §10b** — full rationale for knowledge capture as a standing
  principle ("write-side discipline is what makes the read-side useful")
- Knowledge Capture section in `workflow/workflow.md` with 6-row trigger table,
  format guidance, index reminder, and architecture.md blueprint routing for
  write destinations (§3 layout, §4 naming, §5 canonical side)
- Debugger skill Step 6 fleshed out with 5-point write checklist (was a bare
  heading with no body)

### Fixed
- All shipped T1 memory files now indexed in `memory_index.md` (7 were missing:
  `architecture.md`, `content_contracts.md`, `memory_consolidation.md`,
  `gotchas_archive.md`, `feedback_README.md`, `agent_lessons.md`,
  `implementation_status.md`)
- `memory.md` Tier 1 Files table now lists all shipped T1 starters (was only
  `gotchas.md` + `lessons_learned.md`)
- Commented scaffold in `memory_index.md` restructured so grep-based lint
  cannot match template rows as live references
- `### Feedback by Context` heading moved outside HTML comment block so consumers
  that grep for it can find it on a fresh bootstrap
- Stale tier references fixed in 4 more files: `POST_INIT.md` (T0–T4 → T0/T1),
  `harness-init.md` (§Five Tiers section ref removed), `resume/SKILL.md`
  (5-tier → tiered, T0 row reordering), `memory_consolidation.md` (T0-T4 →
  T0/T1, "five categories" → "categories")
- `memory/README.md` — "five-category taxonomy" → "category taxonomy"

## [0.3.2] — 2026-04-23

### Fixed
- Bootstrap memory coherence: shipped starter set now passes its own
  index/orphan expectations on day zero (dogfood review finding H1)
- Commented scaffold lint noise reduced (dogfood review finding H3)
- Remaining stale 5-tier references cleaned

## [0.3.1] — 2026-04-23

### Fixed
- **MultiEdit coverage gap**: `plan-sync-gate.cjs` (2 locations),
  `review-gate.cjs`, and `edit-test-gate.cjs` now handle `MultiEdit` tool
  events — were silently ignoring them despite `settings.json.template`
  registering them for `Edit|Write|MultiEdit`
- **Tier model alignment**: retired all "5-tier" references → 2-tier (T0/T1) +
  companion roots across `README.md`, `memory_system.md`, `memory_index.md`,
  `architecture.md`
- `MEMORY_INDEX.md` promoted to T0 in `architecture.md` §2 tier table
  (was inconsistently T1; harness-init.md and memory.md already said T0)
- `harness-init.md`: `harness_builder/` → `{harness_builder}/` placeholder
  (4 occurrences — the shipped directory is `harness_builder/`, bare
  `harness_builder/` would not resolve)
- `content_contracts.md`: broken cross-refs to `.claude/harness_content_contracts.md`
  and `.claude/harness-design.md` fixed with porting notes (files are project-
  created, not shipped in builder)
- `content_contracts.md`: `lessons_learned.md` whitelist path corrected to cover
  both `{memory}/` and `{dev_notes}/` placements
- Cross-ref repairs: all `hooks-detail.md` → `memory_sync_rule.md`; project-
  specific terms (SQE, aclrt, harness_cadence.cjs) replaced with generic
  placeholders

## [0.3.0] — 2026-04-23

### Added
- **Memory system ship** — the big one:
  - `memory-sync-gate.cjs` — PostToolUse auto-sync of canonical memory mirror
  - `recall-inject.cjs` — ambient memory recall via MEMORY_INDEX.md keyword
    overlap on UserPromptSubmit, PreToolUse Edit/Write/MultiEdit, PostCompact
  - `memory-canonical.cjs` — SSOT classifier for canonical-side rule
  - `auto-memory-path.cjs` — platform-agnostic auto-memory directory resolver
  - `settings.json.template` — full hook registration for all 9 shipped hooks
  - 13 memory starters (up from 6): `README.md`, `architecture.md`,
    `content_contracts.md`, `memory_consolidation.md`, `gotchas_archive.md`,
    `feedback_README.md`, `feedback_template.md`, `agent_lessons.md`,
    `implementation_status.md`, plus the original `memory.md`,
    `memory_index.md`, `gotchas.md`, `lessons_learned.md`
- Skill templates: `lint-memory`, `consolidate-memory`, `sync-memory`,
  `optimize-harness` (was a thin 3-step stub; now has full Q1-Q6 quick + F1-F7
  full structure with Gate A/B, classification table, compile-feedback prompt)
- `harness-init.md` Step 2b: `lessons_learned.md` row added
- `sync-memory` SKILL.md: `README.md` added to skip case (repo-only, must not
  sync to auto)
- `consolidate-memory` SKILL.md: expanded `lib/*.sh` section explaining why
  scripts are not shipped

### Fixed
- `memory_sync_rule.md`: all 3 node invocations fixed `hooks/lib/` →
  `.claude/hooks/lib/` (post-install path)
- `architecture.md`: `feedback_compiled/` → `memory_clusters/` (8 occurrences,
  matches consolidate-memory builder convention); `memory-canon.cjs` typo fixed
- `lint-memory` Check 7: `memory-canon.cjs` → `memory-canonical.cjs`
- `recall-inject.cjs`: project-specific domain tokens replaced with generic
  examples
- `edit-test-gate.cjs`: MultiEdit handling added
- `settings.json.template`: MultiEdit added to PostToolUse edit-test-gate +
  plan-sync-gate + review-gate registrations

## [0.2.1] — 2026-04-17

### Changed
- `commit-gate.cjs` delegates to `proofs.cjs` when adopted (inline fallback
  preserved for projects that don't adopt the proof system)
- Hook renames for §2.3 intensity clarity:
  - `skill-gate.cjs` → `skill-presence-block.cjs`
  - `skill-reinject.cjs` → `skill-presence-nudge.cjs`

### Added
- Compiled-archive sync compatibility documentation

## [0.2.0] — 2026-04-16

### Added
- `POST_INIT.md` Step 3b — explicit `AUTO-MEMORY` vs `REPO-ONLY` memory-mode
  decision (prevents silently-lost edits when the platform has no persistent
  agent-side memory)
- 3 new skills: `/commit` (repo-hygienic wrapper), `/bypass-gate` (one-shot
  scope-bound gate-bypass tokens with verbatim user-quote requirement),
  `/sync-memory` (canonical-ownership sync for AUTO-MEMORY platforms)
- 5 new hooks:
  - `plan-sync-gate.cjs` — effect-based plan-doc-out-of-sync detection
  - `review-gate.cjs` — +1/+2 enforcement, optional content-addressed proof
  - `skill-presence-block.cjs` — skill-first guard for skill-owned actions
  - `pre-compact-save.cjs` — snapshot session state before compaction
  - `skill-presence-nudge.cjs` — PostCompact skill-table re-injection
- `hooks/docs/additional_patterns.md` — catalog of 8 hook patterns NOT in the
  baseline (audit, deploy, design, investigation, memory-sync, perf, recall,
  research)
- `design_notes/content_addressed_proofs.md` — design rationale for tree-SHA-
  keyed proof files used by review-gate / commit-gate

## [0.1.0] — initial

### Added
- Portable builder base:
  - `harness-init.md` — interactive setup guide (Mode A: new project, Mode B:
    existing project)
  - `POST_INIT.md` — native unfolding guide (run after init)
  - `PRINCIPLES.md` — why the harness works this way (Soul + 14 principles)
  - Memory starters: `memory.md`, `memory_index.md`, `gotchas.md`,
    `lessons_learned.md`, `captains_log.md`, `session_state.md`
  - Baseline skills: `/resume`, `/test-unit`, `/review`,
    `/optimize-harness`, `/lint-memory`, `/sync-docs`
  - Baseline hooks: `state.cjs`, `commit-gate.cjs`, `edit-test-gate.cjs`
  - Agent roles: `reviewer.md`, `test_auditor.md`
  - Gate procedures: commit, integration, proactive-review, research, test-audit
  - Workflow template (full + lite cycles)
  - Infrastructure templates with INDEX.md catalogs
