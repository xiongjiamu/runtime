# Harness Hook Runtime

This scaffold provides optional real-time hook support for platforms that expose
native prompt/tool/compact events.

It is not the authoritative commit gate. Keep
`infra_templates/native_git_gate/` as the first-choice enforcement layer for
test/review/memory commit safety. Runtime hooks are supplemental: they can
inject memory recall hints, reset recall state after compaction, or provide
early nudges when the selected agent platform can prove those events actually
fire.

## Install Model

1. Copy this directory to the selected native harness root:
   `{native_harness_root}/hook-runtime/`.
2. Edit `harness-hooks.json` and replace `{workflow_state_path}` with the
   selected repo-native workflow state path. The runtime fails fast if this
   placeholder remains.
3. Install only the adapter for the selected platform.
4. Smoke-test both layers:
   - direct synthetic dispatch through the adapter, including proof that recall
     state is persisted to the configured state file
   - real native platform hook/plugin firing during a prompt, edit, compact, or
     failed shell/tool result, depending on which runtime hooks remain enabled

If real hook firing cannot be proven on the target platform, leave the runtime
disabled and document that recall is procedure/resident-rule based only. Do not
count synthetic dispatch alone as active hook support.

## Memory-System Handlers

The portable runtime covers memory-system hooks only:

| Handler | Purpose | Default behavior |
|---------|---------|------------------|
| `recall` | Prompt/edit recall from `memory/MEMORY_INDEX.md` | Emits sparse pointer-only hints; resets dedupe after compaction. |
| `recall_on_error` | Soft recall after real failed shell/tool events with known error codes | Emits a nudge only when the code already appears in configured memory/history roots. |
| `memory_sync` | Auto-memory ↔ repo-memory mirror sync for flat memory Markdown files | No-ops in REPO-ONLY mode; syncs only when an auto-memory directory is configured or detected. |
| `pre_compact_save` | Snapshot workflow state, git status, and dirty Markdown before compaction | Writes under the native state directory by default and injects a short recovery pointer. |

Workflow enforcement hooks such as commit/test/review gates are intentionally
not runtime-core handlers. They live in `infra_templates/native_git_gate/` so
the commit boundary works even when an agent runtime has no prompt/tool hooks.
Claude Code hook files under `hooks/claude-code/` remain native/reference
implementations, not the universal runtime surface.

## Recall Model

The default runtime ships only deterministic recall nudges. It does not call an
LLM, embeddings service, or project-specific search backend.

Prompt/edit recall matches the current prompt or edit path against
`MEMORY_INDEX.md`:

- `## Topic` headings
- backticked aliases and domain terms
- `grep ...: \`term, alias, APIName\`` cue lines
- backticked file pointers, whose filenames also become cues

This makes the scaffold portable and testable, but it is only as good as the
index. Each project should add aliases, domain terms, API names, file stems, and
common user phrasing to the relevant topic. Non-English cues work when the same
indexed phrase or alias appears in the prompt; the runtime is not a translator
or semantic synonym engine.

`recall-on-error` is separate and narrower. It fires only after a real native
shell/tool execution event reports failure through trusted metadata such as a
non-zero `exit_code` or native `success=false`. It never scans user prompts,
agent prose, pasted logs, docs, reads, greps, edits, or successful commands for
failure words. After confirmed failure, it extracts distinctive configured
codes from stdout/stderr and emits a soft nudge only when the same code already
appears in configured memory/history roots such as `memory/` or `dev_notes/`.
It never blocks, never creates pending state, and never requires a clear step.
Unknown new error codes stay silent so the hook does not train agents to ignore
recall output.

## Memory Sync Model

`memory_sync` implements the canonical-side mirror rule for memory files:

- `MEMORY.md`, `MEMORY_INDEX.md`, and flat `feedback_*.md` files are
  auto-memory canonical when an auto-memory side exists.
- `lessons_learned*.md`, `memory/README.md`, `feedback_README.md`, and
  `feedback_template.md` are not mirrored.
- Other flat `memory/*.md` files are repo canonical.
- Subdirectories under `memory/` are ignored by design.

The handler is safe to ship on REPO-ONLY platforms because it exits silently
when no auto-memory directory is configured. Configure auto-memory with
`HARNESS_AUTO_MEMORY_DIR`, `CLAUDE_AUTO_MEMORY_DIR`, or the handler option
`auto_memory_dir`. Claude Code sessions with `CLAUDECODE=1` use the conventional
`~/.claude/projects/<cwd-slug>/memory` path when no explicit directory is set.

Wrong-direction edits are never auto-synced because that would overwrite the
new content. Instead the handler records memory drift in workflow state and
emits a warning to re-apply the edit on the canonical side.

## Compaction Snapshot Model

`pre_compact_save` fires on `session.compact.before` when the selected adapter
can prove that event exists. It copies workflow state, git status, git diff
stat, and dirty Markdown filenames into `pre_compact_snapshot/` under the
native state directory unless `snapshot_dir` is configured.

Platforms without a pre-compaction event should leave this hook installed but
unfired, or disable it explicitly. Do not claim pre-compaction snapshot coverage
from synthetic dispatch alone.

## Platform Adapters

| Adapter | Intended Target | Notes |
|---------|-----------------|-------|
| `adapters/claude-code/` | Claude Code hook settings | Merge the template into `.claude/settings.json`; preserve existing settings. |
| `adapters/codex/` | Codex hook settings when supported by the installed CLI | Enable only after checking the local Codex hook config surface and proving a real event fires. |
| `adapters/opencode/` | OpenCode plugin events | Copy a thin plugin loader into the project plugin directory and verify OpenCode loads it. Current OpenCode docs expose tool/compact events but no stable prompt-submit event, so prompt-start recall is not wired for OpenCode unless the target install proves such an event exists. |

The core handler interface is deliberately small:
`handle(event, ctx) -> { action, message, inject, state_delta }`.
This keeps adapters thin and allows future platforms to normalize native events
without rewriting handler logic.
