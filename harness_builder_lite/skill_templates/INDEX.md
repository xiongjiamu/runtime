# Skill Templates

Templates for coding agent workflow skills. Organized by what a coding agent actually
does. Each template follows one of 5 patterns and must be ported before use.

## Directory Structure

```
skill_templates/
├── session/          Context recovery
│   └── resume.md
├── validation/       Prove it works — test, review, audit, deploy
│   ├── test-unit.md        (always create)
│   ├── review.md           (always create)
│   ├── test-router.md      (if multiple test categories)
│   ├── test-perf.md        (if perf regression threshold)
│   ├── test-audit.md       (if multiple test categories + audit)
│   └── deploy.md           (if remote/target environment)
├── investigation/    Understand before acting
│   ├── research.md         (if reference code or complex domain)
│   ├── debugger.md         (if complex domain failures)
│   └── perf-diagnose.md    (if perf root-cause analysis needed)
├── optimization/     Rapid edit-measure loops
│   └── perf-tune.md        (if rapid optimization needed)
├── harness/          Self-maintenance
│   ├── optimize-harness.md (always create)
│   ├── extract-harness.md  (always create)
│   ├── lint-knowledge.md   (always create)
│   └── sync-docs.md        (always create)
```

## Always Create (every project)

| Category | Skill | Pattern | Purpose |
|----------|-------|---------|---------|
| session | `resume.md` | Procedure | Session continuity after compaction |
| validation | `test-unit.md` | Procedure | Local unit test gate |
| validation | `review.md` | Procedure | +1 self-review, +2 external |
| harness | `optimize-harness.md` | Maintenance | Harness self-optimization |
| harness | `extract-harness.md` | Maintenance | Export portable package |
| harness | `lint-knowledge.md` | Maintenance | Cross-ref integrity audit |
| harness | `sync-docs.md` | Maintenance | Code -> docs consistency |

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

## Skill Patterns

| Pattern | Structure | When |
|---------|-----------|------|
| **Procedure** | Prerequisites -> Steps -> Verify -> Pitfalls | Ordered repeatable steps |
| **Router** | Arguments -> Route table -> Dispatch | Multiple sub-workflows |
| **Investigation** | Characterize -> Hypothesize -> Validate -> Fix | Understand before act |
| **Optimization** | Setup -> Loop (propose/implement/measure/decide) | Try many things fast |
| **Maintenance** | Truth baseline -> Scan -> Findings -> Fix -> Verify | Consistency checks |

## Notes

- **No `/commit` skill template**: Commit enforcement is handled by the commit-gate hook
  + gate file (`infra_templates/gates/commit.md`), not a separate skill. The hook blocks
  `git commit` if prerequisites (tests, review, audit) are unmet. If your project wants
  a `/commit` skill that wraps `git commit` with additional steps (changelog, version bump),
  create one as an on-demand skill using the Procedure pattern.
- **`$ARGUMENTS` frontmatter**: This is a Claude Code convention for `.claude/commands/`.
  On other platforms, adapt argument handling to your tool's convention (e.g., prompt prefix,
  function parameters, manual substitution).

## Porting Checklist

- [ ] All {placeholder} variables replaced
- [ ] Inapplicable sections removed
- [ ] Project-specific pitfalls added
- [ ] Paths match PROJECT.md §Project Paths
- [ ] Skill registered in CLAUDE.md §Skills
