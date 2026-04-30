# Template Catalog

Catalog of harness infrastructure templates. All template paths below are
**relative to `harness_builder/` (the builder root)**, not to this
file's directory.

## Templates

| Template | Output Path | Purpose |
|----------|------------|---------|
| INIT.md | — | Operator/setup-agent entrypoint with exact init and post-init prompts |
| infra_templates/platform_surfaces.md | — | Native surface selection guide (resident rules, commands, state, enforcement) |
| infra_templates/procedure_manifest.md | `{native_harness_root}/COMMANDS.md` | Native procedure manifest/router template |
| infra_templates/init_checks/*.sh | — | Read-only init/post-init verification checks run from the target repo root |
| infra_templates/init_checks/lib.sh | — | Shared native-surface detection/tool-check helper for init checks |
| infra_templates/init_checks/README.md | — | Init-check usage and environment variables |
| workflow/workflow.md | WORKFLOW.md | Implementation cycle + review + planning |
| gates/commit.md | `{gate_dir}/commit.md` | Pre-commit checklist |
| gates/proactive-review.md | `{gate_dir}/proactive-review.md` | Review before unfamiliar territory |
| gates/test-audit.md | `{gate_dir}/test-audit.md` | Dual +1/+2 audit after test changes |
| gates/research.md | `{gate_dir}/research.md` | Research before domain edits |
| gates/integration.md | `{gate_dir}/integration.md` | External library integration (if applicable) |
| agents/reviewer.md | agents/reviewer.md | Code reviewer role (+2 external) |
| agents/test_auditor.md | agents/test_auditor.md | Test quality auditor role |
| hooks/docs/porting_guide.md | — | Hook implementation guide per platform (agent reference) |
| infra_templates/native_git_gate/README.md | — | Platform-neutral git gate install guide |
| infra_templates/native_git_gate/run-commit-gate | `{native_harness_root}/git-hooks/run-commit-gate` | Shared platform-neutral commit-gate runner and environment configuration |
| infra_templates/native_git_gate/pre-commit | `{native_harness_root}/git-hooks/pre-commit` | Normal Git pre-commit wrapper |
| infra_templates/native_git_gate/prepare-commit-msg | `{native_harness_root}/git-hooks/prepare-commit-msg` | `--no-verify` resistant Git hook wrapper |
| infra_templates/native_git_gate/evaluate-commit-state.cjs | `{native_harness_root}/git-hooks/evaluate-commit-state.cjs` | Commit-state evaluator that checks workflow state plus staged scope |
| infra_templates/native_git_gate/check-memory-integrity.cjs | `{native_harness_root}/git-hooks/check-memory-integrity.cjs` | Memory retrieval/link integrity evaluator for commit gate use |
| infra_templates/native_git_gate/mark-test-pass.cjs | `{native_harness_root}/git-hooks/mark-test-pass.cjs` | Native test evidence marker |
| infra_templates/native_git_gate/mark-review-pass.cjs | `{native_harness_root}/git-hooks/mark-review-pass.cjs` | Native +1/+2 review evidence marker |
| infra_templates/native_git_gate/recalculate-state.cjs | `{native_harness_root}/git-hooks/recalculate-state.cjs` | Native pending-state recalculator for resume/procedure use |
| infra_templates/native_git_gate/set-workflow-mode.cjs | `{native_harness_root}/git-hooks/set-workflow-mode.cjs` | Native workflow pause/activate helper |
| infra_templates/hook_runtime/README.md | — | Optional runtime-hook install guide; supplemental to native git gate |
| infra_templates/hook_runtime/harness-hooks.json | `{native_harness_root}/hook-runtime/harness-hooks.json` | Runtime hook config for prompt/edit recall and recall-on-error nudges |
| infra_templates/hook_runtime/core/*.mjs | `{native_harness_root}/hook-runtime/core/` | Platform-neutral runtime dispatcher and recall handlers |
| infra_templates/hook_runtime/core/handlers/*.mjs | `{native_harness_root}/hook-runtime/core/handlers/` | Portable memory-system runtime handlers: recall, recall-on-error, memory sync, and pre-compact snapshot |
| infra_templates/hook_runtime/adapters/claude-code/* | `{native_harness_root}/hook-runtime/adapters/claude-code/` | Claude Code runtime adapter and settings fragment |
| infra_templates/hook_runtime/adapters/codex/* | `{native_harness_root}/hook-runtime/adapters/codex/` | Codex runtime adapter template; enable only after local hook support is proven |
| infra_templates/hook_runtime/adapters/opencode/* | `{native_harness_root}/hook-runtime/adapters/opencode/` | OpenCode runtime adapter and plugin-loader template |
| hooks/claude-code/state.cjs | Claude Code only: `.claude/hooks/workflow/state.cjs` | Claude Code reference: shared state helpers |
| hooks/claude-code/commit-gate.cjs | Claude Code only: `.claude/hooks/workflow/commit-gate.cjs` | Claude Code reference: commit gate |
| hooks/claude-code/edit-test-gate.cjs | Claude Code only: `.claude/hooks/workflow/edit-test-gate.cjs` | Claude Code reference: edit tracking |
| hooks/claude-code/mark-test-pass.cjs | Claude Code only: `.claude/hooks/workflow/mark-test-pass.cjs` | Claude Code reference: explicit state marker called by test skills after verified success |
| hooks/claude-code/memory-sync-gate.cjs | Claude Code only: `.claude/hooks/workflow/memory-sync-gate.cjs` | Claude Code reference: PostToolUse auto-sync of canonical memory mirror |
| hooks/claude-code/plan-sync-gate.cjs | Claude Code only: `.claude/hooks/workflow/plan-sync-gate.cjs` | Claude Code reference: plan-pivot detection + scope guard |
| hooks/claude-code/pre-compact-save.cjs | Claude Code only: `.claude/hooks/workflow/pre-compact-save.cjs` | Claude Code reference: snapshot session state before compaction |
| hooks/claude-code/recall-inject.cjs | Claude Code only: `.claude/hooks/workflow/recall-inject.cjs` | Claude Code reference: ambient memory recall via MEMORY_INDEX.md keyword overlap |
| hooks/claude-code/reconcile-state.cjs | Claude Code only: `.claude/hooks/workflow/reconcile-state.cjs` | Claude Code reference: conservative edit-state reconciliation for /resume |
| hooks/claude-code/review-gate.cjs | Claude Code only: `.claude/hooks/workflow/review-gate.cjs` | Claude Code reference: review-pending nudges |
| hooks/claude-code/skill-presence-block.cjs | Claude Code only: `.claude/hooks/workflow/skill-presence-block.cjs` | Claude Code reference: skill-first enforcement |
| hooks/claude-code/skill-presence-nudge.cjs | Claude Code only: `.claude/hooks/workflow/skill-presence-nudge.cjs` | Claude Code reference: PostCompact skill-table re-injection |
| hooks/claude-code/examples/recall-gate.cjs | — (adopter copies + customizes) | Claude Code REFERENCE EXAMPLE: src-to-spec recall nudge — adopters fill domain maps |
| hooks/claude-code/examples/README.md | — | Authoring + adoption guide for `examples/` reference hooks |
| hooks/lib/memory-canonical.cjs | Claude Code auto-memory reference: `.claude/hooks/lib/memory-canonical.cjs` | Classifier for Claude Code auto-memory canonical-side rule; omit or adapt for non-Claude auto-memory |
| hooks/lib/auto-memory-path.cjs | Claude Code auto-memory reference: `.claude/hooks/lib/auto-memory-path.cjs` | Auto-memory directory resolver used by the Claude Code reference hooks |
| workflow/memory_sync_rule.md | `{workflow_doc_dir}/memory_sync_rule.md` | Memory sync rule; adapt to REPO-ONLY or AUTO-MEMORY mode before installing |
| infra_templates/settings.json.template | Claude Code only: `.claude/settings.json` | Claude Code hook registration template — strip `_PORTING_HEADER_` keys after copy |
| memory_system.md | — | Memory system reference (agent consults on demand) |
| spec/spec.md | `{spec}/README.md` | Behavioral spec scaffold (if needed) |
| test/test_plan.md | `{test_dir}/TEST_PLAN.md` | Test plan per category (inventory, commands, criteria) |
| memory/README.md | `{memory}/README.md` | T0: memory directory explainer + mirror map |
| memory/memory.md | `{memory}/MEMORY.md` | T0: identity, status, pointers |
| memory/memory_index.md | `{memory}/MEMORY_INDEX.md` | T0: retrieval index |
| memory/architecture.md | `{memory}/architecture.md` | T1: memory architecture blueprint (§1-§9, canonical) |
| memory/content_contracts.md | `{memory}/content_contracts.md` | T1: content contracts by category (whitelist rules) |
| memory/memory_consolidation.md | `{memory}/memory_consolidation.md` | T1: memory maintenance ops (compile/promote/correct/retire) |
| memory/gotchas.md | `{memory}/gotchas.md` | T1: bug prevention patterns |
| memory/gotchas_archive.md | `{memory}/gotchas_archive.md` | T1: promoted/archived gotchas (pointer stubs) |
| memory/feedback_README.md | `{memory}/feedback_README.md` | T1: feedback file convention guide |
| memory/feedback_template.md | `{memory}/feedback_template.md` | T1: blank feedback file template |
| memory/lessons_learned.md | `{memory}/lessons_learned.md` | T3: methodology insights (pre-promotion staging buffer) |
| memory/agent_lessons.md | `{memory}/agent_lessons.md` | T1: cross-project transferable insights |
| dev_notes/session_state.md | `{dev_notes}/session_state.md` | T3: current phase + test counts (mutable status — paired with captains_log.md) |
| memory/implementation_status.md | `{memory}/implementation_status.md` | T0: per-subsystem impl tracking |
| design/architecture.md | `{implementation}/ARCHITECTURE.md` | T2: architecture scaffold |
| design/design_decisions.md | `{design}/decisions.md` | T2: naming + structural rationale |
| dev_notes/captains_log.md | `{dev_notes}/captains_log.md` | T3: session narrative |
| dev_notes/captains_log_index.md | `{dev_notes}/captains_log_index.md` | T3: log index (when log > 500 lines) |
| dev_notes/master_plan.md | `{dev_notes}/master_plan/README.md` | T3: milestone planning |
| dev_notes/milestone_readme.md | `{dev_notes}/master_plan/M{N}/README.md` | T3: per-milestone template |
| infra_templates/interview_guides/categories.md | — | Per-category interview questions (agent reference) |

## Porting Checklist

- [ ] All {placeholder} variables replaced
- [ ] Platform surfaces selected from `infra_templates/platform_surfaces.md`
- [ ] Platform-specific sections adapted (Claude Code / Codex / OpenCode / Cursor / etc.)
- [ ] Inapplicable gates removed
- [ ] Agent role files have correct context loading paths
- [ ] Hook implementations match your platform
- [ ] Doc starters removed if not needed (no premature infrastructure)
- [ ] All output paths verified to exist
- [ ] Optional runtime hook adapter is installed only if real native hook firing
      is smoke-tested; synthetic dispatch alone is not enough
