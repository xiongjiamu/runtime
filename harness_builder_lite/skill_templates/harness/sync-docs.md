# Skill Template: sync-docs
# Pattern: Maintenance
#
# PORTING INSTRUCTIONS:
# 1. Replace ALL {placeholder} variables with project-specific values
# 2. Adjust document layers to match your PROJECT.md taxonomy
# 3. Remove layers that don't apply to your project
# 4. Add project-specific consistency checks
# 5. Save to .claude/commands/{name}.md
#
# This template is NOT ready to use as-is. It must be adapted.

---
description: "Document consistency check. Propagate code changes to all document layers."
---
# Sync Docs — Document Consistency

Check and fix consistency across all document layers defined in PROJECT.md §Document Taxonomy.

## Arguments
$ARGUMENTS — Mode: "full" (all layers), "sweep" (quick consistency check), "{layer}" (specific layer)

## Step 1: Establish Truth Baseline
Read current code state:
- Test counts: count test files in `{test_dir}/`, or read `{test_dir}/TEST_PLAN.md` §Test Inventory
- Milestone status: `{dev_notes}/session_state.md`
- Build status: latest build output

## Step 2: Check Each Layer
For each layer in PROJECT.md §Document Taxonomy:

| Layer | Check |
|-------|-------|
| Specification | Spec matches current behavior. Coverage ratings current. |
| Implementation | ARCHITECTURE.md metrics match. Design docs match code. |
| Knowledge | Delegate to `/lint-knowledge quick` — cross-refs, orphans, staleness. |
| Narrative | Session state matches. Captain's log current session recorded. |

## Step 3: Fix Inconsistencies
For each inconsistency found:
1. Identify the authoritative source (usually code or test results)
2. Update the stale document to match
3. Verify cross-references still valid

## Step 4: Report
Summary: what was checked, what was updated, what was already consistent.

## Pitfalls
| Pitfall | Fix |
|---------|-----|
| Updating without reading | Read the whole document first — Update = Rewrite |
| Trusting doc over code | Code and tests are authoritative |
