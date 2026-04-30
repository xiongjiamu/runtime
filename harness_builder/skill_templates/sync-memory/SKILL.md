<!--
Skill Template: sync-memory
Pattern: Maintenance

PORTING INSTRUCTIONS:
1. Set $AUTO_MEM to your platform's auto-memory path, or leave unset
   (the skill will detect REPO-ONLY MODE and no-op the sync direction)
   - Claude Code: ~/.claude/projects/<slug>/memory/
   - Cursor / Aider / plain-prompt: leave unset (no auto-memory)
2. Set $REPO_MEM to your repo's memory directory (default: memory/)
3. Adapt the inline `sync_memory()` function (and §What Belongs Where) if your
   project's canonical-ownership split differs from the default. The canonical
   rule and reference shell function also live in workflow/memory_sync_rule.md —
   the two must stay in sync when you adapt canonical rules.
4. Save to the selected native procedure directory.

This template is NOT ready to use as-is. It must be adapted.
-->

---
description: "Sync auto-memory ↔ repo memory by canonical-ownership rules. No-op on platforms without auto-memory."
---
# Sync Memory — Auto-Memory ↔ Repo Mirror

Two-way sync of memory files between platform auto-memory (if any) and the
repo's `{memory}/` directory, applying the canonical-ownership rules from
`memory_system.md §Canonical-Ownership Rule`.

**Why this skill still exists when a runtime hook is installed**: the runtime
hook handles in-session canonical-side writes and records wrong-direction drift,
but it cannot cover out-of-band changes such as git pull, manual file copies, or
platforms without real tool events. The skill is the explicit bootstrap,
repair, and before-commit fallback.

## When to Run

| Situation | Run sync? |
|-----------|-----------|
| After editing `MEMORY.md` or `MEMORY_INDEX.md` | YES — push auto → repo |
| After writing or updating a `feedback_*.md` file | YES — push auto → repo |
| After editing a domain T1 topic file (`hardware.md`, `api_patterns.md`, …) | YES — push repo → auto |
| After `/optimize-harness quick` promoted entries | YES — both directions, since both sides may have moved |
| Before a commit that touches `memory/` | YES — make sure repo reflects auto-memory state |
| Mid-edit, multiple T1 changes still pending | NO — finish edits first, then one sync |
| Platform has no auto-memory | YES, but it no-ops — safe to run anyway |

## Arguments

`[direction]` — Optional. One of:
- (none) — full bidirectional sync per canonical-ownership rules (default)
- `auto-to-repo` — push only auto-canonical files (identity + feedback)
- `repo-to-auto` — push only repo-canonical files (domain T1)
- `dry-run` — show what would change without writing

## Step 0: Detect Mode

```bash
# AUTO-MEMORY MODE: $AUTO_MEM is set and the directory exists
# REPO-ONLY MODE:   $AUTO_MEM is unset or absent → sync no-ops cleanly

if [ -n "$AUTO_MEM" ] && [ -d "$AUTO_MEM" ]; then
  MODE="auto-memory"
else
  MODE="repo-only"
  echo "[sync-memory] REPO-ONLY MODE — no auto-memory configured. Repo is sole source of truth."
  echo "[sync-memory] Nothing to sync. Exiting cleanly."
  exit 0
fi
```

The repo-only path is intentional: a uniform skill name across platforms means
project documentation can say "run /sync-memory after editing T0/T1" without
qualifying for every agent framework.

## Step 1: Pre-sync Audit (always, in both modes)

Before copying anything, capture the diff so you can report what changed:

```bash
# What's in auto that differs from repo?
for f in "$AUTO_MEM"/MEMORY.md "$AUTO_MEM"/MEMORY_INDEX.md "$AUTO_MEM"/feedback_*.md; do
  [ -f "$f" ] || continue
  base=$(basename "$f")
  case "$base" in
    feedback_README.md|feedback_template.md) continue ;;
  esac
  if [ ! -f "$REPO_MEM/$base" ]; then
    echo "AUTO-NEW: $base (not in repo)"
  elif ! cmp -s "$f" "$REPO_MEM/$base"; then
    echo "AUTO-DIFF: $base"
  fi
done

# What's in repo that differs from auto (domain T1)?
for f in "$REPO_MEM"/*.md; do
  [ -f "$f" ] || continue
  base=$(basename "$f")
  case "$base" in
    MEMORY.md|MEMORY_INDEX.md|feedback_*|lessons_learned*|README.md) continue ;;
  esac
  if [ ! -f "$AUTO_MEM/$base" ]; then
    echo "REPO-NEW: $base (not in auto)"
  elif ! cmp -s "$f" "$AUTO_MEM/$base"; then
    echo "REPO-DIFF: $base"
  fi
done
```

If `dry-run`, stop here and print the audit.

## Step 2: Sync (apply canonical-ownership rules)

The single source-of-truth function lives in `memory_system.md §Canonical-Ownership Rule`.
Inline copy for self-containment:

```bash
sync_memory() {
  [ -z "$AUTO_MEM" ] && return 0   # no auto-memory → no-op

  # Auto-canonical: identity + feedback (auto → repo, always)
  cp "$AUTO_MEM/MEMORY.md"       "$REPO_MEM/MEMORY.md"       2>/dev/null
  cp "$AUTO_MEM/MEMORY_INDEX.md" "$REPO_MEM/MEMORY_INDEX.md" 2>/dev/null
  for f in "$AUTO_MEM"/feedback_*.md; do
    [ -f "$f" ] || continue
    case "$(basename "$f")" in
      feedback_README.md|feedback_template.md) continue ;;
    esac
    cp "$f" "$REPO_MEM/"
  done

  # Repo-canonical: domain T1 (push to auto only if repo file is newer)
  for f in "$REPO_MEM"/*.md; do
    [ -f "$f" ] || continue
    base=$(basename "$f")
    case "$base" in
      MEMORY.md|MEMORY_INDEX.md|feedback_*|lessons_learned*|README.md) ;;
      *) [ "$f" -nt "$AUTO_MEM/$base" ] && cp "$f" "$AUTO_MEM/$base" ;;
    esac
  done
}
```

If the user passed a direction argument, run only the matching half. Default
is the full function.

## Step 3: Post-sync Verification

```bash
# After sync, run the same audit. Anything still showing as DIFF is a real
# conflict (not just stale copy) — flag for the user.

CONFLICTS=$(<run Step 1 audit again>)
if [ -n "$CONFLICTS" ]; then
  echo "[sync-memory] CONFLICTS REMAIN after sync (canonical rule could not resolve):"
  echo "$CONFLICTS"
  echo ""
  echo "Likely cause: a file was edited in BOTH locations between syncs."
  echo "Resolution: pick one as the truth, manually align the other, then re-run."
  exit 1
fi
```

A clean post-audit means both copies match for every file.

## Step 4: Line-Count Hygiene (T0)

`MEMORY.md` is always-loaded — bloat is silent context-window cost. After every
sync, check:

```bash
LINES=$(wc -l < "$REPO_MEM/MEMORY.md")
if [ "$LINES" -gt 200 ]; then
  echo "[sync-memory] WARN: MEMORY.md is $LINES lines (>200 budget)."
  echo "  Move detail to a T1 topic file and leave a one-line MEMORY.md cue."
fi
```

This is a warning, not a block — sync still completes. The agent should fix
on the next edit.

## Step 5: Report

```markdown
## Sync Memory — <date>

**Mode**: <auto-memory | repo-only>
**Direction**: <full | auto-to-repo | repo-to-auto | dry-run>

### Files Updated
| Direction | File | Reason |
|-----------|------|--------|
| auto → repo | MEMORY.md | identity (auto-canonical) |
| repo → auto | hardware.md | repo-canonical, repo newer |

### Health
- MEMORY.md: <N> lines (budget: 200)
- Conflicts unresolved: <N>
```

If any conflicts remain (Step 3 returned non-empty), the report status is
FAIL and the user must resolve manually.

## Pitfalls

| Pitfall | Why it matters |
|---------|---------------|
| Running mid-edit with multiple pending changes | Sync overwrites in-progress work in one direction. Finish edits first. |
| Editing the same file in both locations between syncs | Canonical rule can't resolve. Always edit the canonical copy and let sync mirror. |
| Skipping sync after `feedback_*.md` write | Repo doesn't see the new feedback file → it's not under version control until next sync. |
| Hand-editing `MEMORY.md` in repo on a platform with auto-memory | Auto-canonical: your edit will be overwritten on next sync. Edit auto-memory copy instead. |
| Running with `cp -p` and tripping `[ -nt ]` checks | The function uses `cp` (no `-p`), so mtime is "now" — `-nt` works correctly. Don't switch to `cp -p` without rewriting the comparison. |
| Treating a repo-only platform as broken | Repo-only is a supported mode. `/sync-memory` no-ops cleanly on those platforms. |

## Related

- `memory_system.md §Canonical-Ownership Rule` — canonical-ownership rules and rationale.
- `workflow/memory_sync_rule.md` — SSOT for the canonical-ownership rule + reference `sync_memory()` shell function. Matches the inline copy in Step 2 above — update both if you adapt the rule.
- `POST_INIT.md §Step 3b` — choosing AUTO-MEMORY vs REPO-ONLY mode at init time.
- `/lint-memory` — independent integrity audit (cross-refs, orphans, staleness).
  Sync ≠ lint: sync moves files, lint checks contents.
