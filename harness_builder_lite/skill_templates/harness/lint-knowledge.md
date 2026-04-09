# Skill Template: lint-knowledge
# Pattern: Maintenance
#
# PORTING INSTRUCTIONS:
# 1. Replace ALL {placeholder} variables with project-specific values
# 2. Adjust check scripts for your project's directory structure
# 3. Remove checks for tiers your project doesn't use (e.g., T4 if no reference codebase)
# 4. Add project-specific search paths to the integrity check
# 5. Save to .claude/commands/{name}.md
#
# This template is NOT ready to use as-is. It must be adapted.

---
description: "Audit knowledge consistency across the memory system. Checks: cross-ref
integrity, orphan knowledge, stale entries, concept gaps, contradictions.
Trigger: milestone close (after /sync-docs), or manual."
---
# Knowledge Lint — Memory System Health Check

Audit compiled knowledge for consistency, completeness, and freshness.
`/sync-docs` checks docs vs code; this checks **knowledge vs knowledge** —
are the memory tiers internally consistent?

**The test**: If a new session starts and loads MEMORY_INDEX.md, will every pointer
lead to a real, current, non-contradictory file? If not, the knowledge base is rotting.

## Arguments
$ARGUMENTS — Scope. One of:
- `full` — All checks below. Use at milestone close.
- `quick` — Checks 1-3 only (integrity + orphans + staleness). Use mid-milestone.

## Check 1: Cross-Reference Integrity

Every file path mentioned in MEMORY_INDEX.md must exist.

```bash
# Extract file paths from MEMORY_INDEX.md and verify they exist
# ADAPT: add your project's directory roots to the prefix list
grep -oP '`[^`]+\.(md|cc|h|c)`' "{memory}/MEMORY_INDEX.md" | tr -d '`' | sort -u | while read f; do
  found=0
  for prefix in "" "{memory}/" "{implementation}/" "{spec}/" \
    "{dev_notes}/" "{investigations}/" "{reference}/"; do
    [ -f "${prefix}${f}" ] && found=1 && break
  done
  [ $found -eq 0 ] && echo "BROKEN: $f"
done
```

**Fix**: Remove broken references or create the missing file.

## Check 2: Orphan Knowledge

Files in the knowledge base NOT indexed in MEMORY_INDEX.md — invisible to retrieval.

```bash
# ADAPT: list your project's knowledge directories
echo "=== Unindexed files ==="
for dir in {investigations} {design} {spec} {reference}; do
  [ -d "$dir" ] || continue
  for f in "$dir"/*.md; do
    [ -f "$f" ] || continue
    base=$(basename "$f")
    grep -q "$base" "{memory}/MEMORY_INDEX.md" 2>/dev/null || echo "  ORPHAN: $f"
  done
done
```

**Fix — auto-index orphans**: For each orphan, read its first 10 lines to determine the
topic, then add it to the matching MEMORY_INDEX.md topic section with the appropriate tier:
- `{investigations}/` → T3 entry
- `design/` → T2 entry
- Reference analysis → T4 entry

If no existing topic matches, create a new topic section.
Delete if obsolete (empty or completed investigations).
After indexing orphans, sync MEMORY_INDEX.md to repo `{memory}/`.

## Check 3: Staleness

References to files or features that no longer exist or have moved.

```bash
# Check evidence file references still exist
echo "=== Stale evidence references ==="
grep -oP '{investigations}/[a-zA-Z0-9_-]+\.md' "{memory}/MEMORY_INDEX.md" | while read f; do
  [ ! -f "$f" ] && echo "  STALE: $f"
done
```

Also check: do Tier 1 file descriptions still match their actual content?
Read the first 10 lines of each Tier 1 file and compare against its description
in MEMORY_INDEX.md §Tier 1 File Catalog.

**Fix**: Update stale references. Mark deleted files with `(archived)` or remove.

## Check 4: Concept Gaps (full mode only)

Topics referenced in code or spec but lacking knowledge coverage.

1. Check if every spec file has a corresponding topic in MEMORY_INDEX.md.
2. Search for `TODO` in spec files — acknowledged gaps.
3. Check for concepts in CLAUDE.md gates that lack spec coverage.

**Fix**: For important gaps, create an evidence file stub. For minor gaps, note in MEMORY_INDEX.md.

## Check 5: Contradictions (full mode only)

Cross-check claims between tiers:
1. Spec vs design docs — do they agree on invariants?
2. Spec vs reference analysis (if T4 exists) — "spec says X, reference does Y"
3. Platform knowledge vs spec — HW constraints reflected in invariants?

Focus on the 3-5 most actively used topics rather than auditing everything.

**Fix**: Resolve by checking against code (source of truth). Update the stale document.

## Check 6: Index Quality (full mode only)

1. **Coverage**: Topics with only one tier of coverage = fragile.
2. **Actionability**: Every topic has at least one grep keyword or file path?
3. **Size**: MEMORY_INDEX.md reasonable size? (Consider splitting if too large.)

## Output

```
## Knowledge Lint — [date]

| Check | Status | Issues |
|-------|--------|--------|
| 1. Cross-ref integrity | PASS/FAIL | [N broken refs] |
| 2. Orphan knowledge | PASS/WARN | [N orphan files] |
| 3. Staleness | PASS/WARN | [N stale refs] |
| 4. Concept gaps | INFO | [N gaps found] |
| 5. Contradictions | PASS/FAIL | [N contradictions] |
| 6. Index quality | INFO | [coverage %, size] |

### Issues Found
[List each with file path and recommended fix]

### Actions Taken
[List fixes applied during this lint run]
```

Fix PASS/WARN issues immediately. FAIL issues require user input if ambiguous.

## Pitfalls
| Pitfall | Fix |
|---------|-----|
| Checking all backticked tokens as file refs | Only check tokens that look like file paths (.md suffix) |
| Loading large files to verify content | Read first 10 lines, compare against description |
| Exhaustive contradiction audit | Focus on 3-5 most active topics from recent work |
