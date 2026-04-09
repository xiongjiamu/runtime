---
description: "Structured investigation before editing runtime code."
---
# Research — Structured Investigation

Build understanding before acting.

## Arguments
$ARGUMENTS — The runtime question you need to answer and why it matters

## When to Use
| Situation | Use This Skill |
|-----------|---------------|
| Refactoring an unfamiliar runtime subsystem | YES |
| A fix attempt failed | YES |
| Need to understand stream behavior before splitting responsibilities | YES |
| Reading one known file for a small edit | NO |

## Step 1: Define the Question

Write a precise question and create `investigations/<topic>.md`. If a matching evidence file already exists, read it first.

## Step 2: Consult Sources

### 2a: Runtime Code and Tests
- Read the relevant code in `src/runtime/`
- Read nearby tests in `tests/ut/runtime/`

### 2b: Architecture and Design
- `src/runtime/ARCHITECTURE.md`
- `design/decisions.md`

### 2c: Existing Knowledge
- Search `memory/gotchas.md`
- Search `dev_notes/captains_log.md` for earlier attempts if relevant

### 2d: External or Adjacent References
- Read adjacent callers under `src/acl/`, `src/dfx/`, or `src/mmpa/` when contracts matter
- Use external docs only when local evidence is insufficient

## Step 3: Synthesize

Write findings, evidence chain, and implications in the investigation file.

## Step 4: Persist & Index

If the result matters beyond one session:
- move structural knowledge into `design/decisions.md` or `src/runtime/ARCHITECTURE.md`
- add the new investigation file to `memory/MEMORY_INDEX.md`

## Pitfalls
| Pitfall | Fix |
|---------|-----|
| Broad code search with no question | Define the question first |
| Failing to write findings down | Update `investigations/<topic>.md` as you go |
| Skipping tests while researching behavior | Runtime tests are part of the evidence set |
