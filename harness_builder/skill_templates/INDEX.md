<!--
Skill Templates
-->

Templates for coding agent workflow skills. Organized by what a coding agent actually
does. Each template follows one of 5 patterns and must be ported before use.

## Directory Structure

Each skill is a folder named after the command (no slash), containing `SKILL.md`.
Categories (session / validation / investigation / optimization / harness) are
logical groupings used during the interview — they are NOT directories in the
layout. The category table below is the authoritative grouping.

```
skill_templates/
├── INDEX.md                      (this file)
├── resume/SKILL.md               Session — context recovery                 (always create)
├── workflow/SKILL.md             Session — workflow enforcement mode        (always create)
├── commit/SKILL.md               Validation — repo-hygienic git commit      (always create)
├── bypass-gate/SKILL.md          Validation — user-authorized gate skip     (conditional — native bypass enabled)
├── test-unit/SKILL.md            Validation — local unit test gate          (always create)
├── review/SKILL.md               Validation — +1 self / +2 external review  (always create)
├── test-router/SKILL.md          Validation — multi-category dispatcher     (if multiple test categories)
├── test-perf/SKILL.md            Validation — perf regression gate          (if perf regression threshold)
├── test-audit/SKILL.md           Validation — test quality audit            (if multiple categories + audit)
├── deploy/SKILL.md               Validation — build + ship to target        (if remote/target environment)
├── research/SKILL.md             Investigation — code search + evidence     (if reference code or complex domain)
├── debugger/SKILL.md             Investigation — domain failure triage      (if complex domain failures)
├── perf-diagnose/SKILL.md        Investigation — perf root-cause analysis   (if perf analysis needed)
├── perf-tune/SKILL.md            Optimization — autoresearch loop           (if rapid optimization needed)
├── optimize-harness/SKILL.md     Harness — self-optimization                (always create)
├── sync-memory/SKILL.md          Harness — auto-memory ↔ repo sync          (conditional — AUTO-MEMORY MODE only)
├── lint-memory/SKILL.md          Harness — cross-ref integrity audit        (if MEMORY_INDEX grows beyond fixed files)
├── consolidate-memory/SKILL.md   Harness — memory compile/promote ops       (subskill — NOT_FOR_USER_DIRECT_INVOCATION)
├── compile-gotcha/SKILL.md       Harness — gotcha semantic refactor         (subskill — NOT_FOR_USER_DIRECT_INVOCATION)
└── sync-docs/SKILL.md            Harness — code → docs consistency          (if project has docs beyond README)
```

## Always Create (every project)

| Category | Skill | Pattern | Purpose |
|----------|-------|---------|---------|
| session | `resume.md` | Procedure | Session continuity after compaction |
| session | `workflow.md` | Procedure | Pause/activate workflow enforcement mode on explicit user request |
| validation | `test-unit.md` | Procedure | Local unit test gate |
| validation | `review.md` | Procedure | +1 self-review, +2 external |
| commit | `commit.md` | Procedure | Repo-hygienic git commit wrapper; optionally paired with an active bypass command |
| harness | `optimize-harness.md` | Maintenance | Harness self-optimization |

## Conditionally Create

| Category | Skill | Pattern | Create When |
|----------|-------|---------|-------------|
| harness | `sync-memory.md` | Maintenance | AUTO-MEMORY MODE (e.g., Claude Code per-project memory). No-op / skip on REPO-ONLY platforms (Cursor, Aider, etc.). Determined in POST_INIT Step 3b. |
| commit | `bypass-gate.md` | Procedure | Native commit enforcement validates, scope-binds, expires, and consumes bypass tokens. Otherwise omit or install a short inactive status note outside native discovery. |

## Interview-Driven (create based on need)

| Category | Skill | Pattern | Create When |
|----------|-------|---------|-------------|
| validation | `test-router.md` | Router | Multiple test categories |
| validation | `test-perf.md` | Procedure | Perf regression threshold exists |
| validation | `test-audit.md` | Maintenance | Multiple categories + audit need |
| investigation | `research.md` | Investigation | Reference code or complex domain |
| investigation | `debugger.md` | Investigation | Complex domain failures |
| investigation | `perf-diagnose.md` | Investigation | Perf root-cause analysis |
| optimization | `perf-tune.md` | Optimization | Rapid optimization sweeps |
| validation | `deploy.md` | Procedure | Remote/target environment |
| harness | `lint-memory.md` | Maintenance | MEMORY_INDEX has topic sections beyond the fixed T0/T1 files (default: yes once emergent topic files appear; simple apps can skip until memory grows) |
| harness | `consolidate-memory.md` | Maintenance | Memory compile/promote layer (subskill of optimize-harness Q6 + lint-memory Check 9). Create when feedback_*.md + gotcha compile workflow needed. NOT_FOR_USER_DIRECT_INVOCATION. |
| harness | `compile-gotcha.md` | Maintenance | 7-step atomic gotcha semantic refactor (subskill of consolidate-memory). Create when gotcha promotion to spec invariants is in scope. NOT_FOR_USER_DIRECT_INVOCATION. |
| harness | `sync-docs.md` | Maintenance | Project has docs that can drift from code (architecture, spec, implementation-status tables) — default: yes if Step 2d accepted spec/ or design/; default: no for README-only projects |

## Skill Patterns

| Pattern | Structure | When |
|---------|-----------|------|
| **Procedure** | Prerequisites -> Steps -> Verify -> Pitfalls | Ordered repeatable steps |
| **Router** | Arguments -> Route table -> Dispatch | Multiple sub-workflows |
| **Investigation** | Characterize -> Hypothesize -> Validate -> Fix | Understand before act |
| **Optimization** | Setup -> Loop (propose/implement/measure/decide) | Try many things fast |
| **Maintenance** | Truth baseline -> Scan -> Findings -> Fix -> Verify | Consistency checks |

## Notes

- **`/commit` and `/bypass-gate` work together only when enforcement consumes tokens**:
  `/commit` is the user-facing wrapper (repo hygiene, commit-message drafting,
  push). `/bypass-gate` is active only if the commit gate or native enforcement
  path reads and consumes its tokens. On platforms where no consumer has been
  ported yet, install a status note or omit the command; do not leave a
  valid-looking procedure that writes ignored tokens.
- **Arguments are platform-specific**: Claude Code and OpenCode markdown
  commands both support `$ARGUMENTS`; other platforms may need prompt prefixes,
  config entries, function parameters, or manual substitution. Adapt the command
  header and save path to the platform surface selected in
  `infra_templates/platform_surfaces.md`.

## Porting Checklist

- [ ] All {placeholder} variables replaced
- [ ] Inapplicable sections removed
- [ ] Project-specific pitfalls added
- [ ] Paths match PROJECT.md §Project Paths
- [ ] Skill saved to the selected native procedure surface
- [ ] Skill registered in the selected resident rules file §Skills
- [ ] Active bypass skill has a matching native token consumer, or is replaced by an inactive status note
