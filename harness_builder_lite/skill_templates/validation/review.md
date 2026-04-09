# Skill Template: review
# Pattern: Procedure
#
# PORTING INSTRUCTIONS:
# 1. Replace ALL {placeholder} variables with project-specific values
# 2. Ask: "Does your project follow a specific code review standard?"
#    - If yes (link or file): set {review_standard_link_or_path} and keep the reference line
#    - If no: remove the {review_standard_link_or_path} lines; Google's practices remain as baseline
# 3. Adapt the +2 external review invocation for your platform/tools
# 4. Add project-specific review criteria and pitfalls
# 5. Rename to match your project's naming convention
# 6. Save to .claude/commands/{name}.md
#
# This template is NOT ready to use as-is. It must be adapted.

---
description: "Mandatory code review. +1 self-review, +2 external (any AI reviewer or human). Multi-round until clean."
---
# Review — Code Review Protocol

Structured code review following Google's engineering practices for code review.
Mandatory +1 (self) and +2 (external) passes.
Multi-round: fix findings, re-review, loop until 0 new findings or 5 rounds.

{If project has a review standard, reference it here:}
{Review standard: {review_standard_link_or_path}}

## Arguments
$ARGUMENTS — Scope: "recent" (uncommitted changes), "milestone M{N}", "design {path}", "perf {analysis}"

## Step 1: Determine Scope and Load Context
Determine what's under review:
- `recent` → `git diff HEAD` (uncommitted changes)
- `milestone M{N}` → `git diff <milestone_tag>..HEAD` (resolve tag from git tags or `{dev_notes}/session_state.md`)
- `design {path}` → read the design document
- `perf {analysis}` → read the perf analysis file

Load domain context BEFORE reviewing:
- `{spec}/` — relevant spec sections for changed subsystems
- `{implementation}/ARCHITECTURE.md` — if changes cross module boundaries
- `{design}/` — relevant design docs if changes touch a subsystem with design constraints

## Step 2: +1 Self-Review (Subagent — MANDATORY)

**The main agent wrote the code. It CANNOT objectively review its own work.**
Spawn a subagent (Agent tool) with:
- Fresh context (no conversation history bias)
- The review criteria from `agents/reviewer.md`
- Project review standard (if one exists — see header)
- The files under review
- Domain context loaded in Step 1

Review categories:
- **Correctness**: Logic errors, off-by-one, missing edge cases
- **Consistency**: Naming conventions, code style, API contracts
- **Architecture & Design**: Code follows architecture boundaries? Design doc invariants respected? No undocumented deviations from design decisions?
- **Test coverage**: New behavior has tests? Existing tests still valid?
- **Spec**: Code matches spec? Invariants preserved?
- **Dead code**: Unused imports, unreachable branches, stale comments

Task: produce findings table with severity and file:line references.

## Step 3: +2 External Review

{Invoke external reviewer — adapt per platform:}
{- Codex CLI: codex review --uncommitted (or --commit <SHA>)}
{- Gemini CLI: gemini -p "review..."}
{- Human: present diff + +1 findings}
{- Other AI: API call with reviewer prompt}

**Fallback (no external tool available)**: Spawn a SECOND subagent with
`agents/reviewer.md` role. This is weaker than a different model but still
provides independent context. The +1 subagent's findings should be included
as cross-validation input.

External reviewer receives:
1. Files under review (paths — let it read directly)
2. Domain context from Step 1
3. +1 findings (for cross-validation)

## Step 4: Triage
For each finding across +1 and +2:
- **Fix now**: Correctness, consistency, test coverage issues
- **Defer**: Style issues in unchanged code
- **Disagree**: Explain why, document rationale

## Step 5: Re-Review (multi-round)
After fixes: re-review changed files. Loop until:
- 0 new findings, OR
- 5 rounds complete

**Multi-round is the DEFAULT.** Never stop after one round.

## Pitfalls
| Pitfall | Fix |
|---------|-----|
| Skipping +2 external review | +1 catches ~60%, +2 catches ~20% more |
| Stopping after one round | Multi-round is default — fix and re-review |
| Reviewing without domain context | Step 1: load spec and architecture FIRST |
| Subagent without review criteria | Always pass agents/reviewer.md to subagent |
