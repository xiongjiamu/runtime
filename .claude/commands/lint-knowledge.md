---
description: "Audit memory-system consistency across memory, design, and investigation files."
---
# Knowledge Lint — Memory System Health Check

Audit the memory system for broken references, orphan files, and stale entries.

## Arguments
$ARGUMENTS — `quick` for checks 1-3, `full` for all checks

## Check 1: Cross-Reference Integrity

```bash
grep -oP '\[[^]]+\]\(([^)]+)\)' memory/MEMORY_INDEX.md | sed -E 's/.*\(([^)]+)\).*/\1/' | while read -r f; do
  [ -e "memory/$f" ] || [ -e "$f" ] || [ -e "$(dirname memory/MEMORY_INDEX.md)/$f" ] || echo "BROKEN: $f"
done
```

## Check 2: Orphan Knowledge

```bash
for dir in investigations design src/runtime; do
  [ -d "$dir" ] || continue
  find "$dir" -maxdepth 1 -name '*.md' -print | while read -r f; do
    base=$(basename "$f")
    grep -q "$base" memory/MEMORY_INDEX.md || echo "ORPHAN: $f"
  done
done
```

## Check 3: Staleness

- Read the first lines of each indexed file and confirm the description in `memory/MEMORY_INDEX.md` still matches.
- Remove or rewrite stale references immediately.

## Full-Mode Extras

- Check whether active investigations should be promoted into `design/decisions.md` or `src/runtime/ARCHITECTURE.md`
- Check whether `dev_notes/lessons_learned.md` contains promotable lessons

## Pitfalls
| Pitfall | Fix |
|---------|-----|
| Creating a knowledge file without indexing it | Update `memory/MEMORY_INDEX.md` immediately |
| Letting architecture docs drift | Compare them against the current runtime directory before closing the session |
