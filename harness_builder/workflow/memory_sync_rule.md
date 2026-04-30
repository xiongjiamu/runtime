# Memory Sync Rule

**Scope**: this document is the human-readable specification of the
canonical-side classifier and the operational `sync_memory` helper that
keeps the auto-memory mirror and the repo-`memory/` directory aligned.

**SSOT for the rule**: `memory_system.md §Canonical-Ownership Rule`
(the architectural blueprint) and the installed memory canonical classifier used
by `memory_sync.mjs`, `/sync-memory`, `/lint-memory`, and `/resume`. The table
below is a ready-reference MIRROR of
`memory_system.md`'s table — kept here so the workflow doc is
self-contained, but it is NOT a third source of authority. When the
table below and the installed classifier ever disagree, the classifier
wins (the hook/procedure is what actually runs). When the table below and
`memory_system.md` disagree, `memory_system.md` wins (it is the
architectural blueprint). Update all three together when adding a new
file class — see *Adding a new file class* at the bottom.

**Live enforcement** (when registered): portable runtime handler
`memory_sync.mjs` runs on proven edit/write/apply_patch events and auto-syncs
canonical → mirror. Until the selected platform's real native event firing is
proven, the runtime is inert — use the manual `/sync-memory` procedure and
native git memory-integrity gate. The procedure is also the cold-session
bootstrap path that catches drift introduced outside the hook (git pull, manual
cp, another session, REPO-ONLY → AUTO-MEMORY switch).

---

## The Rule

| File class | Canonical side | Synced? | Rationale |
|------------|----------------|---------|-----------|
| `MEMORY.md` | `auto` (per-project agent dir) | yes | Auto-save appends §Preferences here; agent writes are the source of truth. |
| `MEMORY_INDEX.md` | `auto` | yes | T0 identity tier; co-located with `MEMORY.md`. |
| `feedback_*.md` (flat only, excluding support docs below) | `auto` | yes | Auto-memory save pattern writes feedback to the agent dir. |
| `lessons_learned*.md` (whole family — `lessons_learned.md`, `lessons_learned_promoted.md`, `lessons_learned_archive.md`, future variants) | `repo` | **no** | Repo is authoritative. Mirror NEVER created. Both the hook (`SKIP_PREFIXES`) and the `sync_memory` helper skip the family by prefix. |
| Everything else `*.md` | `repo` | yes | Human/harness curated content (e.g., `gotchas.md`, `architecture.md`). |
| `README.md`, `feedback_README.md`, `feedback_template.md` under `memory/` | `repo` only | no | Repo-only support docs about the mirror and feedback format. |
| Subdirectories of `memory/` (e.g., `memory_clusters/`, nested `feedback_*.md` archives) | `repo` only | no | Canonical-set is flat by design — nested feedback files are NOT auto-synced even though flat `feedback_*.md` is. |

**REPO-ONLY MODE**: when the platform has no per-project agent memory
(`{auto_memory_resolver}` returns null — Cursor, Aider, OpenCode, plain prompt),
there is no `auto` side. All files are
treated as repo-canonical and the sync mechanism no-ops. The hook and
the helper below both detect this and exit cleanly.

---

## When to run `sync_memory`

| Trigger | Why |
|---------|-----|
| Cold session bootstrap (`/resume` Step 9) | Catches drift introduced outside the hook (git pull, another session). |
| After a manual `cp` between `auto` and `repo` | The hook fires on Edit/Write, not on raw filesystem ops. |
| After resolving a wrong-direction drift | See *Wrong-direction recovery* below. |
| Before any commit that touches memory files | Belt-and-suspenders: the hook should have synced already, but a stale state would block `commit-gate`. |

The live `memory_sync.mjs` handler covers every proven Edit/Write/ApplyPatch the
agent performs in-session, so `/sync-memory` is rarely needed mid-session.

---

## Reference helper: `sync_memory`

This is a portable shell function that mirrors what
`memory_sync.mjs` does on edit/write/apply_patch events, for the bootstrap and
manual cases above. It uses the installed canonical classifier and auto-memory
resolver — never re-derive the rule inline.

```bash
sync_memory() {
  # Resolve the auto-memory dir via the platform-agnostic helper.
  # Empty output = REPO-ONLY MODE (no auto side); nothing to sync.
  local AUTO_MEM
  AUTO_MEM=$(node "{auto_memory_resolver}" print)
  if [ -z "$AUTO_MEM" ]; then
    echo "[sync_memory] REPO-ONLY MODE — no auto-memory dir; nothing to sync."
    return 0
  fi
  local REPO="memory"

  # Derive the canonical set from both sides of both index files. Tolerates
  # either side being newer mid-edit or during migration. Filter to flat *.md
  # files that actually exist in memory scope on at least one side.
  local canon
  canon=$({
    grep -hoE '[a-zA-Z0-9_][a-zA-Z0-9_./-]*\.md' \
      "$AUTO_MEM/MEMORY.md" "$AUTO_MEM/MEMORY_INDEX.md" \
      "$REPO/MEMORY.md" "$REPO/MEMORY_INDEX.md" 2>/dev/null
    for idx in "$AUTO_MEM/MEMORY_INDEX.md" "$REPO/MEMORY_INDEX.md"; do
      [ -f "$idx" ] || continue
      # Tolerate either heading shape — "Feedback by Context" (current) or
      # "Feedback Files by Context" (legacy). A stale index would otherwise
      # drop entries from the canonical set, hiding orphan state.
      sed -n '/### Feedback.*by Context/,/^### /p' "$idx" \
        | grep -oP '`[a-z_]+`' | tr -d '`' | sed 's/^/feedback_/; s/$/.md/'
    done
  } | sort -u | grep -v '/' | while read f; do
    { [ -f "$AUTO_MEM/$f" ] || [ -f "$REPO/$f" ]; } && echo "$f"
  done)

  # Classify all files in one batch via the SSOT classifier
  # (shared with memory_sync.mjs and the resume / lint-memory bootstrap
  # callers). classify-many amortizes
  # node startup across the ~30-file canonical set.
  local sides
  sides=$(echo "$canon" | node "{memory_canonical_helper}" classify-many)

  local f side src dst
  while IFS=$'\t' read -r f side; do
    [ -z "$f" ] && continue
    # lessons_learned*.md is repo-canonical AND sync-skipped per the table
    # above. Caller-side SKIP filter — the classifier returns 'repo' for the
    # canonical question, but no mirror is ever created.
    case "$f" in
      lessons_learned*.md|feedback_README.md|feedback_template.md) continue ;;
    esac
    if [ "$side" = "auto" ]; then
      src="$AUTO_MEM/$f"; dst="$REPO/$f"
    else
      src="$REPO/$f"; dst="$AUTO_MEM/$f"
    fi
    [ -f "$src" ] && cp "$src" "$dst"
  done <<< "$sides"
}
```

Run `sync_memory` after any out-of-band memory edit, or as part of
session bootstrap (`/resume` Step 9 invokes the same logic).

---

## Wrong-direction recovery

When an Edit/Write/ApplyPatch lands on the **mirror** side instead of the
**canonical** side, `memory_sync.mjs` does NOT auto-sync — that
would silently overwrite the just-written content with the (older)
canonical version. Instead, it records a drift entry in
`workflow_state.json` (`memory_drift_files`) and emits a WARN message.
The native git memory-integrity gate consumes drift state and blocks commits
that would ship unresolved memory drift.

To recover:

1. Identify the offending file via `state.memory_drift_files[*]` or
   the warning message the hook emitted.
2. Re-apply the SAME edit to the **canonical** side (auto for
   `MEMORY.md`/`MEMORY_INDEX.md`/`feedback_*.md`, repo for everything
   else).
3. The next edit/write/apply_patch event on the canonical side will auto-sync the
   mirror and clear the drift entry.

Do NOT run `sync_memory` while `memory_drift_wrong_direction` is set —
it would copy the (older) canonical content over the just-written
mirror content, destroying the new edit.

---

## Adding a new file class

When a new memory-file convention is introduced (e.g., a new
`status_*.md` family that should auto-sync from the agent dir):

1. Edit the table above (human documentation).
2. Edit the installed canonical classifier used by `memory_sync.mjs`,
   `/sync-memory`, `/lint-memory`, and `/resume`. Both must agree.
3. If the new class needs a sync-skip (like `lessons_learned*.md`), add
   the `case` arm to the `sync_memory` helper above AND to the matching
   `memory_sync.mjs` skip options — `skip_basenames` for a single literal
   basename, `skip_prefixes` for a whole family by prefix.
4. Update `memory_system.md §Canonical-Ownership Rule` blueprint if the
   new class changes the canonical-ownership story.
5. Run `sync_memory` once to seed the new mirrors (or the hook will
   create them on the first PostToolUse Edit/Write).

---

## Migration: pre-existing lessons-learned mirrors

If your auto-memory directory was populated before this rule was
adopted (e.g., a prior version of the harness mirrored
`lessons_learned*.md` to `$AUTO_MEM/`), the hook now ignores those
files entirely — they will silently drift from the repo canonical.
Once, after first adoption:

```bash
AUTO_MEM=$(node "{auto_memory_resolver}" print)
[ -n "$AUTO_MEM" ] && rm -f "$AUTO_MEM"/lessons_learned*.md
```

Fresh harnesses (no pre-existing mirror) skip this step.
