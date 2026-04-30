<!--
Skill Template: test-router
Pattern: Router

PORTING INSTRUCTIONS:
1. Replace ALL {placeholder} variables with project-specific values
2. Remove route entries for categories that don't exist
3. Define `smoke` and `all` based on which categories are configured
4. Add project-specific pitfalls from user interview
5. Rename to match your project's naming convention
6. Save to the selected native procedure directory.

This template is NOT ready to use as-is. It must be adapted.
-->

---
description: "Route /test commands to the correct test sub-skill."
---
# Test — Unified Test Router

Pure router. Routes to sub-skills that each map to one test category.

## Arguments
$ARGUMENTS — Required. One of:
- `unit` — local unit tests (→ `/test-unit`)
{- `integration [suite]` — target environment tests (→ `/test-integration`)}
{- `system [name]` — end-to-end tests (→ `/test-system`)}
{- `perf [type]` — performance benchmarks (→ `/test-perf`)}
{- `stress [mode]` — reliability tests (→ `/test-stress`)}
- `smoke` — quick pre-commit gate: unit {+ integration smoke — adjust to configured categories}
- `all` — full validation: runs every route below in order

If no argument or invalid argument: show this route table and ask.

## Routes
| Command | Routes To | Category |
|---------|-----------|----------|
| `/test unit` | `/test-unit` | Local unit tests |
{| `/test integration` | `/test-integration` | Target environment |}
{| `/test system` | `/test-system` | End-to-end |}
{| `/test perf` | `/test-perf` | Performance benchmarks |}
{| `/test stress` | `/test-stress` | Reliability |}

**`smoke`** runs: `/test-unit` {→ `/test-integration smoke`} (adjust to your categories)
**`all`** runs: every route above, in order listed

## Pitfalls
| Pitfall | Fix |
|---------|-----|
| Running `all` when only `unit` needed | Match scope to the change — `unit` for quick, `smoke` for pre-commit |
| Forgetting deployment before remote tests | Sub-skills must verify deployment first |
| Adding a test category without updating routes | Every sub-skill needs a route entry here |
| `smoke`/`all` definition stale after adding category | Update both when adding a route |
