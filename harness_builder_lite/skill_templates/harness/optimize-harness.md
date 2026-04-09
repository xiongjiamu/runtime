# Skill Template: optimize-harness
# Pattern: Maintenance
#
# PORTING INSTRUCTIONS:
# 1. Replace ALL {placeholder} variables with project-specific values
# 2. Adjust harness file paths for your project structure
# 3. Set appropriate CLAUDE.md line budget for your project (default: ~80 lines)
# 4. Add project-specific health checks
# 5. Save to .claude/commands/{name}.md
#
# This template is NOT ready to use as-is. It must be adapted.

---
description: "Self-optimize the dev harness. Quick: integrate lessons. Full: structural review."
---
# Optimize Harness — Self-Optimization

Integrate methodology lessons into operating documents. The harness evolves
with the project — insights that don't reach operating docs are dead knowledge.

## Arguments
$ARGUMENTS — Mode: "quick" (lesson integration) or "full" (structural review)

## Quick Mode — Lesson Integration

### Step 1: Read Lessons
Read `{dev_notes}/lessons_learned.md`. Identify unpromoted entries (Status: Active).

### Step 2: Fact-Check Each Lesson
For each active lesson:
- Is it still true? (check current code/behavior)
- Is it general enough? (applies beyond the specific incident)
- Is it actionable? (can be turned into a directive or hook)

### Step 3: Effectiveness Test
For each fact-checked lesson: **would adding this rule actually change behavior?**
- If the agent already follows this pattern → DON'T add (noise)
- If violations have occurred → ADD as directive or hook
- If critical (violation = wasted work) → ADD as hook, not just rule

### Step 4: Promote
- Directive → add to CLAUDE.md (keep it lean — ~{claude_md_line_budget} lines total)
- Procedure → update relevant skill
- Prevention → add to {memory}/gotchas.md
- Hook enforcement → update/create hook in .claude/hooks/workflow/
- Update lesson status to "Promoted to X"

### Step 4b: Index Freshness
Run `/lint-knowledge quick` (Checks 1-3: broken refs, orphans, staleness).
Auto-index any orphans found. This catches pages created by `/research` that weren't
indexed, or files deleted without updating the index. Unindexed pages are invisible
to future sessions — this is the catch-all for index drift between milestone closes.

## Full Mode — Structural Review (milestone close)

All of Quick mode, PLUS:

### Step 5: Harness Health Check
- CLAUDE.md: under ~{claude_md_line_budget} lines? Every directive still earns its token cost?
- Skills: all referenced paths exist? Commands valid? Count matches?
- Hooks: syntax check all .cjs files. Functional test.
- MEMORY.md: under 200 lines? MEMORY_INDEX.md retrieval index current?
- Cross-references: CLAUDE.md → WORKFLOW.md → skills all consistent?

### Step 6: Trim & Consolidate
- Merge redundant rules
- Delete rules that tests/hooks now enforce
- Move verbose detail to gate files (CLAUDE.md is an attention budget)

## Pitfalls
| Pitfall | Fix |
|---------|-----|
| Promoting lessons without fact-check | Step 2 is mandatory |
| Adding rules without effectiveness test | More rules != more compliance |
| Appending to CLAUDE.md without trimming | Token budget — every line costs |
