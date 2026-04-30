<!--
Skill Template: lint-memory
Pattern: Maintenance

PORTING INSTRUCTIONS:
1. Replace ALL {placeholder} variables with project-specific paths:
   - {investigations}/ → your gate-evidence / investigation files directory
   - {design}/         → your subsystem design docs directory
   - {spec}/           → your behavioral spec directory
   - {reference}/      → your production analysis / reference directory
   - {dev_notes}/      → your dev notes directory (captains_log.md, session_state.md, etc.)
   - {memory}/         → your repo memory directory (default: memory/)
2. The $AUTO variable must be re-derived in EACH bash block (fresh subshell).
   For Claude Code AUTO-MEMORY mode, the one-liner below is a valid default.
   For other platforms with auto-memory, replace it with that platform's
   resolver. In REPO-ONLY mode, remove AUTO-MEMORY checks or keep their skip
   guards:
     AUTO=$(node -e "const os=require('os'),path=require('path');console.log(path.join(os.homedir(),'.claude','projects',process.cwd().replace(/[^a-zA-Z0-9]/g,'-'),'memory'))")
3. Decide memory mode before keeping mirror checks:
   - AUTO-MEMORY: keep Check 7 and install a canonical classifier helper.
   - REPO-ONLY: remove Check 7 from quick/full dispatch or keep its REPO-ONLY
     skip guard; do not require $AUTO or mirror drift classification.
4. Check 9 (Refinement Candidates) and Content Contracts M+1..M+5 delegate
   to lib shell scripts — install them under the selected native procedure
   support directories, e.g. `{procedure_dir}/lint-memory/lib/` and
   `{procedure_dir}/lint-harness/lib/`, and adapt their file-path constants for
   your project's layout.
5. Content Contract M+2 (captains_log trigger-prefix): set SESSION_THRESHOLD
   to your project's adoption-start session (grandfather pre-adoption sessions).
   New projects: use 0 (all sessions apply).
6. Remove checks for tiers your project doesn't use (e.g., {reference}/ if
   no production analysis exists). Remove the corresponding dispatch table rows.
7. Check 7 (Mirror Drift) requires the canonical classifier helper
   and applies only in AUTO-MEMORY mode:
   - Install or generate a helper at the selected native helper/library path and
     set `{memory_canonical_helper}` to it.
   - This lib classifies each filename's canonical side (auto vs repo) and is the
     SSOT invoked by Check 7's `canonical_side()` function.
8. Save to the selected native procedure directory.

This template is NOT ready to use as-is. It must be adapted.
-->

---
description: "Audit knowledge consistency across the memory system. Checks: cross-ref integrity, orphan knowledge, stale entries, concept gaps, contradictions, index quality, auto↔repo mirror drift, refinement candidates. Directive-ref audit relocated to /lint-harness H4. Trigger: milestone close (after /sync-docs), or manual."
---
# Lint Memory — Memory System Health Check

Audit the compiled knowledge for consistency, completeness, and freshness.
`/sync-docs` checks docs vs code; this checks **knowledge vs knowledge** —
are the memory tiers internally consistent?

**The test**: If a new session starts and loads MEMORY_INDEX.md, will every pointer
lead to a real, current, non-contradictory file? If not, the knowledge base is rotting.

## Arguments

`$ARGUMENTS` — Scope. One of:
- `full` — All checks (Checks 1-7 rot-prevention + Check 9 refinement candidates + content contracts M+1..M+6). Use at milestone close.
- `quick` — Checks 1-3, plus Check 7 only in AUTO-MEMORY mode. Use mid-milestone.
- `<check>` — Run a specific check.

**Dispatch contract** — arg maps to section by the explicit table below, NOT by substring match:

| `<check>` arg | Target section |
|---------------|----------------|
| `integrity` | §Check 1 (Cross-Ref Integrity) |
| `orphans` | §Check 2 (Orphan Knowledge) |
| `stale` | §Check 3 (Staleness) |
| `gaps` | §Check 4 (Concept Gaps) |
| `contradictions` | §Check 5 (Contradictions) |
| `index` | §Check 6 (Index Quality) |
| `mirror` | §Check 7 (Mirror Drift) |
| `refinement` | §Check 9 (Refinement Candidates) |
| `contracts` | §Content Contracts (M+1..M+6) |

In `full` mode: Checks 1-6, Check 7 only in AUTO-MEMORY mode, then 9 + M+1..M+6 in order. Check 8 is relocated; see stub.
In `refinement` mode: ONLY Check 9 (no other checks).
In `quick` mode: Checks 1+2+3, plus Check 7 only in AUTO-MEMORY mode (Check 9 and M+1..M+6 NOT included).

## Global rule — audit after any delete

**Any `rm` of a memory file (at any point during this skill) MUST be followed
by `/lint-memory quick` before reporting completion.**

Why: deletion is the one operation the memory sync hook doesn't mirror.
A single `rm` can create a broken reference (Check 1), a stale cross-ref (Check 3),
or a one-sided mirror (Check 7). The `quick` scope covers exactly these three.

Running the post-delete audit in the same lint run is the only defensible time
to fix new findings. Leaving them for the next session is how knowledge bases rot.

If the post-delete audit surfaces a new finding, fix it before reporting.

## Instructions

### Check 1: Cross-Reference Integrity

Every file path mentioned in MEMORY_INDEX.md must exist.

```bash
# PORTING: set AUTO each block — fresh subshell, hardcoded slug breaks portability
AUTO=$(node -e "const os=require('os'),path=require('path');console.log(path.join(os.homedir(),'.claude','projects',process.cwd().replace(/[^a-zA-Z0-9]/g,'-'),'memory'))")
# Repo-only mode: fall back to {memory}/MEMORY_INDEX.md if auto-memory absent
INDEX=$([ -f "$AUTO/MEMORY_INDEX.md" ] && echo "$AUTO/MEMORY_INDEX.md" || echo "{memory}/MEMORY_INDEX.md")

# Extract all file paths from MEMORY_INDEX.md and verify they exist
grep -oP '`[^`]+\.(md|cc|h|c)`' "$INDEX" | tr -d '`' | sort -u | while read f; do
  # PORTING: add your project's directory roots to the prefix list
  found=0
  for prefix in "" "{memory}/" "{spec}/" "{design}/" "{dev_notes}/" \
    "{investigations}/" "{reference}/"; do
    [ -f "${prefix}${f}" ] && found=1 && break
  done
  [ $found -eq 0 ] && echo "BROKEN: $f"
done
```

Also check feedback files referenced in MEMORY_INDEX.md §Feedback by Context table.
The table uses short names (e.g., `evidence_file_before_hw_fix`) but actual files
have `feedback_` prefix (e.g., `feedback_evidence_file_before_hw_fix.md`).

```bash
AUTO=$(node -e "const os=require('os'),path=require('path');console.log(path.join(os.homedir(),'.claude','projects',process.cwd().replace(/[^a-zA-Z0-9]/g,'-'),'memory'))")
INDEX=$([ -f "$AUTO/MEMORY_INDEX.md" ] && echo "$AUTO/MEMORY_INDEX.md" || echo "{memory}/MEMORY_INDEX.md")

# Tolerant heading match: "Feedback by Context" OR "Feedback Files by Context"
sed -n '/### Feedback.*by Context/,/^### /p' "$INDEX" | \
  grep -oP '`[a-z_]+`' | tr -d '`' | sort -u | while read f; do
  if [ ! -f "$AUTO/feedback_${f}.md" ] && [ ! -f "$AUTO/${f}.md" ] &&
     [ ! -f "{memory}/feedback_${f}.md" ] && [ ! -f "{memory}/${f}.md" ]; then
    echo "MISSING: ${f} (checked auto/repo feedback_${f}.md and ${f}.md)"
  fi
done
```

**Fix**: Remove broken references or create the missing file.

### Check 2: Orphan Knowledge

Files that exist in the knowledge base but are NOT indexed in MEMORY_INDEX.md.
These are invisible to the retrieval system — they exist but can't be found.

```bash
AUTO=$(node -e "const os=require('os'),path=require('path');console.log(path.join(os.homedir(),'.claude','projects',process.cwd().replace(/[^a-zA-Z0-9]/g,'-'),'memory'))")
# Repo-only mode: fall back to {memory}/MEMORY_INDEX.md if auto-memory absent.
INDEX=$([ -f "$AUTO/MEMORY_INDEX.md" ] && echo "$AUTO/MEMORY_INDEX.md" || echo "{memory}/MEMORY_INDEX.md")
ORPHAN_FILES=""

add_orphan() { ORPHAN_FILES="$ORPHAN_FILES $1"; }

# PORTING: adapt directory paths to match your project's knowledge layout
echo "=== Unindexed investigation files ==="
for f in {investigations}/*.md; do
  [ -f "$f" ] || continue
  base=$(basename "$f")
  grep -q "$base" "$INDEX" 2>/dev/null || { echo "  ORPHAN: $f"; add_orphan "$f"; }
done

echo "=== Unindexed design docs ==="
for f in {design}/*.md; do
  [ -f "$f" ] || continue
  base=$(basename "$f")
  grep -q "$base" "$INDEX" 2>/dev/null || { echo "  ORPHAN: $f"; add_orphan "$f"; }
done

echo "=== Unindexed reference / production analysis ==="
for f in {reference}/*.md; do
  [ -f "$f" ] || continue
  base=$(basename "$f")
  grep -q "$base" "$INDEX" 2>/dev/null || { echo "  ORPHAN: $f"; add_orphan "$f"; }
done

echo "=== Unindexed flat memory files (auto + repo) ==="
for root in "$AUTO" {memory}; do
  for f in "$root"/*.md; do
    [ -f "$f" ] || continue
    base=$(basename "$f")
    case "$base" in MEMORY.md|MEMORY_INDEX.md|README.md) continue ;; esac
    stem=$(basename "$f" .md)
    grep -q "$stem" "$INDEX" 2>/dev/null || { echo "  ORPHAN: $f"; add_orphan "$f"; }
  done
done
ORPHAN_FILES=$(echo "$ORPHAN_FILES" | tr ' ' '\n' | awk 'NF && !seen[$0]++')
```

#### Step 2a: Structural encoding probe (BEFORE deciding delete vs index)

Orphans look like "dead knowledge" but some encode lessons already enforced
structurally in a native gate/helper, skill, resident-rules directive, WORKFLOW.md procedure,
or Tier 1 rollup (gotchas.md, hardware.md). Deleting those is safe. Deleting
an orphan whose lesson lives only in the orphan file permanently loses it.

**The probe gathers evidence; YOU (the agent) classify.** Grep-matching short
English tokens is noisy — mechanical hit-counting produces false-REFLECTED
rates near 100%. The probe emits raw matching lines, and you decide whether
each hit is genuinely about the orphan's topic vs a coincidental word collision.

```bash
# Build the search-term pool for a single orphan.
orphan_terms() {
  local f="$1"
  local stem=$(basename "$f" .md | sed -E 's/^(feedback|gotcha|hardware|project|reference|user)_//')
  echo "$stem" | tr '_' ' '
}

echo "=== Orphan evidence (for agent classification) ==="
for f in $ORPHAN_FILES; do
  base=$(basename "$f")
  terms=$(orphan_terms "$f")
  # OR-pattern over terms ≥4 chars (skip short tokens that explode noise)
  pattern=$(echo "$terms" | tr ' ' '\n' | awk 'length($0)>=4' | paste -sd'|')

  echo ""
  echo "--- Orphan: $base ---"
  echo "Terms: $terms"
  echo "First 6 lines of orphan (topic context):"
  head -6 "$f" 2>/dev/null | sed 's/^/  | /'

  # Historical-marker hint — for STALE classification
  hist=$(grep -hoE '\b(M[0-9]+|S[0-9]+)\b|\b(completed|deprecated|resolved|landed|archived)\b' "$f" 2>/dev/null | sort -u | tr '\n' ' ')
  [ -n "$hist" ] && echo "Historical markers: $hist"

  [ -z "$pattern" ] && { echo "(no searchable terms — stem too short)"; continue; }

  # Structural layers — emit up to 5 matching lines per layer, with path:lineno:text
  # PORTING: adapt layer paths for your project structure
  for layer_label in "helpers:{native_helper_dir}" "procedures:{procedure_dir}" \
                     "resident:{resident_rules}" "WORKFLOW:WORKFLOW.md" \
                     "gotchas:{memory}/gotchas.md" "hardware:{memory}/hardware.md"; do
    label=${layer_label%%:*}; path=${layer_label#*:}
    [ -e "$path" ] || continue
    matches=$(grep -riInE "$pattern" "$path" 2>/dev/null | head -5)
    if [ -n "$matches" ]; then
      echo "[$label]"
      echo "$matches" | sed 's/^/  /'
    fi
  done

  if grep -riqE "$pattern" "{memory}/MEMORY_INDEX.md" 2>/dev/null; then
    echo "[index] term hit (but orphan is not indexed — coincidental)"
  fi
done
```

#### Step 2b: Agent classifies from evidence

For each orphan block above, read the matching lines and decide:

| Classification | Signal in the evidence | Action |
|---------------|------------------------|--------|
| **REFLECTED** | ≥1 hit in helpers/procedures/resident rules/WORKFLOW/gotchas/hardware that is *actually about the orphan's topic* (not a coincidental word match) | Delete both sides (see dual-delete below) |
| **UNREFLECTED** | No hits, OR all hits are coincidental word collisions | Index into MEMORY_INDEX.md — sole copy, deletion loses the lesson |
| **STALE** | Orphan's own content references a completed milestone/session AND no live structural hits | Promote essence to `{dev_notes}/captains_log.md`, then delete both sides |

**Judgment calls:**
- A hook with a comment citing the session that spawned it IS evidence — the hook encodes the lesson structurally.
- `gotchas.md` and `hardware.md` rollups are the most reliable signal — if the orphan's specific claim is summarized there, it's REFLECTED.
- When in doubt: **prefer UNREFLECTED**. Indexing is cheap; deletion is permanent.

**Indexing** (for UNREFLECTED): read first 10 lines, add to the matching
MEMORY_INDEX.md topic section with the appropriate tier:
- `{investigations}/` → T3 entry in the nearest topic section
- `{design}/` → T2 entry
- `{reference}/` → T4 entry
- `feedback_*.md` → add to §Feedback by Context table
- No matching topic → create a new topic section.

**Dual-side delete (CRITICAL)**: the memory sync hook mirrors Edit|Write **but
not unlink**. Deleting on only one side leaves the other alive → next
`/lint-memory` run will flag it as `MISSING CANONICAL` or `MISSING MIRROR`
(Check 7) and start an investigation loop. Always remove both copies:

```bash
AUTO=$(node -e "const os=require('os'),path=require('path');console.log(path.join(os.homedir(),'.claude','projects',process.cwd().replace(/[^a-zA-Z0-9]/g,'-'),'memory'))")
# For each REFLECTED or STALE orphan:
rm -f "$AUTO/<basename>.md" "{memory}/<basename>.md"
```

**Promote-before-delete (for STALE)**: append a 1-line essence to
`{dev_notes}/captains_log.md` under the relevant session entry or today's date.
Keep it to the concrete fact, not the full feedback narrative.

#### Step 2c: MANDATORY post-delete audit

**Any `rm` of a memory file — in this check or any other — requires an
immediate re-audit.** Unlink is asymmetric (the memory sync hook doesn't mirror
it), stale index references become BROKEN (Check 1), and orphan cross-refs
become STALE (Check 3). A single delete can create 3-4 new findings.

```bash
# After ANY rm of a memory file, run these three checks back-to-back:
/lint-memory integrity   # Check 1 — catches broken references to the deleted file
/lint-memory stale       # Check 3 — catches stale cross-refs
/lint-memory mirror      # Check 7 — catches unlink-asymmetry (one side deleted, other alive)
```

If any of the three flags a new issue, fix it in the same lint run before
reporting completion. The `quick` scope (`/lint-memory quick` = Checks 1-3,
plus Check 7 only in AUTO-MEMORY mode) is the exact set this post-delete audit
needs.

### Check 3: Staleness

References to sessions, files, or features that no longer exist or have moved.

```bash
AUTO=$(node -e "const os=require('os'),path=require('path');console.log(path.join(os.homedir(),'.claude','projects',process.cwd().replace(/[^a-zA-Z0-9]/g,'-'),'memory'))")

# Check for references to deleted investigation files
echo "=== Stale investigation references ==="
grep -oP '{investigations}/[a-z_]+\.md' "$AUTO/MEMORY_INDEX.md" | while read f; do
  [ ! -f "$f" ] && echo "  STALE: $f (deleted)"
done

# Check session references are plausible (not referencing future sessions)
# PORTING: adapt path to your session state file
LATEST_SESSION=$(grep -oP 'S\d+' {dev_notes}/session_state.md 2>/dev/null | sort -t'S' -k1 -n | tail -1)
echo "Latest session: $LATEST_SESSION"
```

Also check: do Tier 1 file descriptions still match their actual content?
Read the first 10 lines of each Tier 1 file and compare against its description
in MEMORY_INDEX.md §Tier 1 File Catalog.

**Fix**: Update stale references. Mark deleted files with `(archived)` or remove
the reference line from the index. When *deleting* a memory file entirely,
remove both sides (see Check 2 §Dual-side delete) because the memory sync hook
does not propagate unlink.

### Check 4: Concept Gaps

Topics referenced in code or spec but lacking dedicated coverage.

```bash
# PORTING: adapt paths for your spec directory
echo "=== Spec files without MEMORY_INDEX topic ==="
for f in {spec}/[0-9]*.md; do
  base=$(basename "$f")
  AUTO=$(node -e "const os=require('os'),path=require('path');console.log(path.join(os.homedir(),'.claude','projects',process.cwd().replace(/[^a-zA-Z0-9]/g,'-'),'memory'))" 2>/dev/null)
  INDEX=$([ -f "$AUTO/MEMORY_INDEX.md" ] && echo "$AUTO/MEMORY_INDEX.md" || echo "{memory}/MEMORY_INDEX.md")
  grep -q "$base" "$INDEX" 2>/dev/null || echo "  GAP: $base"
done

echo "=== TODOs in spec ==="
grep -rn "TODO" {spec}/ 2>/dev/null | head -10
```

Also check if every spec file has a corresponding topic in MEMORY_INDEX.md
and search for concepts in resident rules/native gates that lack spec coverage.

**Fix**: For important gaps, create an evidence file stub. For minor gaps, add a
note to the topic section in MEMORY_INDEX.md.

### Check 5: Contradictions

Cross-check claims between tiers:

1. **Spec vs design docs**: Read key claims from core spec files covering your
   system's main behaviors. Compare against corresponding design docs. Flag divergence.
2. **Spec vs reference analysis**: If reference analysis exists for a topic,
   compare key behavioral claims. Flag "spec says X, reference does Y."
3. **Platform knowledge vs spec**: Hardware constraints should be reflected in
   spec invariants. Flag any platform-knowledge claim not backed by a spec invariant.
4. **MEMORY_INDEX descriptions vs file content**: For each Tier 1 file, verify the
   one-line description in the catalog matches what the file actually contains.

Focus on the 3-5 most actively used topics rather than auditing everything.

**Fix**: Resolve contradictions by checking against code (source of truth) and
updating the stale document. Document the resolution in `{dev_notes}/captains_log.md`.

### Check 6: Index Quality

Is MEMORY_INDEX.md doing its job as the knowledge index?

```bash
AUTO=$(node -e "const os=require('os'),path=require('path');console.log(path.join(os.homedir(),'.claude','projects',process.cwd().replace(/[^a-zA-Z0-9]/g,'-'),'memory'))")

echo "=== MEMORY_INDEX.md stats ==="
wc -l "$AUTO/MEMORY_INDEX.md"
echo "Topic sections:"
grep -c "^## " "$AUTO/MEMORY_INDEX.md"
echo "T1 references:"
grep -c "\*\*T1\*\*" "$AUTO/MEMORY_INDEX.md"
echo "T2 references:"
grep -c "\*\*T2\*\*" "$AUTO/MEMORY_INDEX.md"
echo "T3 references:"
grep -c "\*\*T3\*\*" "$AUTO/MEMORY_INDEX.md"
```

1. **Coverage**: Topics with only one tier of coverage = fragile.
2. **Actionability**: Every topic has at least one concrete grep keyword or file path?
3. **Currency**: Is the "Active" section in MEMORY.md Tier 0 still accurate?
4. **Size**: Is MEMORY_INDEX.md under 250 lines? Consider splitting if larger.

**Fix**: Add missing tier references. Compress or merge thin topics.

### Check 7: Mirror Drift (auto vs repo)

Canonical side is **split by filename category** per `memory_system.md §Canonical-Ownership Rule`
(rule SSOT; the installed canonical classifier helper is authoritative).
This check invokes the classifier and reports drift direction; it does not redefine the rule.

This check is AUTO-MEMORY only. In REPO-ONLY mode there is no mirror to audit;
skip Check 7 and ensure Check 1-3 use `{memory}/MEMORY_INDEX.md` as the index.

```bash
AUTO=$(node -e "const os=require('os'),path=require('path');console.log(path.join(os.homedir(),'.claude','projects',process.cwd().replace(/[^a-zA-Z0-9]/g,'-'),'memory'))")
REPO="{memory}"

if [ ! -d "$AUTO" ] && [ -f "$REPO/MEMORY_INDEX.md" ]; then
  echo "REPO-ONLY mode detected: skipping mirror drift check."
  exit 0
fi

MEMORY_CANONICAL="${MEMORY_CANONICAL:-{memory_canonical_helper}}"

if [ ! -f "$MEMORY_CANONICAL" ]; then
  echo "SKIP: canonical classifier helper not installed; Check 7 applies only when AUTO-MEMORY mirror sync is adopted."
  exit 0
fi

# Derive canonical set — same algorithm as sync_memory in workflow/memory_sync_rule.md.
CANON=$({
  grep -hoE '[a-zA-Z0-9_][a-zA-Z0-9_./-]*\.md' \
    "$AUTO/MEMORY.md" "$AUTO/MEMORY_INDEX.md" \
    "$REPO/MEMORY.md" "$REPO/MEMORY_INDEX.md" 2>/dev/null
  for idx in "$AUTO/MEMORY_INDEX.md" "$REPO/MEMORY_INDEX.md"; do
    [ -f "$idx" ] || continue
    # Tolerate either heading: current "Feedback by Context" or legacy
    # "Feedback Files by Context".
    sed -n '/### Feedback.*by Context/,/^### /p' "$idx" \
      | grep -oP '`[a-z_]+`' | tr -d '`' | sed 's/^/feedback_/; s/$/.md/'
  done
} | sort -u | grep -v '/' | while read f; do
  { [ -f "$AUTO/$f" ] || [ -f "$REPO/$f" ]; } && echo "$f"
done)

[ -z "$CANON" ] && { echo "  FAIL: canonical set is empty — MEMORY.md/MEMORY_INDEX.md unreadable?"; exit 1; }

# Classify each file's canonical side via the installed SSOT classifier CLI.
canonical_side() {
  node "$MEMORY_CANONICAL" classify "$1"
}

echo "=== Canonical set ($(echo "$CANON" | wc -l) files, split by category) ==="

INSYNC=0; DRIFT_EXPECTED=0; DRIFT_WRONG=0; MISSING_MIRROR=0; MISSING_CANON=0
for base in $CANON; do
  case "$base" in
    lessons_learned*.md|feedback_README.md|feedback_template.md) continue ;;
  esac
  side=$(canonical_side "$base")
  auto_copy="$AUTO/$base"
  repo_copy="$REPO/$base"
  case "$side" in
    auto) src="$auto_copy"; dst="$repo_copy"; dir="auto→repo" ;;
    repo) src="$repo_copy"; dst="$auto_copy"; dir="repo→auto" ;;
    *) echo "  UNKNOWN canonical side for $base: '$side' (canonical classifier error?)"; continue ;;
  esac

  if [ ! -f "$src" ] && [ ! -f "$dst" ]; then
    echo "  MISSING BOTH: $base (canonical set references a file in neither — stale reference in MEMORY.md?)"
  elif [ ! -f "$src" ] && [ -f "$dst" ]; then
    echo "  MISSING CANONICAL ($dir): $base — canonical side empty, mirror has it. Investigate."
    MISSING_CANON=$((MISSING_CANON+1))
  elif [ -f "$src" ] && [ ! -f "$dst" ]; then
    echo "  MISSING MIRROR ($dir): $base — sync will create"
    MISSING_MIRROR=$((MISSING_MIRROR+1))
  elif ! diff -q "$src" "$dst" >/dev/null 2>&1; then
    src_mtime=$(stat -c %Y "$src")
    dst_mtime=$(stat -c %Y "$dst")
    if [ "$src_mtime" -ge "$dst_mtime" ]; then
      echo "  DRIFT EXPECTED ($dir): $base — canonical newer, sync_memory will fix"
      DRIFT_EXPECTED=$((DRIFT_EXPECTED+1))
    else
      echo "  DRIFT WRONG-DIRECTION ($dir): $base — MIRROR is newer than canonical. STOP: someone edited $dst directly. Investigate before syncing."
      DRIFT_WRONG=$((DRIFT_WRONG+1))
    fi
  else
    INSYNC=$((INSYNC+1))
  fi
done

echo ""
echo "=== Summary ==="
echo "  In sync:             $INSYNC"
echo "  Drift (expected):    $DRIFT_EXPECTED"
echo "  Drift (wrong-dir):   $DRIFT_WRONG"
echo "  Missing mirror:      $MISSING_MIRROR"
echo "  Missing canonical:   $MISSING_CANON"

echo ""
echo "=== Extras (files in memory scope NOT in canonical set) ==="
for f in "$AUTO"/*.md "$REPO"/*.md; do
  [ -f "$f" ] || continue
  base=$(basename "$f")
  [ "$base" = "MEMORY.md" ] && continue
  [ "$base" = "MEMORY_INDEX.md" ] && continue
  [ "$base" = "README.md" ] && continue
  echo "$CANON" | grep -qx "$base" && continue
  echo "$base"
done | sort -u | sed 's/^/  EXTRA: /'
```

**Classification — per category**:

| Result | Meaning | Fix |
|--------|---------|-----|
| In sync | Canonical and mirror identical | No action |
| DRIFT EXPECTED | Canonical newer than mirror | Run `sync_memory` from `workflow/memory_sync_rule.md` |
| DRIFT WRONG-DIRECTION | Mirror newer than canonical | **STOP.** Investigate before syncing. |
| MISSING MIRROR | Canonical exists, mirror empty | Run `sync_memory` |
| MISSING CANONICAL | Mirror exists, canonical empty | Investigate. Do NOT blindly delete. |
| MISSING BOTH | Neither side has the file | Stale reference in MEMORY.md or MEMORY_INDEX.md |
| EXTRA | File exists in memory scope but not referenced from any index | Orphan (add to index) or retired (delete). `/lint-memory orphans` covers this more thoroughly. |

**Fix — do NOT one-shot sync**. DRIFT WRONG-DIRECTION and MISSING CANONICAL MUST
be investigated individually. `sync_memory` correctly handles DRIFT EXPECTED and
MISSING MIRROR, but silently overwrites wrong-direction drifts if run without investigation.

### Check 8: Directive Refs (RELOCATED — see /lint-harness)

This check has been relocated to `/lint-harness` because the rule audits a
harness primitive (resident rules), not memory data — it belongs on the harness
side of the memory-vs-harness authority split.

| Old sub-check | New home in `/lint-harness` |
|---------------|-----------------------------|
| 8a. Markdown links from resident rules to `.md`/`.cjs` paths | H4 (BROKEN-LINK) |
| 8b. Resident `## Skills` block `/xxx` ↔ native procedure file parity | H2 (MISSING-FILE / MISSING-CLASSIFICATION) |
| 8c. Backticked file refs in directive bodies | H4 (BROKEN-REF) |

**To run the audit**: `/lint-harness crossref` (8a+8c) and `/lint-harness skills` (8b),
or `/lint-harness quick` (both plus H1).

This stub is intentionally retained (audit-trail preservation per
`harness-design.md §Rule 2`). Do NOT delete this heading.

### Check 9: Refinement Candidates

Emits `/consolidate-memory <op> <target>` commands from lint signals.
Detection only — user decides whether to run. Full mode + standalone
`/lint-memory refinement` scope; NOT in quick mode.

**Dispatch**: `full` runs all checks; `refinement` runs ONLY this check;
`quick` runs 1+2+3, plus 7 only in AUTO-MEMORY mode, and explicitly SKIPS this one.

```bash
# PORTING: install refinement_candidates.sh in {procedure_dir}/lint-memory/lib/
# The script scans memory files for consolidation signals (oversize feedback files,
# recurring gotcha patterns, orphan rationale etc.) and emits /consolidate-memory commands.
# Rationale and signal taxonomy: your memory/memory_consolidation.md §Refinement Candidates
# (or equivalent spec for your project).
bash "{procedure_dir}/lint-memory/lib/refinement_candidates.sh"
```

### Content Contracts: M+1..M+6

Per-file-kind grammar audits — each rule targets one file-kind's structural invariant.

| ID | Rule |
|----|------|
| M+1 | `{dev_notes}/session_state.md §Current Position` template — single `P<n> DONE` or single `P<n> IN PROGRESS`, body ≤15 non-empty lines |
| M+2 | `{dev_notes}/captains_log.md` trigger-prefix — every `## S<N>` entry matches `## S<N> — [triggers: ...]` format. PORTING: set SESSION_THRESHOLD=<N> to grandfather pre-adoption sessions; new projects use 0 (all apply). |
| M+3 | `{dev_notes}/master_plan/M<N>/README.md` `**Status**:` line carries a recognized status keyword |
| M+4 | `$AUTO/feedback_*.md` frontmatter has `name`, `description`, `type: feedback` |
| M+5 | `{memory}/gotchas.md` — every `### <slug>` heading appears in the keyword index |
| M+6 | memory-side timeline rationing — non-whitelisted memory files must not cite `M<N>` / `S<N>` outside sanctioned `TODO(S<N>):` forms |

```bash
# M+1..M+5 — PORTING: install content_contract_checks.sh in {procedure_dir}/lint-memory/lib/
# and adapt file-path constants inside it for your project's directory layout.
bash "{procedure_dir}/lint-memory/lib/content_contract_checks.sh"

# M+6 (shared lib with /lint-harness H9)
# PORTING: install timeline_scan.sh in {procedure_dir}/lint-harness/lib/
# Args: <memory-dir> <compiled-memory-dir-to-exclude>
bash "{procedure_dir}/lint-harness/lib/timeline_scan.sh" \
  {memory} {memory}/memory_clusters
```

`contracts` scope runs both; `full` scope includes them after Check 9.

## Output

After running all checks, produce a summary:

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
| 7. Mirror drift | PASS/FAIL | [N drifted, direction] |
| 8. Directive refs | RELOCATED | see /lint-harness |
| 9. Refinement candidates | INFO | [N compile-feedback + promote candidates] |

### Refinement Candidates
[Verbatim stdout of refinement_candidates.sh, or "(no candidates)".]

### Issues Found
[List each issue with file path and recommended fix]

### Actions Taken
[List fixes applied during this lint run]
```

Save the summary to `{dev_notes}/knowledge_lint_[date].md`.
Fix PASS/WARN issues immediately. FAIL issues require user input if ambiguous.

## When to Run

- **Milestone close**: `full` — after `/sync-docs`, before `/optimize-harness`
- **Mid-milestone**: `quick` — after significant research or spec updates
- **Standalone triage**: `refinement` — when deciding whether to run `/consolidate-memory`
- **Manual**: Any specific check when you suspect knowledge rot

## Relationship to Other Skills

| Skill | What It Checks | Overlap |
|-------|---------------|---------|
| `/sync-docs` | Docs vs code (content propagation) | Complementary — checks knowledge vs knowledge |
| `/optimize-harness` | Harness rules vs lessons learned | Complementary — checks knowledge tiers |
| `/lint-harness` | Harness primitives audit | Owns Check 8 (directive refs) now |
| `/lint-memory` | Memory tiers vs each other | This skill |

## Pitfalls

| Pitfall | Fix |
|---------|-----|
| Checking all backticked tokens as file refs | Only check tokens that look like file paths (.md suffix) |
| Loading large files to verify content | Read first 10 lines, compare against description |
| Exhaustive contradiction audit | Focus on 3-5 most active topics from recent session work |
| Deleting an orphan without the structural-encoding probe | UNREFLECTED orphans lose their lesson permanently — run Step 2a first |
| Single-side delete of a memory file | memory sync hook doesn't mirror unlink — always delete both sides |
| Running sync_memory before investigating DRIFT WRONG-DIRECTION | Sync silently overwrites the investigation target — check mtime and content first |
| Skipping the post-delete quick audit | Check 2c is mandatory after any rm — new findings are created in the same operation |
