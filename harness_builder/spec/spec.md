<!--
Starter Template: Behavioral Spec
Used by harness-init.md Step 2d when the project accepts a spec/ directory.

PORTING INSTRUCTIONS:
1. Replace ALL {placeholder} variables
2. Organize sections by subsystem/concern (NOT by code module)
3. Start thin — add sections as the project grows
4. This captures WHAT and WHY, never HOW (code handles HOW)

This template is NOT ready to use as-is. It must be adapted.
-->

# {project_name} — Behavioral Spec

Behavioral specification: what the system does and why, independent of implementation.
This is the source of truth for behavioral correctness.

## How to Use This Document

- **Before coding**: Read the relevant section. Understand the contract before implementing.
- **During review**: Check code against these specifications. Mismatches = bugs.
- **When updating**: A spec change requires evidence (test result, spec doc, observed behavior).
- **Coverage ratings**: Each API/behavior is rated A (verified), B (documented but unverified), C (inferred/unknown).

## Section Template

For each subsystem or concern, use this structure:

```markdown
## {Subsystem Name}

### Overview
{What this subsystem does and why it exists. One paragraph.}

### Key Concepts
| Term | Definition |
|------|-----------|
| {concept} | {what it means in this domain} |

### Contracts
{Behavioral guarantees this subsystem provides. Invariants. Pre/post conditions.}

### API Surface
| API | Rating | Behavior |
|-----|--------|----------|
| {function/endpoint} | {A/B/C} | {what it does, return values, error cases} |

### Invariants
{Rules that must ALWAYS hold. Cross-references to other sections.}
```

## Sections

{Create one section per subsystem/concern. Start with the most critical areas.
Don't aim for completeness at init — the spec grows with the project.}

### 1. {First Subsystem}

{Use the Section Template above}

---

## Rating System

| Rating | Meaning | Evidence |
|--------|---------|----------|
| A | Verified — behavior confirmed by test or production observation | Test name or observation reference |
| B | Documented — from spec, docs, or code reading but not verified | Source document |
| C | Inferred — educated guess, needs verification | Reasoning or assumption |

## Principles

1. **Behavior, not implementation**: Describe WHAT happens, not HOW the code does it.
   "Login rejects expired tokens with a 401 response" (good)
   vs "LoginHandler checks the exp field and throws AuthException" (bad — that's implementation).

2. **Contracts, not descriptions**: State guarantees and invariants, not code summaries.
   "After shutdown(), no further requests are accepted" (contract)
   vs "shutdown() closes the socket and joins the thread" (description).

3. **Evidence-based upgrades**: Moving B→A requires a test or production observation.
   Moving C→B requires a spec or authoritative source. Never upgrade on intuition.
