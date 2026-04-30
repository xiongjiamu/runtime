<!--
Skill Template: research
Pattern: Investigation

PORTING INSTRUCTIONS:
1. Replace ALL {placeholder} variables with project-specific values
2. Remove sections marked "if applicable" that don't apply
3. Add project-specific pitfalls from user interview
4. Rename to match your project's naming convention
5. Save to the selected native procedure directory.

This template is NOT ready to use as-is. It must be adapted.
-->

---
description: "Structured investigation before acting. Use when you need to understand
how something works — reference/production code, spec, architecture, platform
behavior, external APIs — before implementing, debugging, or comparing. Covers: code
search, spec, architecture docs, design docs, platform knowledge, online docs.
NOT for routine code reading — for building understanding across multiple sources when
you don't yet know enough to act."
---
# Research — Structured Investigation

Build understanding before acting. This skill applies whenever you need to consult
multiple knowledge sources to answer a question before writing code.

## Arguments
$ARGUMENTS — What you need to understand and why

## When to Use
| Situation | Use This Skill |
|-----------|---------------|
| "How does reference/production code do X?" | YES |
| "Reference works but ours doesn't — why?" | YES |
| Entering unfamiliar subsystem | YES (Gate 5) |
| Need to understand spec before coding | YES |
| Routine code reading (one file, known location) | NO — just Read |
| Domain-specific test failure | NO — use /debugger (invokes this internally) |

## Step 1: Define the Question
Write a clear, specific question. Create/update evidence file:
`{investigations}/<topic>.md`
**If evidence file already exists for this topic**: READ IT FIRST.

## Step 2: Consult Knowledge Sources (in order of specificity)

### 2a: Behavioral Spec
{spec}/{relevant_section}.md — invariants, contracts, requirements.

### 2b: Architecture & Design Docs
{implementation}/ARCHITECTURE.md, {design}/<topic>.md

### 2c: Reference/Production Code (structured, not ad-hoc)
**Phase 1** — Narrow search (find symbols/files): use code search tool or grep, limit results
**Phase 2** — Drill into ONE symbol at a time: read the actual implementation
**Phase 3** — Follow the call chain, writing findings to evidence file after every 2-3 calls

{If code graph tool available (GitNexus, Sourcegraph, local RAG):
Phase 1: include_content=false, limit=3, max_symbols=5
Phase 2: include_content=true for ONE symbol at a time}

**Anti-pattern**: Broad search returning thousands of lines → context exhaustion
→ zero understanding. Narrow queries + incremental evidence writes = understanding.

### 2d: Platform Knowledge
Search gotchas/known-issues by keyword (don't load wholesale).
Read platform docs for relevant section (if HW/driver/deploy).

### 2e: External References
{API doc search tool}, web search — for firmware behavior, specs, etc.

## Step 3: Synthesize
Write answer in evidence file: finding + evidence chain + implications.

## Step 4: Persist & Index (MANDATORY for completed investigations)
If findings are valuable beyond this session, compile into a persistent page:
- Reference analysis → `{reference}/` (T4)
- New behavioral invariant → update existing spec (T2)
- Architectural insight → design doc (T2)

**After creating any new page, update MEMORY_INDEX.md** — add it to the relevant topic
section with the appropriate tier tag. An unindexed page is invisible to future sessions.
If your platform has auto-memory, sync auto-memory → repo after changes.

## Step 5: Handoff
Research complete. Proceed with implementation, debugging, or design.

## Escalation
- 2 code search queries with no useful results → refine search terms, try different entry point
- Evidence file growing but question not converging → re-read Step 1 question, is it too broad?
- 3rd source consulted with no answer → STOP. Present partial findings to user, ask for direction.

## Pitfalls
| Pitfall | Fix |
|---------|-----|
| Broad search dump (thousands of lines) | Phase 1: `include_content=false`. One symbol at a time. |
| Not saving findings between calls | Write to evidence file after every 2-3 tool calls |
| Skipping spec | Step 2a is first — spec often has the answer |
| Loading large knowledge files wholesale | Search by keyword, never load 700+ lines |
| Research without a clear question | Step 1 requires writing the specific question first |
