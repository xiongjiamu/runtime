<!--
Skill Template: review
Pattern: Procedure

PORTING INSTRUCTIONS:
1. Replace ALL {placeholder} variables with project-specific values
2. Ask: "Does your project follow a specific code review standard?"
   - If yes (link or file): set {review_standard_link_or_path} and keep the reference line
   - If no: remove the {review_standard_link_or_path} lines; Google's practices remain as baseline
3. Adapt the +2 external review invocation for your platform/tools
4. Add project-specific review criteria and pitfalls
5. If using a native git gate, adapt Step 6a helper paths so review evidence
   stamps the same workflow state file that the gate reads.
6. If content-addressed proofs are enabled, replace `{native_proof_helper}` with
   the selected native proof helper path; otherwise remove Step 6b.
7. Rename to match your project's naming convention
8. Save to the selected native procedure directory.

This template is NOT ready to use as-is. It must be adapted.
-->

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

## Step 0: Capture Scope (required if proofs are enabled)

If your project uses content-addressed proofs (see
`design_notes/content_addressed_proofs.md`), capture the tree the review will
verify BEFORE inspecting anything:

```bash
STAGED_TREE=$(git write-tree)
HEAD_SHA=$(git rev-parse HEAD 2>/dev/null || echo none)
```

For `recent`: HARD STOP if both staged AND (unstaged OR untracked) are non-empty.
The proof would over-claim if the reviewer saw both but the proof keys only the
staged tree. Tell the user: stage everything you want reviewed (or stash), then
rerun.

For `commit <SHA>`: pass an explicit `treeSha = git rev-parse <SHA>^{tree}`
to the proof writer. Don't default to the staged tree — the reviewer is
inspecting the commit's tree, not the index.

Skip this step if proofs aren't in use; the rest of the skill still works.

## Step 1: Determine Scope and Load Context
Determine what's under review:
- `recent` → staged tree (`git diff --cached`). Do NOT include unstaged unless
  the user explicitly asks for working-tree review (which emits no proof).
- `milestone M{N}` → `git diff <milestone_tag>..HEAD` (resolve tag from git tags or `{dev_notes}/session_state.md`)
- `design {path}` → read the design document
- `perf {analysis}` → read the perf analysis file

Load domain context BEFORE reviewing:
- `{spec}/` — relevant spec sections for changed subsystems
- `{implementation}/ARCHITECTURE.md` — if changes cross module boundaries
- `{design}/` — relevant design docs if changes touch a subsystem with design constraints

## Step 2: +1 Self-Review (in-context audit by the author)

**ULTRATHINK before producing findings.** The +1 is performed by the agent
that wrote the code, with full session context loaded — domain knowledge,
prior-session lessons, cross-file invariants held in working memory. This is
the ONLY pass with that context. The +2 reviewer (Step 3) reads the same
files but starts fresh.

Slow down. Trace the change end-to-end. Hold the relevant invariants in mind.
Audit against the dimensions in `agents/reviewer.md`:

- **Correctness**: Logic errors, off-by-one, missing edge cases
- **Consistency**: Naming conventions, code style, API contracts
- **Architecture & Design**: Code follows architecture boundaries? Design doc
  invariants respected? No undocumented deviations from design decisions?
- **Test coverage**: New behavior has tests? Existing tests still valid?
- **Spec compliance**: Code matches spec? Invariants preserved?
- **Dead code**: Unused imports, unreachable branches, stale comments

Be honest — find real issues, not cosmetics. The +1 is NOT a rubber stamp.
Issues that require project context (cross-file consistency, domain invariants
the in-session agent has been holding) get caught here or not at all.

Output: list of +1 findings with severity and `file:line` references.

## Step 3: +2 External Review (clean-context, MANDATORY)

The +1 (Step 2) is the author with full context. The +2 MUST be an
independent reviewer — different model, different tool, or at minimum a
fresh subagent with no conversation history.

**Why "clean context" matters**: the author cannot objectively review their
own work even with extra rigor. Same context = same blind spots. The +2 is
specifically there to catch what the +1's accumulated context made invisible.

<!-- SETUP AGENT: Invoke external reviewer — adapt per platform. Keep only the
     bullet that matches your setup; delete the rest. -->
- External CLI (e.g. a separate AI reviewer tool): pipe the diff or point at file paths; capture verdict + findings
- Human: present diff + +1 findings
- Other AI: API call with reviewer prompt

**Fallback (no external tool available)**: Spawn a fresh subagent (Agent tool)
with:
- `agents/reviewer.md` as its role definition (all review dimensions)
- File paths to review (subagent reads them directly with fresh eyes)
- Domain context from Step 1

**Do NOT pass your +1 findings to the subagent** — let it form independent
opinions. Merging happens in Step 4. Same-context self-review is not a real +2.

External reviewer receives:
1. Files under review (paths — let it read directly, don't pipe filtered text)
2. Domain context from Step 1

## Step 4: Triage (combine +1 and +2)
Merge findings from both passes. For each:
- **Fix now**: Bug severity, finding is correct
- **Fix later**: Design severity, valid but not urgent — file a follow-up note
- **Disagree**: Finding is incorrect — explain with evidence
- **Acknowledge**: Noted, not worth changing — explain tradeoff

Auto-fix clear findings (bugs, consistency errors). Pause for high-risk,
ambiguous, or architectural decisions that need user input.

Record review evidence in files or a durable transcript pointer. If this
review is clean after triage, you will use those evidence pointers in Step 6a.
Suggested repo-local evidence paths:

```bash
mkdir -p "{dev_notes}/review_evidence"
SELF_REVIEW_EVIDENCE="{dev_notes}/review_evidence/self-review-$(date -u +%Y%m%dT%H%M%SZ).md"
EXTERNAL_REVIEW_EVIDENCE="{dev_notes}/review_evidence/external-review-$(date -u +%Y%m%dT%H%M%SZ).md"
# Write concise +1 and +2 clean-verdict summaries to those files, or replace
# these variables with external tool/job URLs if review evidence lives outside repo.
```

## Step 5: Fix and Re-Review (multi-round, with circuit breaker)

After fixes touch source files, re-run any affected tests, then re-run Steps
2 + 3 on the new diff. Loop until:

- **0 new findings**, OR
- **5 rounds complete** — STOP looping and step back

**5-round circuit breaker — required**

If review has not converged by round 5, continued surface-fix rounds are a
signal that the change has a fundamental problem the review is exposing one
symptom at a time. Step back and ask:

- Is the **design** wrong? (e.g., observation-based enforcement that can never
  be made tight — switch to a structural fix instead of patching one bypass
  after another)
- Is the **scope** wrong? (the commit conflates two changes; split it)
- Is the **abstraction** wrong? (each fix forces the next — refactor the seam)

Write a one-paragraph diagnosis to `design_notes/<topic>_review_loop.md`
covering: what each round found, the pattern across them, the suspected root
cause, and the proposed structural fix. Then either (a) land the partial
fixes as-is and open a follow-up plan for the structural change, or (b)
revert and restart with the new design. Both are valid; what's NOT valid is
a 6th round of "one more patch."

(See `PRINCIPLES.md §15` for the underlying Mechanic / Data / State pattern —
loops that patch the wrong layer are the classic symptom.)

## Step 6a: Mark Native Review Evidence (if native git gate is adopted)

If the project uses the platform-neutral native git gate from
`infra_templates/native_git_gate/`, a clean `/review` must stamp BOTH self-review
and external-review provenance. The gate requires distinct reviewer identities;
a single actor cannot satisfy both fields.

After Steps 2-5 converge cleanly, stamp external review only if the separate
review actually happened and the evidence file/URL is the real reviewer result.
If you cannot obtain a separate reviewer, human review, external tool report, or
CI review, stop and report `external review unavailable`; do not create a
placeholder evidence file and do not run the external marker.

```bash
REVIEW_SCOPE=$("{native_helper_dir}/pre-commit" --print-review-scope)

WORKFLOW_STATE_PATH="{workflow_state_path}" \
  node "{native_helper_dir}/mark-review-pass.cjs" self \
    --reviewer "{self_reviewer_id}" \
    --evidence "$SELF_REVIEW_EVIDENCE"

WORKFLOW_STATE_PATH="{workflow_state_path}" \
  node "{native_helper_dir}/mark-review-pass.cjs" external \
    --reviewer "{external_reviewer_id}" \
    --source "{external_review_source}" \
    --evidence "$EXTERNAL_REVIEW_EVIDENCE" \
    --tree "$REVIEW_SCOPE" \
    --verdict clean
```

If the evidence paths are repo-local files, stage the evidence files and
`{workflow_state_path}` before running the commit gate. The native gate validates
the staged/index versions of state and evidence, not unstaged worktree copies:

```bash
git add "{workflow_state_path}" "$SELF_REVIEW_EVIDENCE" "$EXTERNAL_REVIEW_EVIDENCE"
```

Porting notes:
- `{self_reviewer_id}` should identify the authoring agent/session.
- `{external_reviewer_id}` must identify the fresh subagent, external model,
  external tool, or human reviewer. It must differ from `{self_reviewer_id}`.
- Do not use generic placeholders such as `fresh-independent-reviewer` unless
  that is the actual configured reviewer identity. Use the real reviewer/tool
  name or human identity recorded in the evidence.
- `{external_review_source}` must be one of `human`, `external-tool`,
  `fresh-agent`, or `ci-review`.
- Use `external-tool` only for a real separate review tool invocation. The
  evidence must be a report URL or a repo-local evidence file that records tool
  command/run metadata. Do not label the authoring agent's own `git diff`,
  `npm test`, lint, or same-context analysis as `external-tool`.
- External review marking requires an explicit `--verdict clean`; omission is
  not equivalent to a clean review.
- External review marking requires the staged review scope from the configured
  `pre-commit --print-review-scope` wrapper; the commit gate rejects +2 evidence
  when the current staged verification-relevant file contents differ from the
  reviewed scope.
- Do not stamp external review if the only result is same-context, fallback,
  limited, unavailable, or "no separate reviewer available." Leave
  `review_pending=true` and report the limitation instead.
- Do not stamp external review from setup-agent output, benchmark-mode
  confirmation, or an operator's default "yes" confirmation. Those may document
  test flow, but they are not independent +2 review artifacts.
- The external evidence file body must not contain weak-provenance disclaimers
  such as "no separate reviewer", "fallback", "limited", or "unavailable".
- If evidence is a path-like string, the helper requires the file to exist.
- If evidence is repo-local, the commit gate requires that evidence file to be
  present in the staged commit/index; unstaged review logs do not satisfy +1/+2.
- If the platform has an equivalent native review marker, use it instead, but
  it must write `last_self_review*`, `last_external_review*`,
  `last_external_review_source`, `last_external_review_verdict`, and
  `last_external_review_tree` fields, or the commit gate must be adapted to an
  equivalent proof shape.

Skip this step only when the project uses a different authoritative review
proof system and the commit gate has been adapted to that system.

## Step 6b: Mint Proof (if proofs enabled)

On a clean verdict (0 findings or only acknowledged ones), if your project
uses content-addressed proofs (`design_notes/content_addressed_proofs.md`):

```bash
node "{native_proof_helper}" write review '<evidence-json>' \
  [--tree <explicit-tree-sha>]
```

- For `recent`: the writer defaults to `git write-tree` (the tree captured in
  Step 0). Confirm the staged tree hasn't changed since Step 0; if it has,
  re-run /review on the new tree.
- For `commit <SHA>`: pass `--tree $(git rev-parse <SHA>^{tree})` — never
  default to the staged tree when reviewing a different tree.

Verify the proof file exists at the selected native proof directory before
reporting "clean". Silent emission failure = blocked commit gate.

Skip this step if proofs aren't in use.

## Pitfalls
| Pitfall | Fix |
|---------|-----|
| Skipping +2 external review | +1 catches what context loaded; +2 catches what context masked. Both required. |
| Same-context "+2" (author re-reviews under different prompt) | Same blind spots. Use a separate model, tool, or fresh subagent. |
| Stamping a "limited" or unavailable +2 review | Do not stamp it. Record the limitation in the report and keep review pending. |
| Stopping after one round | Multi-round is default — fix and re-review |
| Round 6+ patching | Stop. Diagnose at design/scope/abstraction layer. Write to `design_notes/`. |
| Reviewing without domain context | Step 1: load spec and architecture FIRST |
| Subagent without review criteria | Always pass `agents/reviewer.md` to subagent |
| Minting proof for a tree the reviewer didn't actually inspect | Step 0 + Step 6: explicit tree binding for non-`recent` modes. |
