# Memory System Guide
#
# PORTING INSTRUCTIONS:
# Replace directory names below with your project's actual paths from PROJECT.md.
# Defaults: {memory} = memory/, {spec} = spec/, {design} = design/,
#           {dev_notes} = dev_notes/, {investigations} = investigations/,
#           {reference} = reference/

> Reference for the agent when it needs to create, maintain, or sync memory files.
> NOT loaded every session — consulted on demand when working with the memory system.

**Structural spec**: `{memory}/architecture.md` is the canonical blueprint — taxonomy
(§1), tiers (§2), layout (§3), naming contracts (§4), canonical-side rules (§5),
3-axis classification (§6), lifecycle (§7), dormancy audit (§8), SSOT whitelist (§9).
This file is the **operational guide** (what to do); architecture.md is the **system
spec** (what the memory system IS and WHY each choice was made).

## Memory Is the State Layer

Memory is one of three harness layers (see `PRINCIPLES.md §15`):

| Layer | Job | Where |
|-------|-----|-------|
| Mechanic | Block, nudge, mint, consume — runs at trigger | `gates/`, `hooks/` |
| Data | The rule the agent reads as text | CLAUDE.md, WORKFLOW.md, skills |
| **State** | **What the agent remembers across sessions** | **MEMORY.md, T1 files, feedback** |

When the memory system grows but agent behavior doesn't change, the gap is usually
at the Mechanic or Data layer — not State. Adding another memory entry rarely fixes
a recurring violation. Install a hook (Mechanic) or write a directive (Data) instead.
Use this guide to know when memory IS the right layer to edit, and when to escalate.

## Where Memory Lives — Two Tiers + Companion Roots

Memory is organized into two tiers by access pattern and refresh rate.
Other project files (spec, design, logs) are cited by memory but are NOT memory.

| Tier | Repo location | Auto-memory | Purpose |
|------|--------------|-------------|---------|
| T0 | `{memory}/MEMORY.md`, `{memory}/MEMORY_INDEX.md` | Optional | Always-loaded identity + retrieval cues |
| T1 | `{memory}/<topic>.md` | Optional | Compiled domain knowledge (e.g., `gotchas.md`, `hardware.md`) |

Other project roots referenced by memory cues (not memory tiers):

| Root | Contains | Loading |
|------|----------|---------|
| `{spec}/`, `{design}/` | Behavioral spec, design docs | When working on a subsystem |
| `{dev_notes}/` | Session logs, plans, investigations | Debugging, resume |
| `{reference}/` | External comparisons, research | Via `/research` |

Files live in two places: the **repo** (always available, version-controlled) and
optionally a **platform auto-memory** (auto-loaded at session start on platforms that
support it, e.g., Claude Code's `~/.claude/projects/*/memory/`).

**If your platform has auto-memory** (AUTO-MEMORY MODE — Claude Code, etc.):
- Auto-memory is source of truth for **T0 files** (`MEMORY.md`, `MEMORY_INDEX.md`) and `feedback_*.md`
- Repo `{memory}/` is source of truth for **T1 files** (gotchas, topic knowledge, architecture)
- After updating: sync canonical → mirror (see §Canonical-Ownership Rule below)

**If your platform does NOT have auto-memory** (REPO-ONLY MODE — Cursor, Aider, manual, etc.):
- Repo `{memory}/` is the sole source of truth
- Load MEMORY.md manually at session start (paste, `.cursorrules` ref, `read:` config, etc.)

See `POST_INIT.md` Step 3b for choosing the right mode for your platform.

## Canonical-Ownership Rule (AUTO-MEMORY MODE)

When both copies exist, edits collide unless one side is canonical. This is THE
rule — not a suggestion:

| File class | Canonical home | Mirror |
|------------|---------------|--------|
| Identity (`MEMORY.md`, `MEMORY_INDEX.md`) | Auto-memory | Repo |
| User feedback (`feedback_*.md`) | Auto-memory | Repo |
| Domain T1 topic files (`hardware.md`, `api_patterns.md`, etc.) | Repo | Auto-memory |
| `lessons_learned.md`, `lessons_learned_promoted.md`, support docs such as `feedback_README.md` / `feedback_template.md` | Repo | Not synced |

After editing a canonical file, sync to the mirror immediately. See
`skill_templates/sync-memory/SKILL.md` for the project skill that runs this.

### Reference sync implementation

```bash
# $AUTO_MEM = path to platform auto-memory (or unset if no auto-memory)
# $REPO_MEM = repo memory dir (e.g. memory/)
sync_memory() {
  [ -z "$AUTO_MEM" ] && return 0   # no auto-memory → nothing to sync
  # Auto-canonical: identity + feedback files (auto → repo)
  cp "$AUTO_MEM/MEMORY.md"       "$REPO_MEM/MEMORY.md"       2>/dev/null
  cp "$AUTO_MEM/MEMORY_INDEX.md" "$REPO_MEM/MEMORY_INDEX.md" 2>/dev/null
  cp "$AUTO_MEM"/feedback_*.md   "$REPO_MEM/"                2>/dev/null
  # Repo-canonical: domain T1 (only push to auto if newer in repo)
  for f in "$REPO_MEM"/*.md; do
    [ -f "$f" ] || continue
    base=$(basename "$f")
    case "$base" in
      MEMORY.md|MEMORY_INDEX.md|feedback_*|lessons_learned*) ;;  # auto-canonical or not-synced
      *) [ "$f" -nt "$AUTO_MEM/$base" ] && cp "$f" "$AUTO_MEM/$base" ;;
    esac
  done
}
```

Run `sync_memory` after any T0/T1 edit. If your platform has no auto-memory, the
function no-ops — repo is the sole home.

## Creating Emergent T1 Files

T1 topic files are NOT pre-created. They emerge when the agent discovers knowledge that:
1. Is needed repeatedly across sessions
2. Is NOT obvious from the code itself
3. Is hard to rediscover (external system behavior, platform constraints, undocumented APIs)

### When to create

- You've looked up the same fact 2+ times across sessions
- You've hit the same gotcha pattern in a new area (→ gotchas.md entry, or new topic file if large)
- An external system interface has non-trivial behavior worth compiling

### How to create

1. Choose a descriptive name: `<topic>.md` (e.g., `hardware.md`, `api_patterns.md`)
2. Write the file to `{memory}/` (T1 is repo-canonical — see §Canonical-Ownership Rule)
3. Mirror to auto-memory if running in AUTO-MEMORY MODE
4. Add the file to MEMORY.md §Tier 1 Files table
5. Add retrieval cues to MEMORY_INDEX.md under the relevant topics

### Examples by project type

| Project type | Typical emergent T1 files |
|-------------|--------------------------|
| HW/embedded | `hardware.md`, `firmware_behavior.md` |
| Web app | `api_patterns.md`, `deployment_notes.md` |
| Data pipeline | `schema_knowledge.md`, `connector_quirks.md` |
| Library | `compatibility.md`, `api_decisions.md` |
| Protocol impl | `protocol_facts.md`, `interop_notes.md` |
| ML/AI | `training_notes.md`, `model_quirks.md` |

### When to split a T1 file

T1 files start small and accumulate. Without a split rule, they grow into
unfocused 2000-line dumps that the agent has to re-grep every session because
nothing inside them earns its location. Split when ANY of:

| Trigger | Why |
|---------|-----|
| File exceeds ~400 lines AND has 3+ distinct top-level sections | Past this, the agent loads the whole file to find one section. Split by section. |
| Two sections have NO cross-references between them in 3+ months | They're independent topics that landed in the same file by accident — split. |
| One section is loaded ~10× more than the others | Hot section earns its own file (cheaper context); cold sections move to a sibling. |
| A section exists only because "it didn't fit anywhere else" | This is the orphan signal — that section needs its own home or to be deleted. |

**How to split**: pick the natural seam, create the new T1 file, move the
content (don't copy — the original loses what was moved), update
`MEMORY_INDEX.md` retrieval cues to point at the new file, leave a one-line
breadcrumb in the original ("Memory layout for X moved to `x_layout.md`,
2026-04-15") so old session captain's-log references stay traceable.

**When NOT to split**:
- File is under ~200 lines — splitting just adds files without reducing load cost.
- Sections heavily cross-reference each other — split would cause both halves
  to be loaded together every time, defeating the purpose.
- A section is small but FREQUENTLY edited together with its neighbors — they
  belong together regardless of size.

## Creating Companion Root Files

Companion roots (`{spec}/`, `{dev_notes}/`, `{reference}/`) are not memory tiers —
they are project artifacts that memory *cites*. They emerge organically; register
them in MEMORY_INDEX.md when created so retrieval cues can find them.

**Spec / design files** — create when:
- You're explaining the same behavioral rule for the 3rd time → compile into a spec
- A subsystem has invariants that aren't obvious from code → write a design doc
- Multiple modules interact and the boundaries need documenting → architecture doc

Default dirs: `{spec}/` and `{design}/` (set during init).

**Reference files** — create during `/research` when comparing against an external
codebase or reference implementation.

Default dir: `{reference}/` (set during init).

Always register new files in MEMORY_INDEX.md under the relevant topic so future
sessions can find them.

## Knowledge Lifecycle

Knowledge flows through the system in stages:

**Forward flow** (discovery → operational knowledge):
1. **Discover** — find a fact during a session
2. **Log** — record in captains_log.md (T3: what happened)
3. **Extract** — stable fact → appropriate T1 file (reusable knowledge)
4. **Index** — update MEMORY_INDEX.md so future sessions find it
5. **Promote** — if it changes behavior → CLAUDE.md directive or skill update (via
   `/optimize-harness`, gated by the Promotion Pipeline below)

**Maintenance** (keep knowledge accurate):
6. **Update** — when a fact changes, rewrite the entry in-place (don't append)
7. **Retire** — when a fact is no longer true: remove from T1, remove from MEMORY_INDEX.md, note in captains_log.md why
8. **Audit** — `/lint-memory` checks for stale entries, orphan refs, contradictions

## Promotion Pipeline (Gate A + Gate B)

Step 5 above — promotion to a CLAUDE.md directive, hook, or skill pitfall — is
where the harness gains weight. Cheap to add a rule, expensive to maintain a
bloated rule set. This pipeline is owned by `/optimize-harness quick`. Run it at
session start (or after `/resume` flags new feedback). Most candidate insights
end up classified `[ALREADY REFLECTED]` or `[ONE-TIME FIX]` and never become
standing rules — that's the gates working as intended.

### Gate A — Fact-Check

Verify the claim against current code, recent captain's log, and reality:
- Is the file/function/symbol still there? (`/lint-memory` catches stale references.)
- Does the behavior the lesson describes still happen? Re-test if uncertain.
- Was this a one-time accident, or a repeating pattern across sessions?

If the claim cites a file/symbol that no longer exists → STALE. Update or discard.
If the claim was true at write-time but the code has changed → REWRITE the lesson
with the current state, then re-evaluate whether it still matters.

### Gate B — Effectiveness

Even a true fact is not worth promoting unless promotion would change behavior:
- "If I remove this lesson and a fresh agent starts tomorrow, does it repeat the
  mistake?" If NO → already prevented elsewhere → leave in T3, do not promote.
- "Is this preventable by an existing gate / hook / skill?" If YES → annotate
  `[ALREADY REFLECTED: <where>]`. Do not promote.
- "Is this a one-time fix, or a standing rule?" One-time fixes stay in captain's
  log. Standing rules earn promotion.

### After both gates pass — classify the layer

First by enforcement need (the Mechanic-vs-Data question from PRINCIPLES.md §15):
- **Critical** (violation = wasted work) → hook FIRST, then add a directive that
  references the hook's WHY. Written-only critical rules get ~80% compliance.
- **Recoverable** (violation = suboptimal) → directive only, accept the ~80%.

Then by content type:

| Type | Target |
|------|--------|
| Always/never rule | CLAUDE.md (brief; hook does enforcement) |
| How-to procedure | WORKFLOW.md or a skill |
| Bug prevention | gotchas.md |
| Platform/external behavior | T1 topic file (e.g. `hardware.md`, `api_patterns.md`) |
| Skill improvement | the skill's own pitfall table |
| Retrieval trigger | MEMORY_INDEX.md cue |

After promotion: cut the entry from `lessons_learned.md`, append to
`lessons_learned_promoted.md` with `**Status**: Promoted to <target>`.

## Memory Hooks

When portable memory-system runtime hooks are installed and real platform event
firing is proven, these hooks run automatically. Without runtime hooks, use the
resident rules, memory skills, and native git gate as the fallback.

| Hook | Trigger | What it does |
|------|---------|-------------|
| `memory_sync.mjs` | Every Edit/Write/ApplyPatch to memory paths | Syncs canonical→mirror; flags wrong-direction edits for commit-time integrity checks |
| `recall.mjs` | Prompt/edit path + compact reset | Emits sparse keyword hints from MEMORY_INDEX.md into context |
| `recall_on_error.mjs` | Real failed tool/shell event with known code | Emits a soft recall nudge only when memory/history already mentions the code |
| `pre_compact_save.mjs` | Proven compact-before event | Snapshots workflow state and dirty Markdown recovery pointers |

Portable runtime hooks live under `infra_templates/hook_runtime/` and are
installed via `harness-init.md §Step 6`. Claude Code `.cjs` hooks under
`hooks/claude-code/` are native/reference implementations; do not run both the
legacy Claude memory hooks and the portable runtime memory hooks in the same
target.

If recall fires but emits no hints: MEMORY_INDEX.md lacks backtick-wrapped
keywords (e.g., `` `DatabasePool` ``, `` `config.yaml` ``) under its topic sections —
add domain terms so the hook can match incoming prompt tokens.

## Memory Skills

| Skill | When | What |
|-------|------|------|
| `/sync-memory` | After any T0/T1 edit (AUTO-MEMORY MODE only) | Sync canonical→mirror for both sides |
| `/lint-memory` | Milestone close; memory grows beyond fixed T0/T1 files | Cross-ref integrity, orphans, staleness, mirror drift |
| `/consolidate-memory` | Feedback files accumulate (via `/optimize-harness` Q6 prompt) | Compile/promote/retire: feedback→cluster rules; gotcha semantic refactor |

`/consolidate-memory` is a subskill (NOT_FOR_USER_DIRECT_INVOCATION) — invoked by
`/optimize-harness quick` after its Q6 feedback-backlog prompt fires.

## Feedback File Lifecycle

Feedback files (auto-memory `feedback_<topic>.md`) capture user signals —
corrections ("don't do X"), confirmations ("yes that was right"), explicit asks
("remember Y"). They follow this path:

1. **Capture** — agent writes `feedback_<topic>.md` immediately on user signal.
   Include the verbatim user quote so future audits can read the source.
2. **Inventory** — add a one-line link from `MEMORY.md §Preferences` (or
   equivalent always-loaded section) so the file survives compaction.
3. **Promotion gate** — at next `/optimize-harness quick`, the file passes
   through Gate A + Gate B above.
4. **Promote or retire** —
   - Promoted: rule lands in CLAUDE.md / skill / hook. The feedback file STAYS
     as the source-of-record (verbatim user quote + incident context).
   - Retired (one-time fix): annotate the file as historical or archive.

**Why feedback files persist after promotion**: they are the "why" trail.
CLAUDE.md entries should be self-contained and short, so the verbatim quote and
incident context live in the feedback file. Future audit of "why does this rule
exist?" reads the feedback file, not CLAUDE.md.

If your platform runs in REPO-ONLY MODE, store feedback files under
`{memory}/feedback/` in the repo and follow the same lifecycle.
