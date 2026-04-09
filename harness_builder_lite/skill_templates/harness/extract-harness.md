# Skill Template: extract-harness
# Pattern: Maintenance
#
# PORTING INSTRUCTIONS:
# 1. Replace ALL {placeholder} variables with project-specific values
# 2. Set harness_builder path for your project structure
# 3. Adjust template inventory to match your skill set
# 4. Save to .claude/commands/{name}.md
#
# This template is NOT ready to use as-is. It must be adapted.

---
description: "Export portable harness + update harness-init. Makes methodology shareable."
---
# Extract Harness — Export & Regenerate

Synchronize methodology between the current project's harness and the portable
harness_builder package. Bidirectional: outward (improve templates) and inward
(adopt practices from templates).

## Arguments
$ARGUMENTS — Mode: "extract" (current -> templates), "init" (templates -> current), "full" (both)

## Extract Mode (outward)
1. Compare current skills in `.claude/commands/` against templates in `{harness_builder}/skill_templates/`
2. Identify methodology improvements in current skills not in templates
3. Update templates with improvements (keep {placeholders})
4. Update `{harness_builder}/harness-init.md` if new patterns emerged

## Init Mode (inward)
1. Read `{harness_builder}/harness-init.md` for methodology not yet adopted
2. Present findings to user (NEVER auto-promote inward)
3. User decides what to adopt

## Full Mode
Extract then Init. Used at milestone close.

## Pitfalls
| Pitfall | Fix |
|---------|-----|
| Auto-promoting inward findings | Always ask user — they have cross-project context |
| Forgetting to keep {placeholders} | Templates must stay portable |
