---
description: "Sync improvements between this repo's harness and harness_builder_lite."
---
# Extract Harness — Export & Regenerate

Synchronize methodology between this repo and `harness_builder_lite/`.

## Arguments
$ARGUMENTS — `extract`, `init`, or `full`

## Extract Mode
1. Compare `.claude/commands/`, `CLAUDE.md`, `WORKFLOW.md`, and memory docs against `harness_builder_lite/`
2. Identify reusable improvements
3. Update templates while preserving placeholders and portability

## Init Mode
1. Re-read `harness_builder_lite/harness-init.md`
2. Compare the current harness against the template expectations
3. Present inward adoption ideas before changing anything

## Full Mode
Run Extract then Init.

## Pitfalls
| Pitfall | Fix |
|---------|-----|
| Baking repo-specific paths into templates | Preserve placeholders in the builder |
| Auto-adopting inward changes | Review them explicitly first |
