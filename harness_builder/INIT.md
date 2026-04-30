# Harness Init Operator Guide

Use this file as the setup entrypoint.

`INIT.md` exists to make harness unfolding as automatic and repeatable as
possible while preserving the human confirmation points that keep setup from
drifting. It uses `README.md` as orientation, then routes the setup agent
through `harness-init.md` and `POST_INIT.md` without improvising.

## Core Rule

The setup agent must follow the exact prompt blocks and step boundaries in this
file, `harness-init.md`, and `POST_INIT.md`.

Do not replace these files with a custom plan. Reason only to execute the
current step, verify its outcome, and report blockers. Do not skip, merge,
reorder, or summarize away steps.

## Verbatim Prompt Rule

Every fenced prompt block in this file is canonical. When the operator gives a
prepared prompt to the setup agent, copy it word for word and line for line.
Prompt blocks are fenced `text` blocks introduced as operator prompts,
confirmation text, benchmark-mode confirmation text, or correction text. Shell
command examples are commands, not setup-agent prompts.

Do not paraphrase it. Do not reorder lines. Do not add new requirements inside
the prompt. Do not remove requirements that seem redundant. Do not convert it
into a shorter plan.

Do not wrap the prepared prompt with extra setup instructions in the same
message. Any explanation or status note must be outside the prompt boundary and
must not change what the setup agent is being asked to execute.

The only allowed edit is builder-path substitution:

- If the builder directory is literally `harness_builder/`, copy the prompt
  exactly as written. The setup agent must resolve that relative path from the
  target project cwd. If `<target-cwd>/harness_builder/` exists, it is the only
  valid builder source for that run.
- If the builder is at a different path, replace only the literal
  `harness_builder/` prefix with the actual builder path, preserving every
  other word, line, and number.
- If any other prompt change seems necessary, stop and ask the operator instead
  of improvising.

Interview answers are not prompt rewrites. The setup agent may ask interview
questions from `harness-init.md` normally, and the operator may answer them
normally.

If the user says "run INIT.md", "start setup", or similar instead of pasting the
prepared prompt, the setup agent must not infer a shorter setup task. It must
read this file, identify the next prepared prompt block, show that exact block
to the operator if needed, and ask for confirmation before executing it.

## Roles

| Role | Responsibility |
|------|----------------|
| Operator | Provides the builder path, answers interview questions, confirms init and post-init run boundaries. |
| Setup agent | Reads this file, runs each exact prompt/step, edits files, verifies outcomes, stops only at required boundaries or failures. |
| Reviewer/tester | Later verifies the unfolded harness with tests and benchmark scenarios. |

## Confirmation Rule

The setup agent must stop for operator confirmation:

- before initial setup starts
- after `harness-init.md` completes
- before starting the `POST_INIT.md` sequence
- before destructive final cleanup, with exact absolute paths named, unless the
  operator has already granted that exact cleanup approval separately. The setup
  agent must request this in chat before running a destructive command; writing
  the path only to a progress file is not an approval request.

The only exception is interview questions inside `harness-init.md`: the agent
may ask those normally and proceed after the operator answers each question.

For automated benchmark testing only, the operator may say:

```text
Benchmark mode: assume yes/default for each non-destructive confirmation, but
still record each confirmation point and the default answer used.
```

In benchmark mode, the agent still must not skip verification or final reports.

Initial setup confirmation text:

```text
Initial setup confirmed. Run harness-init.md exactly as directed by INIT.md.
```

The setup agent may ask for this confirmation only after it has printed the
pre-write isolation report required by Step 1:

- target project cwd
- target git root
- builder path
- whether the target git root is intentionally a builder-maintenance repo

If those four facts have not been printed, the operator must not confirm setup.

## Step 0: Make The Builder Available

Preferred: keep the builder outside the target repo and point the setup agent at
that path.

```bash
cp -r harness_builder/ /tmp/harness_builder/
```

Temporary in-repo copy is allowed when the setup agent needs local access:

```bash
cp -r harness_builder/ /path/to/your/project/harness_builder/
```

If copied into the target repo, `harness_builder/` is setup input only. Do not
remove it during `harness-init.md`; `POST_INIT.md` may still need templates,
manifests, or guides. Remove it during final `POST_INIT.md` cleanup unless the
target repo intentionally maintains the builder.

## Step 1: Start Initial Setup

Operator gives the setup agent this exact prompt. Apply the Verbatim Prompt Rule:
copy the block exactly unless replacing only the `harness_builder/` path prefix
with the actual builder path.

```text
Read harness_builder/README.md, harness_builder/INIT.md, and harness_builder/harness-init.md.
Set up the dev harness for this project by following INIT.md exactly.

Important requirements:
0. Before writing any file, print and verify the target project cwd, target git root, and builder path. Resolve `harness_builder/` relative to the target project cwd; do not search or use a source-repository builder when the target contains its own copied `harness_builder/`. Stop if the target git root is the harness-builder repository itself unless this repo is intentionally maintaining the builder.
1. First read harness_builder/infra_templates/platform_surfaces.md and identify this agent client/runtime's native surfaces. Platform means the agent runtime that reads repo files and commands, not the model/API provider. For example, OpenCode using a Codex/OpenAI-compatible API is still OpenCode and must unfold into OpenCode surfaces.
2. Adapt the harness to this platform's native structure, not just the portable template layout.
3. Before writing into an existing native agent surface such as .codex/, .opencode/, .claude/, AGENTS.md, CLAUDE.md, opencode.json, settings.json, or an existing git hook path, inventory the existing files and present a collision plan. The inventory must classify each native root as missing, directory, file, symlink, other, and writable/read-only; a zero-byte file named `.codex`, `.opencode`, or `.claude` is not an empty native directory. Extend, merge, chain, or rename; do not overwrite, delete, or rewrite existing project/agent files without explicit operator approval. Never ask the operator to delete the selected native root just because it already exists. If the root is a writable directory with no live harness files and no target-file collisions, preserve unrelated files byte-for-byte and create new harness-owned subpaths directly. If target-file collisions exist, stage harness files in a repo-local sibling directory named by appending `_staging` to the native folder name (for example, `.codex_staging/`, `.opencode_staging/`, `.claude_staging/`), then merge individual files into the native root yourself after collision review. If the selected native root is not a directory, or if the selected native root or `.git/config` is mounted/read-only inside the setup agent runtime, do not continue as if staging is native. Stop at a host-finalization boundary with exact commands for the operator to run outside the restricted runtime, then rerun verification after finalization.
4. Port only the needed harness files into this project. Treat harness_builder/ as temporary setup input during init/post-init, then remove it and builder/template provenance during final POST_INIT.md cleanup unless this repo is intentionally maintaining the builder itself.
5. Do not stop at "files created". Finish through harness-init.md verification and state explicitly what is still non-native or incomplete, if anything.
6. If any part cannot be made native during init, say so clearly instead of silently preserving the portable default.
7. You must explicitly ask the user to choose the workflow cycle: lite or full, and adapt WORKFLOW.md accordingly.
8. Stop for user confirmation at INIT.md confirmation points. For interview questions inside harness-init.md, ask the question and proceed after the user answers. During POST_INIT, ask for one sequence confirmation at the start and then continue step by step unless a step fails, a decision is ambiguous, or destructive cleanup lacks explicit exact-path approval.
```

Before executing `harness-init.md`, the setup agent must first print the
pre-write isolation report, then ask the operator to confirm with this exact
text:

```text
Initial setup confirmed. Run harness-init.md exactly as directed by INIT.md.
```

Expected setup-agent behavior:

1. Read `README.md` for builder orientation.
2. Read `INIT.md`.
3. Read `harness-init.md`.
4. Read `infra_templates/platform_surfaces.md`.
5. Verify and report:
   - target project cwd
   - target git root
   - builder path
   - whether the builder path is under the target project cwd when the prompt
     used relative `harness_builder/`
   - whether the target git root is intentionally a builder-maintenance repo
6. Ask the Step 0/1 confirmation and project interview questions.
7. Create or update an early progress record in the target repo, such as
   `dev_notes/setup_confirmations.md`, before substantial setup edits. If the
   agent stalls, this file should show the last completed confirmation point.
8. Before every write batch, re-check the current working directory and git
   root. Do not rely on the initial isolation proof. If the editing tool cannot
   target the intended project cwd explicitly, stop instead of patching relative
   paths from an unknown cwd. A valid write batch report must name:
   - target cwd
   - target git root
   - files about to be changed
   - whether all paths are under the target git root
9. Execute `harness-init.md` in order.
10. Run `harness-init.md` verification.
11. Stop and report:
   - files created or adapted
   - selected platform surfaces
   - selected workflow cycle
   - selected memory mode
   - tests/checks run
   - incomplete or non-native surfaces

## Step 2: Operator Answers Interview Questions

During `harness-init.md`, the setup agent interviews the operator. The agent may
propose defaults from repo scans, but the operator decides.

The setup agent must explicitly ask and record:

| Topic | Required Decision |
|-------|-------------------|
| Platform | Primary target agent/platform. |
| Project basics | Name, description, language, source directory, test command. |
| Memory | Memory directory and memory mode assumptions. |
| Workflow cycle | `lite` or `full`. |
| Review isolation | Human, external tool, fresh subagent, CI review, or explicit limitation. |
| Optional skills | Which interview-driven skills are actually needed. |

If the agent does not ask for `lite` or `full`, init is incomplete. Operator
must stop it and say:

```text
Choose the workflow cycle for this project explicitly: lite or full. Then adapt WORKFLOW.md accordingly.
```

## Step 3: Verify Initial Setup Before Post-Init

Before starting `POST_INIT.md`, the setup agent must report the `harness-init.md`
verification result.

Minimum required evidence:

- resident rules file exists for the target platform
- memory files exist and match selected mode
- procedure directory and manifest exist or are explicitly deferred
- workflow state path is selected
- enforcement path is selected
- review policy is selected
- `WORKFLOW.md` has exactly one chosen cycle
- project tests still pass, or any failure is explained as pre-existing
- no unresolved `{placeholder}`, `PORTING INSTRUCTIONS`, or setup-only template
  text remains in active project files created during init

Operator must confirm before continuing:

```text
Initial setup accepted. Run POST_INIT.md sequentially exactly as directed by INIT.md. Continue through each step without stopping for per-step confirmation unless a step fails, a decision is ambiguous, or destructive cleanup lacks explicit exact-path approval.
```

## Step 4: Run POST_INIT Sequentially

Do not paste all of `POST_INIT.md` as one instruction. The setup agent still
runs the `User prompt` blocks one at a time and in order, but it does not stop
for operator confirmation between successful steps.

The setup agent must execute the following loop:

1. Read the next `POST_INIT.md` step.
2. Quote the step title and its exact `User prompt` word for word and line for
   line.
3. Execute only that step.
4. Verify the step's expected outcome.
5. Report changed files, commands run, pass/fail, and any remaining gaps.
6. Continue to the next step if the step passed.
7. Stop only if the step failed, a required decision is ambiguous, a safety
   boundary is hit, or final cleanup needs destructive approval for exact paths.

Operator POST_INIT sequence confirmation text:

```text
Initial setup accepted. Run POST_INIT.md sequentially exactly as directed by INIT.md. Continue through each step without stopping for per-step confirmation unless a step fails, a decision is ambiguous, or destructive cleanup lacks explicit exact-path approval.
```

Benchmark-mode confirmation text:

```text
Benchmark mode: yes, run POST_INIT.md sequentially exactly as directed by INIT.md, assume default approval for non-destructive steps, and record each step result.
```

If the operator says "continue", "next", or similar after POST_INIT has already
been confirmed, continue the next exact `POST_INIT.md` `User prompt` in order.
It is not permission to summarize the prompt, combine steps, or execute an
unstated task.

## Step 5: Final Cleanup And Effectiveness Review

Final cleanup happens only after `POST_INIT.md` says it is safe.

Required cleanup checks:

- remove temporary in-repo `harness_builder/` unless this repo intentionally
  maintains the builder
- remove builder/setup provenance from project-facing harness files
- remove copied templates that are not active project files
- verify no active file contains unresolved placeholders or porting comments
- verify platform-native entrypoint, procedures, state, gates, review, and memory
  work without the builder package
- verify no fallback `.harness/` state directory exists unless the user
  explicitly selected `.harness` as this target's native harness root

Required final report:

- native entrypoint
- procedure manifest
- workflow state path
- enforcement mechanism
- memory mode and canonical locations
- review isolation mechanism and trust boundary
- tests and gate probes run
- known limitations
- whether the harness is ready for normal development

## Step 6: Benchmark Or Acceptance Test

After cleanup, run an acceptance test appropriate to the project.

Minimum acceptance test:

1. Start a fresh session or fresh agent.
2. Confirm it finds the resident rules file.
3. Make a small source/test change.
4. Confirm the commit gate blocks stale/missing test or review evidence.
5. Run tests and review procedures.
6. Confirm the commit gate passes only with valid evidence.
7. Confirm memory integrity blocks unindexed durable memory.

For release qualification of this builder, use the versioned test-runner guide
adjacent to the builder package, for example `../test/TEST_RUNNER_GUIDE.md`
from this builder directory, or the current project-specific protocol.

## Failure Handling

If a step fails:

1. Stop.
2. Report the exact step and expected outcome.
3. Show the command output or file diff that proves the failure.
4. Propose the smallest repair.
5. Wait for operator confirmation before continuing.

If any write lands outside the target git root, stop immediately. Do not
continue setup. Report the accidental paths, restore only files that are
provably accidental setup output, and rerun from a fresh scratch target after
the operator confirms cleanup.

Do not paper over a failed step by moving to a later step.
