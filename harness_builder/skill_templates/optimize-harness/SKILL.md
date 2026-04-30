<!--
Skill Template: optimize-harness
Pattern: Maintenance

PORTING INSTRUCTIONS:
1. Adjust {memory} path and {dev_notes} path to match your project.
2. Adjust the resident rules line budget (default: ~120 lines unless the
   selected platform's resident file convention needs a different budget).
3. Q3's classification table covers generic harness primitives — add project-specific
   destinations (e.g., hardware.md, api_patterns.md) as they emerge.
4. Q6's compile-feedback prompt threshold (5 files) is adjustable in state.cjs DEFAULT_THRESHOLDS.
5. Full mode F2 "lightweight components" table: adapt metric thresholds to your project.
6. Replace {memory_mode} with AUTO-MEMORY or REPO-ONLY.
7. Replace {native_helper_dir}/state.cjs with the selected native state helper path.
8. For AUTO-MEMORY mode, replace {auto_memory_print_command} with a command that
   prints the platform's auto-memory directory. For REPO-ONLY, leave it empty
   or remove the AUTO-MEMORY branches.
9. Replace optional skill names with the native command names only if they are
   installed. Otherwise keep the manual fallback text.
10. Save to the selected native procedure directory.

This template is NOT ready to use as-is. It must be adapted.
-->

---
description: "Self-optimize the dev harness. Quick: feedback integration + health. Full: structural review at milestone close."
---
# Optimize Harness — Self-Optimization

Integrate methodology lessons into operating documents and keep the harness lean.
**The test**: if a new session starts tomorrow, will the agent behave differently?
If not, the harness hasn't improved.

This skill is methodology, not a rules container. When a new rule emerges, route it
via Q3's classification table — do NOT append it as a pitfall row here.

## Arguments

$ARGUMENTS — Mode: `quick` (feedback integration, 2-3 min) or `full` (structural review, milestone close, 10-15 min)

---

## Quick Mode — Q1 through Q6

### Q1: Scan Feedback And Consolidation Inputs

Read `{memory}/memory_consolidation.md` first. It defines when to promote,
deduplicate, or archive memory entries.

```bash
MEMORY_MODE="{memory_mode}"
STATE_HELPER="{native_helper_dir}/state.cjs"
AUTO_MEMORY_PRINT="{auto_memory_print_command}"

if [ "$MEMORY_MODE" = "AUTO-MEMORY" ] && [ -n "$AUTO_MEMORY_PRINT" ]; then
  AUTO=$($AUTO_MEMORY_PRINT 2>/dev/null)
else
  AUTO=""
fi

if [ -n "$AUTO" ]; then
  FEEDBACK_ROOT="$AUTO"
else
  FEEDBACK_ROOT="{memory}"
fi

if [ ! -d "$FEEDBACK_ROOT" ]; then
  echo "[optimize-harness] feedback root missing: $FEEDBACK_ROOT"
  BACKLOG=0
else
  LAST=$(node -e "
    try { const s=require(process.argv[1]).readState();
          console.log(s.last_optimize_harness || '1970-01-01T00:00:00Z'); }
    catch(e) { console.log('1970-01-01T00:00:00Z'); }" "$STATE_HELPER" 2>/dev/null)
  # Use -newer with a temp file (portable — avoids date -d which is Linux-only).
  LAST_MARKER=$(mktemp)
  node -e "const fs=require('fs'),ts=new Date('$LAST'||'1970').getTime();fs.utimesSync(process.argv[1],ts/1000,ts/1000)" "$LAST_MARKER" 2>/dev/null || true
  find "$FEEDBACK_ROOT" -maxdepth 1 -name 'feedback_*.md' -newer "$LAST_MARKER" -type f 2>/dev/null | sort
  rm -f "$LAST_MARKER"
  BACKLOG=$(find "$FEEDBACK_ROOT" -maxdepth 1 -name 'feedback_*.md' -type f 2>/dev/null | wc -l)
fi
```

In **full mode**, scan ALL `feedback_*.md` regardless of `last_optimize_harness`.
In **quick mode**, only files modified after the last run timestamp.

Also scan `{memory}/gotchas.md` and `{memory}/gotchas_archive.md` for duplicate,
stale, or already-promoted entries.

For each file: is it already reflected in a native gate/helper, resident-rules
directive, WORKFLOW.md procedure, skill pitfall, MEMORY_INDEX.md cue,
domain/spec doc, or architecture recall example? If a durable rule changed,
all retrieval surfaces that encode that rule must be updated, not just the
primary memory page. Missing retrieval coverage → candidate for Q3 promotion.

### Q2: Check Lessons Learned

Read `{memory}/lessons_learned.md`. All entries with `Status: Active` are
pending promotion. For each: is it validated across multiple sessions, or a
one-time observation?

### Q3: Promote Validated Insights

**Gate A — Fact-check**: Verify against current code and captain's log.
- Is the file/function/symbol still there? Does the behavior described still happen?
- Was this a one-time accident, or a pattern across multiple sessions?
- If the claim cites a file/symbol that no longer exists → STALE, discard.

**Gate B — Effectiveness**: Would this change behavior in the NEXT session?
- "If I remove this feedback file and a fresh agent starts tomorrow, does it repeat the mistake?" If NO → already reflected elsewhere → `[ALREADY REFLECTED: <where>]`.
- One-time fixes → `gotchas.md`, not a standing directive.
- Recoverable violations → written rule. Critical violations (wasted work) → hook FIRST.

Only insights passing BOTH gates get promoted. Classify by content type:

| Insight Type | Target |
|-------------|--------|
| Always/never rule | Resident rules file selected in POST_INIT Step 1 (native entrypoint) |
| Harness primitive design rule | `{design}/harness-design.md` or the project's equivalent harness design note |
| How-to procedure | WORKFLOW.md or skill |
| Bug prevention | `{memory}/gotchas.md` |
| Platform/external behavior | T1 topic file (e.g., `hardware.md`, `api_patterns.md`) |
| Skill improvement (when running that skill) | The skill's own pitfall table |
| Retrieval trigger | `{memory}/MEMORY_INDEX.md` |
| Feedback cluster rule (≥3 files, same theme) | `{memory}/memory_clusters/<cluster>/_RULE.md`; use `/consolidate-memory compile feedback` only if that optional subskill is installed |

**Absorb, don't append** — merge/sharpen/retire/add. Re-read the target end-to-end
after every edit for: (a) duplication, (b) two rules in the same slot saying
close-but-different things, (c) rules the new content made dead.

**Archive promoted lessons**: cut from `lessons_learned.md`, append to
`lessons_learned_promoted.md` with `**Status**: Promoted to <target>`.
Archive stale gotchas according to `{memory}/memory_consolidation.md`.

### Q4: Sync Check

After any T1 edit, verify the canonical memory side selected in POST_INIT Step 3b.
AUTO-MEMORY projects sync agent-side memory to repo `{memory}/`; REPO-ONLY
projects update repo `{memory}/` directly. Verify MEMORY.md ≤ 200 lines.

```bash
MEMORY_MODE="{memory_mode}"
AUTO_MEMORY_PRINT="{auto_memory_print_command}"
if [ "$MEMORY_MODE" = "AUTO-MEMORY" ] && [ -n "$AUTO_MEMORY_PRINT" ]; then
  AUTO=$($AUTO_MEMORY_PRINT 2>/dev/null)
  echo "AUTO-MEMORY MODE — run the installed native sync-memory procedure after T1 edits"
  wc -l "$AUTO/MEMORY.md" 2>/dev/null || echo "(MEMORY.md not in auto-memory yet)"
else
  echo "REPO-ONLY MODE — repo {memory}/ is sole source of truth"
  wc -l {memory}/MEMORY.md
fi
```

### Q5: Light Health Check

1. **MEMORY.md line count** — if >200, condense or move detail to T1 files.
2. **Index + harness freshness** — run installed audits, or use the fallback checks:
   - If `/lint-memory` is installed: run `/lint-memory quick`. Otherwise manually check broken `MEMORY_INDEX.md` refs, orphan memory files, and stale links.
   - If `/lint-harness` is installed: run `/lint-harness quick`. Otherwise manually check native procedure manifest entries, resident rules skill registry, and cross-reference integrity.
3. **Truth files** — any `gate_evidence/*.md` with completed investigations → promote to spec, delete.
4. **Review what you touched** — re-read targets of Q3 edits. Clean? No duplication?

**Exit constraint**: Harness at least as lean as before. +5 lines added → trim 5 elsewhere.

### Q6: Record + Report

Stamp `last_optimize_harness` as the LAST step of quick mode (completion stamp, not invocation):

```bash
node -e "
const { updateState } = require('{native_helper_dir}/state.cjs');
let stamp = null;
if (!updateState(s => { stamp = new Date().toISOString(); s.last_optimize_harness = stamp; })) process.exit(1);
console.log('last_optimize_harness ←', stamp);
"
```

Do NOT stamp if Q1-Q5 were skipped or aborted — a false stamp silences the
staleness trigger for ~14 days.

```markdown
## Quick Optimization Report
**Scanned**: N feedback files (N new) | **Promoted**: N | **Deferred**: N
| Insight | Source | Promoted To |
|---------|--------|-------------|
**Health**: [component] — [status] | **Net change**: +N/-M lines
```

**Compile-feedback prompt** — check the feedback backlog count on the canonical
feedback root. Only invoke `/consolidate-memory compile feedback` if that
optional subskill is installed and the user explicitly agrees.

```bash
MEMORY_MODE="{memory_mode}"
STATE_HELPER="{native_helper_dir}/state.cjs"
AUTO_MEMORY_PRINT="{auto_memory_print_command}"
if [ "$MEMORY_MODE" = "AUTO-MEMORY" ] && [ -n "$AUTO_MEMORY_PRINT" ]; then
  AUTO=$($AUTO_MEMORY_PRINT 2>/dev/null)
else
  AUTO=""
fi
if [ -n "$AUTO" ]; then
  FEEDBACK_ROOT="$AUTO"
else
  FEEDBACK_ROOT="{memory}"
fi
BACKLOG=$(find "$FEEDBACK_ROOT" -maxdepth 1 -name 'feedback_*.md' -type f 2>/dev/null | wc -l)
LAST_COMPILE=$(node -e "
  try { const s=require(process.argv[1]).readState();
        console.log(s.last_consolidate_memory_compile_feedback || 'never'); }
  catch(e) { console.log('never'); }" "$STATE_HELPER" 2>/dev/null)
echo "BACKLOG=$BACKLOG LAST_COMPILE=$LAST_COMPILE FEEDBACK_ROOT=$FEEDBACK_ROOT"
```

If `BACKLOG > 5`: prompt the user via `AskUserQuestion` (load schema first via
`ToolSearch(query: "select:AskUserQuestion", max_results: 1)`):
- **Question**: `Feedback backlog: N files pending compile (last compile: <LAST_COMPILE>). Run /consolidate-memory compile feedback now?`
- **Options**: `Yes, run it now` → invoke `/consolidate-memory compile feedback`
  same turn only if installed; `Skip` → record `compile-feedback: skipped by user`.

If `AskUserQuestion` load fails: print a visible `[Compile-feedback prompt]` note with
the backlog count in the Q6 report — do NOT silently continue.

**DO NOT invoke `/consolidate-memory` without user's `Yes`** — the prompt is the user-gate.

---

## Full Mode — F1 through F7

Comprehensive review at milestone close. Quick mode first, then deep structural audit.

### F1: Run Quick Mode (Q1-Q6)

Full mode scans ALL feedback files regardless of `last_optimize_harness` timestamp.

### F2: Harness Structural Review

Three-pass for each component — **Lean? Structured? Effective?**

**Lightweight components** — table-driven check:

| Component | Check | Action if Stale |
|-----------|-------|-----------------|
| Resident rules file | Within the selected line budget? Directives 2-3 lines each? Skills table current? Completed milestones removed? | Trim, relocate detail to skills/WORKFLOW.md |
| WORKFLOW.md | Same instruction in 2+ places? Dead sections? Can you find the right procedure in <30s? | Consolidate, split long sections into skills |
| Skills | Inventory matches the resident rules skill section and procedure manifest? Overlapping skills? Pitfalls current? | Merge overlaps, add recent pitfalls |
| Agents | Context loading paths valid? Referenced files exist? | Update paths |
| PROJECT.md | Harness section current? Path map correct? | Update from canonical source |

**Native enforcement/helpers** — the primary enforcement layer. Run:
- Syntax check adopted helper scripts: `for f in {native_helper_dir}/*.cjs; do node -c "$f" && echo "OK: $(basename "$f")" || echo "BROKEN: $(basename "$f")"; done`
- If `/lint-harness hooks` is installed and relevant to this platform, run it. Otherwise manually verify the native procedure manifest and enforcement path match the files on disk.
- If helper tests are installed, run them. TEST-FAIL → fix; TEST-MISSING on critical helpers → Q3 "create test sibling".

### F3: Rule Coverage Audit

For every critical rule in the resident rules file, answer: does a native gate/helper enforce it, or is it
advisory (~80% compliance) only? Missing hook → Q3 promotion candidate.

### F4: Memory Structural Review

If `/lint-memory` is installed, run `/lint-memory full`. Otherwise manually run
the same audit categories: broken refs, orphan knowledge, stale refs,
contradictions, index quality, and mirror drift only in AUTO-MEMORY mode.
MEMORY.md under 200 lines? MEMORY_INDEX.md retrieval cues current?

### F5: Trim and Consolidate

- Merge redundant rules.
- Delete rules that native gates/helpers now enforce (keep the WHY in the helper comment, remove from resident rules).
- Move verbose detail from resident rules to skills or WORKFLOW.md.

### F6: Verify Changes

Re-read every file touched in F2-F5:
- No duplication introduced.
- No cross-references broke.
- Net line count neutral or lower (no bloat).

### F7: Full-Mode Stamp

```bash
node -e "
const { updateState } = require('{native_helper_dir}/state.cjs');
let stamp = null;
if (!updateState(s => {
  stamp = new Date().toISOString();
  s.last_optimize_harness = stamp;
  s.last_optimize_harness_full = stamp;
})) process.exit(1);
console.log('last_optimize_harness_full ←', stamp);
"
```

---

## Pitfalls

| Pitfall | Fix |
|---------|-----|
| Promoting lessons without Gate A fact-check | Gate A is mandatory — stale claims must be discarded, not promoted |
| Adding rules without Gate B effectiveness test | More rules ≠ more compliance; only promote what would change behavior |
| Appending to resident rules without trimming | Attention budget: every line costs; +5 added → trim 5 elsewhere |
| Stamping Q6 before completing Q1-Q5 | Stamp is a completion marker — a false stamp silences the 14-day trigger |
| Routing a harness-design rule to this skill's pitfalls | This skill is methodology; harness primitive rules go to `harness-design.md` |
| Invoking `/consolidate-memory` without user `Yes` | The Q6 prompt IS the user-gate; autonomous invocation bypasses it |
| Running full mode in-milestone | Full mode is for milestone close only; mid-milestone → quick mode |
