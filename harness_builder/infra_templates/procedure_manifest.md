<!--
Template: Native Procedure Manifest

PORTING INSTRUCTIONS:
1. Save this to the selected native harness root, for example:
   - Codex: .codex/COMMANDS.md
   - OpenCode: .opencode/COMMANDS.md, or document opencode.json command entries here
   - Claude Code: .claude/COMMANDS.md if an explicit router is useful
2. Replace placeholders and delete rows for procedures not installed.
3. Keep compatibility-only procedures visible but clearly non-active.
4. Link this file from the resident rules file and memory index.
-->

# {project_name} Procedure Manifest

This file is the native procedure router for `{agent_platform}`.

It distinguishes live native procedures from portable templates and
compatibility-only artifacts. A file existing in `{procedure_dir}` is not enough:
future sessions should consult this manifest to know which procedures are
mandatory, which are subprocedures, and which helpers each procedure may call.
Resident STOP gates may map to gate files instead of slash commands; those gate
references are also listed here so workflow-trigger audits have one router.

## Native Surfaces

| Surface | Path / Mechanism |
|---------|------------------|
| Resident rules | `{resident_rules}` |
| Procedure directory | `{procedure_dir}` |
| Workflow state | `{workflow_state_path}` |
| Native helpers | `{native_helper_dir}` |
| Commit enforcement | `{enforcement_path}` |

## Mandatory Procedures

| Procedure | Native file / command | Purpose | Allowed helpers |
|-----------|-----------------------|---------|-----------------|
| `/resume` | `{procedure_dir}/resume.md` | Session restart, state recalculation/reconciliation, and workflow mode reporting | `{native_helper_dir}/recalculate-state.cjs` and `{native_helper_dir}/set-workflow-mode.cjs status` if native gate adopted |
| `/workflow` | `{procedure_dir}/workflow.md` | Pause/activate workflow enforcement mode on explicit user request | `{native_helper_dir}/set-workflow-mode.cjs` if native gate adopted |
| `/test-unit` | `{procedure_dir}/test-unit.md` | Run unit/build-only validation and stamp evidence | `{native_helper_dir}/mark-test-pass.cjs` |
| `/review` | `{procedure_dir}/review.md` | Complete self-review and external review policy | `{native_helper_dir}/pre-commit --print-review-scope` plus `{native_helper_dir}/mark-review-pass.cjs`, or platform review wrapper |
| `/commit` | `{procedure_dir}/commit.md` | Repo-hygienic commit flow | native git hook under `{enforcement_path}`; wrapper must invoke `evaluate-commit-state.cjs` |
| `/optimize-harness` | `{procedure_dir}/optimize-harness.md` | Harness maintenance review | `{native_helper_dir}/state.cjs` if adopted |

## Conditional Procedures

| Procedure | Native file / command | Activation condition | Allowed helpers |
|-----------|-----------------------|----------------------|-----------------|
| `/sync-memory` | `{procedure_dir}/sync-memory.md` | AUTO-MEMORY mode only | memory sync helper if adopted |
| `/test-router` or `/test` | `{procedure_dir}/test-router.md` | user accepted multiple test categories or unified test command | routes to test category procedures |
| `/test-perf` | `{procedure_dir}/test-perf.md` | user accepted perf workflow | project perf command |
| `/test-audit` | `{procedure_dir}/test-audit.md` | test-code or non-unit audit required | audit helper if adopted |
| `/deploy` | `{procedure_dir}/deploy.md` | user accepted remote/target deployment workflow | project deploy command |
| `/research` | `{procedure_dir}/research.md` | complex domain/reference workflow accepted | none |
| `/debugger` | `{procedure_dir}/debugger.md` | repeated failure investigation workflow accepted | none |
| `/perf-diagnose` | `{procedure_dir}/perf-diagnose.md` | user accepted perf root-cause workflow | project perf tooling |
| `/perf-tune` | `{procedure_dir}/perf-tune.md` | user accepted rapid optimization workflow | project perf tooling |
| `/lint-memory` | `{procedure_dir}/lint-memory.md` | memory index grows beyond fixed files or user accepted memory audit workflow | memory integrity helper if adopted |
| `/sync-docs` | `{procedure_dir}/sync-docs.md` | project has docs that can drift from code | project doc/test commands |

## Router-Owned Or Maintenance Subprocedures

These are not direct user entrypoints unless the target platform intentionally
promotes them. List them here when installed so future sessions do not infer
incorrect command availability from files alone.

| Procedure | Native file / command | Owner | Active when |
|-----------|-----------------------|-------|-------------|
| `/consolidate-memory` | `{procedure_dir}/consolidate-memory.md` | `/optimize-harness` or `/lint-memory` | memory compile/promote workflow adopted |
| `/compile-gotcha` | `{procedure_dir}/compile-gotcha.md` | `/consolidate-memory` | gotcha semantic refactor workflow adopted |

## STOP Gate References

These are resident-rule triggers that tell the agent to read a gate file before
acting. They do not need a slash command unless the target project wants one.
If a STOP gate row is removed from the resident rules, remove or mark the row
below as omitted. If a gate is promoted to a native slash command, list it in
Conditional Procedures and point this row at that command.

| Trigger | Gate file / command | Native action | Active when |
|---------|---------------------|---------------|-------------|
| Unfamiliar territory | `{gate_dir}/proactive-review.md` | Read gate before implementation; then use `/review` as needed | always |
| Test code modified or non-unit tests ran | `{gate_dir}/test-audit.md` or `/test-audit` | Run dual +1/+2 test audit when installed; otherwise follow gate file manually | test-audit gate retained |
| New external library / ABI / weak-typed integration | `{gate_dir}/integration.md` | Spy API, audit gaps, write integration design before implementation | integration gate retained |
| Complex-domain research trigger | `{gate_dir}/research.md` or `/research` | Research first before domain edit | complex domain gate retained |
| `git commit` | `/commit` and `{gate_dir}/commit.md` | Run repo-hygienic commit flow through native git gate | always |

## Compatibility-Only Or Omitted Procedures

Use this table when a portable command exists but the native enforcement path
does not consume its output yet.

| Procedure | Status | Reason / replacement |
|-----------|--------|----------------------|
| `/bypass-gate` | `{bypass_status}` | Active only if native enforcement validates, scope-binds, expires, and consumes bypass tokens. Otherwise omit or install a status note. |

Compatibility-only means non-executable. Do not leave runnable commands,
token-writing recipes, helper paths, or stale platform-specific workflows in a
compatibility-only procedure body. A future session should not be able to follow
the file and produce false evidence.

## Verification Checklist

- Every mandatory procedure file exists in `{procedure_dir}`.
- Every conditional procedure listed as active has explicit user acceptance or
  mode evidence.
- Every subprocedure has an owning router and is not listed as a direct entrypoint.
- Every active procedure's allowed helpers exist.
- Every resident STOP gate row maps to a row in STOP Gate References or a native
  procedure listed above.
- Every compatibility-only procedure is either omitted from the native command
  surface or clearly says it is inactive and contains no runnable stale workflow.
- `{resident_rules}` links this manifest.
- `memory/MEMORY_INDEX.md` links this manifest under workflow/procedure recall.
