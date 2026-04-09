# Infrastructure Templates

Templates for harness infrastructure files: workflow, gates, agent roles, and hooks.
Each template is portable and model-agnostic — adapt for your platform.

## Templates

| Template | Output Path | Purpose |
|----------|------------|---------|
| workflow.md | WORKFLOW.md | Implementation cycle + review + planning |
| gates/commit.md | .claude/gates/commit.md | Pre-commit checklist |
| gates/proactive-review.md | .claude/gates/proactive-review.md | Review before unfamiliar territory |
| gates/test-audit.md | .claude/gates/test-audit.md | Dual +1/+2 audit after test changes |
| gates/research.md | .claude/gates/research.md | Research before domain edits |
| gates/integration.md | .claude/gates/integration.md | External library integration (if applicable) |
| agents/reviewer.md | agents/reviewer.md | Code reviewer role (+2 external) |
| agents/test_auditor.md | agents/test_auditor.md | Test quality auditor role |
| hooks/porting_guide.md | — | Hook implementation guide per platform (agent reference) |
| hooks/state.cjs | .claude/hooks/workflow/state.cjs | Claude Code: shared state helpers |
| hooks/commit-gate.cjs | .claude/hooks/workflow/commit-gate.cjs | Claude Code: commit gate |
| hooks/edit-test-gate.cjs | .claude/hooks/workflow/edit-test-gate.cjs | Claude Code: edit tracking |
| memory_system.md | — | Memory system reference (agent consults on demand) |
| starters/spec.md | {spec}/README.md | Behavioral spec scaffold (if needed) |
| starters/test_plan.md | `{test_dir}/TEST_PLAN.md` | Test plan per category (inventory, commands, criteria) |
| starters/*.md (15 files) | `{memory}/`, `{dev_notes}/`, `{design}/`, `{spec}/` | Scaffolds: memory system, session state, captain's log, lessons learned, gotchas, master plan, design decisions, spec, architecture, etc. |

## Porting Checklist

- [ ] All {placeholder} variables replaced
- [ ] Platform-specific sections adapted (Claude Code / Cursor / Codex / etc.)
- [ ] Inapplicable gates removed
- [ ] Agent role files have correct context loading paths
- [ ] Hook implementations match your platform
- [ ] Doc starters removed if not needed (no premature infrastructure)
- [ ] All output paths verified to exist
