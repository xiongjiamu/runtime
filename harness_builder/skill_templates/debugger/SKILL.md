<!--
Skill Template: debugger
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
description: "Debug domain-specific test failures ({platform}). Use when a test hangs,
crashes, returns wrong results, or times out. Loads platform knowledge and spec
FIRST. For general research without a failure, use /research instead."
---
# Debugger — Domain-Specific Failure Investigation

Structured investigation for **{platform} test failures**. Loads domain-specific
knowledge first, then uses `/research` for deeper investigation.

## Arguments
$ARGUMENTS — Symptom: what failed, how (hang/crash/wrong result), which component

## Step 1: Load Domain Context (BEFORE anything else)

Create/update evidence file: `{investigations}/debug_<component>.md`
Record: symptom, component, timestamp. This file tracks theory → fix → result across escalation rounds.

Read the relevant T1 platform knowledge file from `{memory}/`:
```
Read: {memory}/{platform_knowledge_file}
```
Then load the relevant spec section:

| Symptom | Behavioral Spec Section |
|---------|---------------------|
{symptom_to_subsystem_map — fill from project's domain}
| {hang} | {spec}/sync.md, {spec}/dispatch.md |
| {crash} | {spec}/lifecycle.md, {spec}/invariants.md |
| {wrong result} | {spec}/execution.md, {spec}/memory.md |

## Step 2: Research
### 2a: Check prior investigation: `ls {investigations}/`
### 2b: Search gotchas by keyword (don't load wholesale)
### 2c: Use `/research` methodology for reference code investigation
### 2d: Compare our code against spec + reference patterns

## Step 3: Theorize (the gate — must be written before any code change)
"The failure is [SYMPTOM] because our code [VIOLATION], which violates
[INVARIANT] in [SPEC_SECTION]."

{If reference codebase exists:}
{"Reference handles this by [PATTERN] (seen in [FILE])."}

{If platform knowledge file exists:}
{"Platform knowledge §[SECTION] documents [CONSTRAINT]."}

**If you cannot fill in the required brackets (SYMPTOM, VIOLATION, INVARIANT, SPEC_SECTION) → back to Step 2.**

## Step 4: Fix (cite evidence in code comment)
Record fix attempt in evidence file before applying.

## Step 5: Verify (run the failing test + broader test suite; include perf if fix touches performance-critical code)
Record result in evidence file: pass/fail, what changed, any new observations.

## Step 6: Update Knowledge (gotchas, spec, promote evidence file)

After a successful fix, capture what you learned:

1. **Bug pattern → `{memory}/gotchas.md`**: If the bug could recur (wrong API usage,
   ordering constraint, platform quirk), add an entry with: symptom, root cause,
   prevention rule. One-time fixes (typo, wrong constant) go to `{memory}/gotchas_archive.md`.
2. **Platform behavior → T1 topic file**: Undocumented behavior discovered during
   debugging belongs in the relevant topic file (e.g., `{memory}/hardware.md`).
   Create the file if it doesn't exist; add to MEMORY.md §Tier 1 Files (write to
   MEMORY.md's canonical side — auto-memory in AUTO-MEMORY mode, `{memory}/` in
   REPO-ONLY) + MEMORY_INDEX.md.
3. **Spec correction → `{spec}/`**: If the fix revealed a spec error, correct the spec.
4. **Evidence file → promote or archive**: If `{investigations}/<topic>.md` contains
   reusable knowledge, extract it to gotchas or a T1 file. Archive the rest.
5. **Index**: Add retrieval cues to `MEMORY_INDEX.md` for any new entry (write to
   its canonical side — auto-memory in AUTO-MEMORY mode, `{memory}/` in REPO-ONLY).

Skip this step ONLY if the fix was trivial AND taught nothing new.

## Pitfalls
| Pitfall | Fix |
|---------|-----|
| Fixing without citing evidence | Step 3 gate: fill ALL brackets before coding |
| Skipping domain context load | Step 1 is mandatory — load BEFORE investigating |
| Theorizing before observing | Observe the failure first, then hypothesize |
| Not checking prior investigations | Step 2a: `ls {investigations}/` first |

## Escalation
- 1st fix fails → back to Step 1 with new data
- 2nd fix fails → add instrumentation to observe actual runtime behavior
- 3rd fix fails → STOP. Pair with user.
