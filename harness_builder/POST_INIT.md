# Post-Init Native Unfolding

`harness-init.md` creates the portable harness.

It does **not** always finish the platform-specific adoption work needed for a
fully native setup. In practice, many repos end up with portable files present
but only partially connected to the target agent's native:

- repo entrypoint
- procedure discovery
- enforcement mechanism
- workflow state update path

This guide is the required second phase.

## Why Not One Prompt

Do **not** paste this whole file to the target agent as a single instruction.

In practice, agents often under-complete native unfolding when asked to do all of
it at once. Common failure modes:

- the portable structure is created, but the native entrypoint is never finished
- enforcement remains platform-specific instead of repo-native
- the state file exists, but nothing native updates it
- review semantics collapse into a single vague “review complete” flag
- procedures exist, but the target platform cannot discover them reliably

This guide exists specifically to prevent those failures.

## Why This Exists

The builder already contains porting guidance in template comments and
`hooks/docs/porting_guide.md`, but that guidance is scattered across
files and easy for a setup agent to apply incompletely.

This file turns native unfolding into an explicit post-init workflow the user
can run on any platform.

## Design Rationale

This builder includes a Claude-shaped reference implementation as one portable
base, but the installed harness must still select the target platform's native
surfaces from `infra_templates/platform_surfaces.md`.

That is intentional:
- a single portable shape is easier to template, reason about, and reuse
- it provides a stable anchor for setup across projects
- it avoids pretending that one builder can be natively perfect for every platform from the start

From that base, native adaptation happens in two layers:

1. `harness-init.md` creates and adapts the portable harness
2. `POST_INIT.md` makes native unfolding explicit and verifiable

The final gap is closed by **human-driven verification**:
- the human runs the unfolding step by step
- the human checks expected outcomes before moving on
- the human catches the places where agents tend to stop at “good enough” instead of truly native adoption

This is the intended model:
- reusable builder templates provide portable patterns
- platform surfaces are selected explicitly
- native unfolding is explicit
- human-driven verification closes the gap

## How To Use

This file is for the **human operator**. Use it **after** `harness-init.md`.

## Verbatim Prompt Rule

Every fenced block under a `User prompt:` heading is canonical. The operator
must copy that prompt word for word and line for line when sending it to the
setup agent.

Do not paraphrase it. Do not merge it with another step. Do not add new
requirements inside the prompt. Do not remove lines that seem redundant. Do not
turn it into a shorter checklist.

Do not wrap the prepared prompt with extra setup instructions in the same
message. Any operator explanation or status note must stay outside the copied
prompt and must not change what the setup agent is being asked to execute.

The only allowed edit is builder-path substitution:

- If the builder directory is literally `harness_builder/`, copy the prompt
  exactly as written.
- If the builder is at a different path, replace only the literal
  `harness_builder/` prefix with the actual builder path, preserving every
  other word, line, and number.
- If any other prompt change seems necessary, stop and ask the operator to
  decide before continuing.

The setup agent must execute the prompt as written. It may reason about how to
carry out the current prompt, but it must not replace the prompt with its own
plan, skip requested checks, or proceed to another `POST_INIT.md` step.

If the operator says "continue", "next", "do the next step", or similar after
the POST_INIT sequence has already been approved, that authorizes only the next
exact `User prompt` in order. It does not authorize improvisation.

Run it sequentially:
1. read the next step
2. copy only that step's `User prompt` using the Verbatim Prompt Rule
3. send it to the agent
4. inspect and record the result
5. continue automatically if the step passed
6. stop only if the step failed, a required decision is ambiguous, a safety
   boundary is hit, or destructive cleanup lacks explicit exact-path approval

Before moving past Step 1, verify that init produced an explicit workflow-mode choice:
- `lite`
- `full`

If that choice was never made explicitly, stop and correct that gap before continuing.

Each step contains:
- Goal
- User prompt
- Expected outcome

Only the `User prompt` block is sent to the setup agent. Goal and Expected
outcome are operator-side verification context unless a prompt explicitly asks
the agent to report against them.

## Step 1: Identify Native Surfaces

Goal:
Map the target platform's native surfaces and compare them against the current
portable harness.

User prompt:
```text
Read harness_builder/INIT.md, harness_builder/harness-init.md, and harness_builder/POST_INIT.md.
Follow INIT.md Step 4 while running this POST_INIT step.
Do not change code yet.

Also read the platform/porting guidance that already exists in the builder,
including:
- harness_builder/hooks/docs/porting_guide.md
- harness_builder/infra_templates/INDEX.md
- harness_builder/infra_templates/platform_surfaces.md
- harness_builder/skill_templates/INDEX.md

Identify this platform's native:
1. repo auto-load entrypoint
2. workflow/skill discovery path
3. enforcement mechanism
4. workflow state update mechanism
5. review isolation mechanism
6. memory mode support

Then compare those against the current harness layout and produce a table:
- portable harness artifact
- native platform equivalent
- current status
- required fix

Also state whether init explicitly asked the human to choose the workflow cycle:
- `lite`
- `full`

If not, call that out as an init completeness gap.
```

Expected outcome:
You get a concrete gap table, not a vague “mostly adapted”.
It also states whether workflow mode was explicitly chosen during init.

## Step 2: Install A Native Entry Point

Goal:
Ensure future cold-start sessions reliably find the harness through the target
platform's native repo entrypoint.

User prompt:
```text
Implement the native repo entrypoint for this platform.

Requirements:
1. It must be auto-loaded by the target platform.
2. It must point to the portable harness files in the correct read order.
3. It must explain which file is native and which files are retained for portability.

If the platform has no true repo auto-load file, implement the closest reliable native startup/router mechanism and document that limitation explicitly.
Prefer a native router over deleting the portable structure.
Also update the project context and memory index so the native entrypoint is documented.
```

Expected outcome:
A native router exists and the docs reference it explicitly.

## Step 3: Make Workflow State Updates Native

Goal:
Avoid a half-native harness where enforcement reads a truth file but only
assistant convention ever updates it.

User prompt:
```text
Make workflow state transitions repo-native too.

I want repo-native helper commands or scripts for at least:
1. recording a successful unit-test run
2. recording self review
3. recording external review
4. recalculating pending review/test state when appropriate

If the project uses `infra_templates/native_git_gate/`, copy and configure the
shipped `mark-test-pass.cjs`, `mark-review-pass.cjs`, and
`recalculate-state.cjs` helpers instead of writing new local implementations.
Treat them as security-critical scaffolds under the same preservation rule used
for the commit gate.

Use the portable baseline as behavioral reference only:
`mark-test-pass.cjs` in `hooks/claude-code/` shows the expected explicit marker
behavior. If using `infra_templates/native_git_gate/`, do not port or replace
the shipped native helper; copy it intact and configure/wrap it from the native
test procedure. Replacement is allowed only when the repo already has a stronger
native gate, the operator explicitly accepts the replacement, and the report
proves parity with the builder scaffold. If not using `native_git_gate/`, port or
wrap an equivalent native marker and call it from `/test-unit` after the
project-specific test command has exited successfully. The marker must record
command/evidence provenance, not just a timestamp. Do not regress to marking
tests passed from procedure invocation alone.
For authoritative unit-test evidence, configure both the native marker and the
native commit-gate wrapper with a project-specific accepted command regex and
passing-evidence regex. The shipped native helper and evaluator require
`UNIT_TEST_COMMAND_RE` and `UNIT_TEST_EVIDENCE_PASS_RE`; add
`UNIT_TEST_EVIDENCE_FAIL_RE` when the test runner has known failure markers. The
commit gate must revalidate the evidence log body and its stored sha256 content
binding at commit time, not merely trust `last_unit_test*` fields.

First declare the native workflow state path for this platform. If it is not
`.claude/workflow_state.json`, adapt the copied helper library and every
consumer that reads or writes workflow state to the native path. Then run an
actual marker check and prove the native file changed while the old portable
path did not accidentally become the truth file.

If you copied hooks from a platform-specific reference implementation into a
different native surface, perform a path audit. Grep the native surface for
leftover reference-platform paths and classify each hit as:
- adapted
- compatibility-only
- bug to fix now

Do not claim a native state path merely because scripts exist in a native-looking
directory.

Do not rely on chat convention alone.

After implementation, explain exactly how the workflow state changes for:
- source change
- successful test run
- self review complete
- external review complete
- commit gate evaluation

Verification boundary:
- It is valid for this step to stamp authoritative unit-test evidence after the
  real project test command exits 0.
- Do **not** stamp authoritative self-review or external-review evidence in the
  project workflow state merely to prove marker plumbing. Review marker smoke
  tests must use a temporary workflow state file under `/tmp` or an intentionally
  invalid evidence fixture that is expected to be rejected.
- Setup-agent output, post-init helper-plumbing checks, benchmark confirmation,
  and operator/default confirmation are not review artifacts and must leave the
  real project state with review pending until a real self-review/+2 review
  happens during normal development.

Also report:
- native workflow state path
- helper/script that writes `last_unit_test`, `last_unit_test_command`, and
  `last_unit_test_evidence`
- helper/script that writes review evidence
- whether any portable path remains authoritative
```

Expected outcome:
The repo contains native state update commands, not just documentation.

## Step 3b: Memory System Integration Check

Goal:
Decide and wire the memory mode for this platform **before** enforcement and
review semantics are finalized. Memory mode determines where the canonical copy
of long-lived knowledge lives — getting this wrong leads to silently lost edits
(agent edits one copy, the next sync overwrites it) or invisible drift between
two "canonical" stores.

Why this is its own step:
Platforms differ on whether they support persistent agent-side memory (memory
that survives across sessions without the repo carrying it). Without an
explicit decision, projects accumulate ad-hoc memory locations and drift.
Two modes are supported:

- **AUTO-MEMORY MODE** — platform has persistent agent-side memory (e.g.,
  Claude Code's per-project memory directory). Identity + feedback memories
  live agent-side; domain knowledge (T1) lives repo-side; both are kept in
  sync via an explicit sync skill.
- **REPO-ONLY MODE** — platform has no persistent agent-side memory (e.g.,
  Cursor, Aider, Windsurf, plain-prompt). The repo `memory/` directory is
  the SOLE source of truth. There is no second canonical location to drift
  against, but cold-start sessions get nothing unless the entrypoint loads
  the index explicitly.

User prompt:
```text
Decide and wire the memory mode for this platform.

Step 1 — Detect capability:
1. Does this platform have persistent agent-side memory that survives across
   sessions without being checked into the repo? (Examples: Claude Code's
   per-project ~/.claude/projects/<slug>/memory/ directory.)
2. If yes, where does it live, and is it user-scoped or project-scoped?
3. If no, confirm that the repo memory/ directory is the only persistence layer.

Step 2 — Choose the mode and document it:
- AUTO-MEMORY MODE: identity + feedback canonically agent-side, T1 domain
  knowledge canonically repo-side, sync skill keeps both aligned.
- REPO-ONLY MODE: everything canonically repo-side; no auto-memory; entrypoint
  must explicitly load MEMORY.md / MEMORY_INDEX.md so cold-start sessions get
  the index.

Write the chosen mode and its trust boundary into the project entrypoint
(resident rules file selected from `infra_templates/platform_surfaces.md`) and into the memory system overview
(memory_system.md). State explicitly which memories are canonical-where,
and what happens if the user edits the wrong copy.

**Marker format** (REQUIRED — enables automated checks): include a
machine-readable line in the resident rules file:

    <!-- memory-mode: AUTO-MEMORY -->
    (or)
    <!-- memory-mode: REPO-ONLY -->

Place it near the top of the resident rules file. Step 3b owns this marker:
normalize before writing so setup reruns or manual partial setup cannot append
a second marker.

1. Read the resident rules file.
2. Remove every existing line matching
   `<!-- memory-mode: AUTO-MEMORY -->` or `<!-- memory-mode: REPO-ONLY -->`.
3. Insert exactly one chosen marker near the top of the file, immediately after
   the title/frontmatter if present.
4. Verify exactly one marker remains and it matches the chosen mode.

Step 3 — Wire the mode:
- AUTO-MEMORY MODE: port skill_templates/sync-memory/SKILL.md to the project's
  selected procedure directory (e.g., .claude/commands/sync-memory.md on Claude Code,
  .opencode/commands/sync-memory.md on OpenCode) — this is the
  "conditional — AUTO-MEMORY MODE only" entry in skill_templates/INDEX.md,
  so harness-init may have skipped it if the mode wasn't known yet. Confirm
  the ported skill documents the canonical-ownership rules from memory_system.md.
  Then confirm the post-init memory check verifies BOTH locations are present
  and aligned.
- REPO-ONLY MODE: skip the sync skill. Confirm the entrypoint loads MEMORY.md
  on session start, and that no instruction tells the agent to write to a
  non-existent auto-memory path.

Step 3 (continued) — Wire runtime hooks or documented fallbacks:
For Claude Code, the settings template (infra_templates/settings.json.template)
registers all event-driven hooks. Confirm the registration set was not reduced
during Step 6 adaptation. If portable memory-system runtime hooks are installed,
do not also register the legacy Claude memory hooks (`memory-sync-gate.cjs`,
`recall-inject.cjs`, `pre-compact-save.cjs`); use the runtime adapter for those
memory events and keep the non-memory workflow hooks from the Claude template.
`state.cjs`, `mark-test-pass.cjs`, and `reconcile-state.cjs` are helpers and are
intentionally not native event hooks.

```bash
bash "harness_builder/infra_templates/init_checks/claude-hook-wiring.sh"
```

If any are missing, add back from the template. Then confirm MEMORY_INDEX.md has at
least one topic section with backtick-wrapped domain keywords (e.g. `` `DatabasePool` ``,
`` `config.yaml` ``, `` `initCluster` ``) — runtime recall parses backticked
identifiers and `grep <desc>: \`k1, k2\`` lines from each `## Topic` section.
Without keyword content, recall can fire but emit no useful hints. The starter
ships with example entries; replace them with real project-relevant terms once
T1 topics emerge.

For platforms without Claude Code-style hooks, do not pretend those hooks are
active. Instead document the fallback in the resident rules file: load
MEMORY_INDEX.md on session start and when the user asks to read durable docs or
references, add the file to the memory index unless it is clearly transient
(test run logs, generated output, scratch files).

If the platform has native prompt/tool/compact events and the operator wants
portable memory-system runtime hooks, install `infra_templates/hook_runtime/` as optional
supplemental runtime support:
- copy it to `{native_harness_root}/hook-runtime/`
- replace `{workflow_state_path}` in `harness-hooks.json`
- install only the selected adapter
- prove synthetic dispatch works and writes runtime state to the configured
  state file
- prove a real native platform prompt/edit/compact event fires the adapter;
  if AUTO-MEMORY mode is active, also prove `memory_sync` handles a
  canonical-side write and a wrong-direction write;
  if `recall-on-error` remains enabled, also prove a real failed shell/tool
  event reaches the adapter

Do not use runtime hooks as commit enforcement. The native git gate remains the
local commit enforcement layer for staged commit safety. If real event firing
cannot be proven, disable or omit runtime hook registration and report memory
recall/sync as resident-rule/procedure based only.

Step 4 — Report:
- Detected platform capability
- Chosen mode (AUTO-MEMORY or REPO-ONLY)
- Where each memory tier lives (T0 / T1) and companion roots
- Trust boundary (which side wins on conflict, and how the agent knows)
- Runtime recall status: unavailable, synthetic-only, or real native hook fired
- Any platform-specific gaps that cannot be closed (e.g., REPO-ONLY platforms
  cannot persist agent identity across project switches)
```

Expected outcome:
The chosen mode is documented in the entrypoint and the memory system overview.
A future cold-start session can read those two files and know exactly which
memory location to read from and write to. No instruction tells the agent to
write to a memory path that does not exist on this platform.

## Step 4: Convert Enforcement To Native

Goal:
Move review/test/commit enforcement away from assistant-specific hook behavior
and into a repo-native enforcement path.

User prompt:
```text
Convert the enforcement layer to the platform-native mechanism.

Requirements:
1. Commit gating must not depend on assistant-specific hook execution.
2. The repo must enforce test/review prerequisites through a native mechanism.
3. Native enforcement must use the repo-native workflow state update path established earlier.
4. Portable hook artifacts may remain, but must not be the primary enforcement path.
5. Update all docs so they point to the native enforcement path.
6. The native commit gate must not trust workflow-state flags blindly. It must
   also inspect the commit scope (at minimum staged source/test/package files,
   adapted to the project) and block when those files are newer than the
   recorded unit-test and review evidence. This catches missed edit-state
   helper calls and `git commit -a` style bypasses.
7. Produce a capability statement that separates:
   - real-time gates/hooks that truly run before or after agent tool use
   - commit-time gates that run only through git/CI/native submission
   - procedure-only checks that depend on the agent choosing the procedure

Do not describe the harness as "fully native" unless the report names these
surfaces separately and states the trust boundary for each.

If the platform does not provide a stronger native commit gate, start from the
builder scaffold in `harness_builder/infra_templates/native_git_gate/`.
Configure:
- `WORKFLOW_STATE_PATH`
- `GATE_RELEVANT_PATH_RE`
- `GATE_EVIDENCE_PATH_RE` if generated test/review/proof artifacts live outside
  the scaffold's default evidence/operational dirs. Evidence and session
  artifacts must not be treated as freshness-triggering product changes,
  otherwise review reports, state marker updates, session notes, and test logs
  can make the commit gate permanently stale. The scaffold excludes the
  configured workflow state path automatically.
- `MEMORY_RELEVANT_PATH_RE`
- `UNIT_TEST_COMMAND_RE`, `UNIT_TEST_EVIDENCE_PASS_RE`, and optional
  `UNIT_TEST_EVIDENCE_FAIL_RE` in the shared `run-commit-gate` wrapper, using the same values
  as `/test-unit`
- `MEMORY_INTEGRITY_CMD` so commit-time memory checks read staged/index files,
  not unstaged worktree files
- `set-workflow-mode.cjs` and `/workflow`, if adopted, so user-requested
  pause/activate changes go through the helper rather than direct JSON edits
- `BYPASS_ACTIVE_DIR` and `BYPASS_CONSUMED_DIR` only if `/bypass-gate` is active;
  inactive/status-only bypass must unset or ignore inherited bypass env vars
- the scaffold's anti-`--no-verify` hook entrypoint from
  `infra_templates/native_git_gate/README.md`

If custom path regexes narrow the scaffold defaults, explicitly keep
`memory_system.md`, resident rules, procedure manifests, native `git-hooks/`,
memory docs, source, tests, docs/spec/design files, package/build manifests, and
platform settings in scope. `memory_system.md` is both workflow behavior and
memory trust-boundary documentation; it must be covered by both
`GATE_RELEVANT_PATH_RE` and `MEMORY_RELEVANT_PATH_RE` when repo memory exists.
Do not include the default operational `dev_notes/` tree or generated evidence
dirs such as native `proofs/` in test/review freshness scope. The configured
workflow state path is excluded by the scaffold; configure
`GATE_EVIDENCE_PATH_RE` for project-specific evidence locations instead.

After implementation, run a smoke test that proves the native enforcement blocks
when prerequisites are missing and passes when they are satisfied. Include a
specific missed-edit smoke: stage or simulate staging a verification-relevant
file that is newer than the recorded test/review evidence without calling the
edit-state helper, and prove the native commit gate blocks.
Also prove the anti-`--no-verify` entrypoint blocks the same stale staged scope.

Also verify workflow mode control:
- default state is `workflow_enforcement=active` or absent (absent means active)
- `/workflow pause` or the helper's `pause` action suppresses workflow debt
  gates only; staged verification-relevant files still require fresh unit-test
  and review proof
- memory integrity still blocks while workflow enforcement is paused
- `/workflow activate` or the helper's `activate` action restores normal
  advisory workflow-debt blocking without clearing existing debt
```

Expected outcome:
Real enforcement exists, depends on native state updates, is verified, and the
report distinguishes real-time, commit-time, and procedure-only coverage.

## Step 5: Tighten Review Semantics

Goal:
Ensure “review complete” matches the actual intended review policy.
Step 3 may already have created provisional self/external review marker fields
so `/test-unit` and native helper wiring could be tested end-to-end. This step
hardens those provisional fields into the authoritative review contract instead
of adding a duplicate parallel review state.

Security-critical scaffold rule:
If the project uses `infra_templates/native_git_gate/`, do not rewrite the
native helper scripts from scratch while tightening review semantics. The
builder scaffold already includes non-obvious safety behavior: explicit
`WORKFLOW_STATE_PATH`, staged-scope freshness checks, deleted-file handling,
bounded git commands, memory-integrity integration, bypass-token
scope/consumption, source/verdict metadata, weak-provenance rejection including
evidence-file body checks, unit-test evidence sha binding, external-review
scope binding, distinct +1/+2 reviewer checks, and atomic/locked state marker
writes. Configure or minimally patch the scaffold; if you replace any helper,
prove in the report that every scaffold capability above is
preserved or strengthened. If that proof is not possible, restore the scaffold
and configure it instead.

Workflow pause is not a review bypass. If workflow enforcement is paused,
advisory workflow debt may be suppressed, but staged verification-relevant files
still require fresh +1/+2 review proof at commit time.

User prompt:
```text
Model review state explicitly.

I want the workflow truth to distinguish:
- self review (+1)
- external review (+2)
- whether both are fresh relative to the latest edit

If the harness says +1/+2, the native commit gate must enforce +1/+2 rather
than a single boolean.

If Step 3 already introduced provisional self/external review helper fields,
audit and harden them here:
- keep one authoritative set of self/external review fields
- require reviewer identity/provenance for both
- require external-review source/verdict metadata, or an equivalent
  platform-native proof shape
- require external-review staged-scope proof from the native evaluator, or an
  equivalent content binding, so +2 review cannot be reused after staged
  verification-relevant content changes
- require external-review evidence to come from the named external reviewer or
  external system; setup-agent output, benchmark-mode confirmation, or operator
  default confirmation is not a valid +2 review artifact
- reject weak-provenance phrases in both state fields and evidence file bodies
- require the native commit gate to read those same fields
- remove or document any legacy single-boolean review path as compatibility-only

If native git-gate helpers were copied from `infra_templates/native_git_gate/`,
do not replace them with shorter reimplementations. Run a diff against the
builder scaffold and treat any lost capability as a failed post-init step.
Expected project differences are path regex configuration, wrapper environment,
comments, or a documented stronger native gate. A shorter script is not a
success unless it proves parity for locking/atomic writes, freshness checks,
weak-provenance rejection, evidence-file body inspection, unit-test evidence
revalidation, external-review scope binding, bypass handling, and
memory-integrity enforcement.
```

Expected outcome:
The state file and commit gate reflect the real review policy, and native gate
helper changes preserve or strengthen the builder scaffold's security
capabilities.

## Step 5b: Audit Bypass Resistance

Goal:
Reduce the chance that the same agent can mechanically satisfy review/test gates
without doing the real work those gates are meant to represent.

User prompt:
```text
Audit the unfolded harness for commit/test/review bypass risk.

Focus on this question:
Can the same agent or actor mechanically satisfy the required verification and
review gates without a truly independent check?

Check at least:
1. whether the same actor can directly mark both self review (+1) and external review (+2) complete
2. whether external review requires reviewer identity or provenance metadata
2a. whether external review provenance rejects same-context, fallback, limited,
    unavailable, or "no separate reviewer" records
2b. whether weak-provenance text hidden inside the external review evidence file
    is also rejected
2c. whether benchmark/operator confirmation can accidentally be stamped as
    external review without a real independent reviewer artifact
3. whether test success can be marked complete without a real test execution record
3a. whether unit-test evidence validates the command string and evidence-file
    body at marker time and again at commit-gate time, not just that a file
    exists
4. whether the commit gate trusts state flags blindly without checking enough provenance
4a. whether external review is bound to the current staged verification-relevant
    scope and is rejected after staged content changes
5. whether shell-wrapper regex customizations actually match every protected
   surface, including hidden directories such as `.codex` or `.opencode` and
   memory trust-boundary files such as `memory_system.md`
6. whether copied native git-gate helpers were weakened during unfolding by
   replacing the scaffold with shorter local scripts
7. whether `git commit --no-verify` can bypass the native gate
8. whether docs overclaim enforcement beyond what the repo can actually prove

Then implement the strongest practical mitigation for this platform.

Priorities:
1. self review and external review should not collapse into the same mechanical action
2. external review should require separate reviewer provenance or explicit human-authenticated metadata
2a. external review markers and gates should reject weak/limited provenance by
    default
2b. setup/post-init smoke tests may prove the marker rejects weak evidence, but
    must not mark the install as externally reviewed unless a real human,
    external tool, fresh agent, or CI review artifact exists
3. test completion should require stronger evidence than a bare boolean when the platform can support it
3a. authoritative unit-test markers and commit gates should fail closed unless
    the command and evidence log match project-specific success validators
4. commit gating should reject missing or malformed provenance for required checks
4a. commit gating should re-read unit-test evidence logs with the same validators
    used by the marker and verify the stored sha256 content binding
4b. external review should be bound to a staged verification-relevant scope
    digest produced by the native evaluator
4c. memory integrity must be checked against the staged/index version during
    commit-time evaluation, not the unstaged worktree
4d. inactive/status-only bypass must not become active through inherited
    `BYPASS_ACTIVE_DIR` / `BYPASS_CONSUMED_DIR` environment variables
5. regex customization must be tested with staged files from every protected
   surface, not reviewed by inspection only
6. native helper diffs should preserve scaffold capabilities or be reverted to
   the builder scaffold
7. `--no-verify` should be mitigated by the native gate scaffold or a stronger
   native/CI boundary, while hook-path disabling should be documented as a
   local-trust boundary unless an external/runtime boundary proves coverage
8. docs should state the trust boundary honestly

Finally report:
- what bypasses existed
- what was changed
- what still cannot be guaranteed on this platform
```

Expected outcome:
The harness has an explicit anti-bypass pass, practical mitigations are applied,
and the remaining trust boundary is documented honestly.

## Step 6: Make Procedures Discoverable Natively

Goal:
Ensure portable procedures are actually discoverable by the target platform.

User prompt:
```text
Adapt procedure discovery to the target platform.

Requirements:
1. Keep the portable skill library if useful.
2. Add a native discovery path and manifest/router so future sessions can find
   and use it without inferring from a directory listing.
3. Document:
   - where the native procedures live
   - how the target platform should discover or invoke them
   - which procedures are mandatory
   - which procedures are subprocedures and who owns them
   - which procedures are compatibility-only or omitted
   - which native helper scripts each procedure may call

Use `harness_builder/infra_templates/procedure_manifest.md` as the starting
point unless the platform already has an equivalent first-class manifest. Save
it under the selected native harness root, for example `.codex/COMMANDS.md` or
`.opencode/COMMANDS.md`, and link it from the resident rules file.

After creating it, run checks that prove:
- every mandatory procedure listed in the manifest exists
- every subprocedure has an owning router
- every active procedure's helper scripts exist
- every compatibility-only command is either omitted from native discovery or
  clearly marked inactive
- no `{placeholder}` or `PORTING INSTRUCTIONS` residue remains
- no setup-only `{| ... |}` optional brace rows remain in active project files
- unsupported additional templates are not installed or advertised as active
  procedures
```

Expected outcome:
The platform has a practical procedure discovery path and a manifest that tells
future sessions what is live, conditional, compatibility-only, or router-owned.

## Step 7: Verify Native Unfolding

Goal:
Prove the harness is fully unfolded for the target platform.

User prompt:
```text
Run a post-init verification pass for the native unfolded harness.

Do not remove the temporary in-repo builder package in this step. Later
effectiveness-review steps still need `POST_INIT.md` as the exact prompt source.
This step verifies that active project harness files are native and cleanup is
ready, but destructive builder-package removal happens only in final cleanup
after Step 8e.

Record progress in the setup progress artifact as you complete this step:
- append a Step 7 start timestamp before the first check
- append `PASS`, `FAIL`, or `BLOCKED` for each numbered check below as soon as
  that check finishes
- append the last completed check before running any long command
- if a check cannot finish in a bounded run, stop and report the last completed
  check instead of continuing silently

Check:
1. native entrypoint exists and points to the right files
2. native enforcement is active
3. native workflow state commands exist and work
3a. workflow enforcement mode is active by default, can be paused only by
    explicit user-facing procedure/helper, and memory integrity still blocks
    while paused
3b. native procedures are wired to the helpers they claim to use, and the git
    hook wrapper reaches the evaluator instead of existing as dead files
3c. native procedures preserve required template semantics after adaptation.
    In particular, if `/optimize-harness` is installed, its quick mode must read
    the active `{memory}/memory_consolidation.md` before consolidation decisions;
    do not accept a shortened procedure that only scans feedback/gotchas/lessons.
4. review semantics match the intended +1/+2 policy
5. any temporary in-repo builder/package scaffolding is still classified only as
   setup input and is not referenced by active project harness files, unless
   this project is itself a builder-maintenance repo
6. a future cold-start session on this platform would reliably find the harness
7. memory-mode-dependent skills match the chosen mode: if AUTO-MEMORY MODE
   was chosen in Step 3b, the sync-memory skill is actually ported to the
   project's skill dir; if REPO-ONLY MODE, no sync-memory skill exists and
   no doc instructs the agent to invoke one.
8. active project harness files read like first-class project files, not copied
   setup templates. Scan the active entrypoint, procedure manifest, procedures,
   workflow docs, memory docs, state docs, and project docs for builder/setup
   provenance terms such as:
   - `harness_builder`
   - `builder`
   - `unfold`
   - `portable`
   - `compatibility`
   - reference-platform paths that are not active on this platform

   Example check, adapted to the selected active harness roots:

   ```bash
   roots="AGENTS.md CLAUDE.md .cursorrules .aider.conf.yml PROJECT.md WORKFLOW.md memory memory_system.md .codex .opencode .claude"
   existing_roots=""
   for root in $roots; do
     [ -e "$root" ] && existing_roots="$existing_roots $root"
   done
   rg -n -i 'harness_builder|builder|unfold|portable|compatibility|builder-compatible|during init|after unfolding' \
     $existing_roots 2>/dev/null || test "$?" -eq 1
   ```

	   Every hit must be removed, rewritten as a normal project-native statement,
	   or explicitly justified because the target repo is intentionally maintaining
	   the builder itself. Historical test-run transcripts may keep provenance, but
	   active harness files should not. Do not leave setup-process wording such as
	   `POST_INIT Step 3b`, `initial setup`, or `after unfolding` in active
	   project-facing files; rewrite it as the current project fact, for example
	   "Memory mode is REPO-ONLY" or "Runtime hooks are not enabled." Do not leave
	   builder-template inventory columns such as `Source template` or paths such
	   as `skill_templates/...` in active manifests.
9. active memory docs pass the native memory integrity check. This is stronger
   than link checking: it also verifies durable memory data is indexed/cited,
   support-only placeholders are explicitly allowlisted, and forbidden memory
   mode surfaces such as `/sync-memory` are absent in REPO-ONLY mode.

   Run the installed native helper, adapted to the selected native helper path:

   ```bash
   node "{native_helper_dir}/check-memory-integrity.cjs"
   ```

   If the native helper is not installed, this check fails. Do not paste or
   invent a one-off replacement verifier inside this step. Install or adapt the
   project-native helper first, then rerun this step.

10. active workflow/procedure wiring passes a concrete reachability audit. This
    is intentionally stricter than checking that files exist: it proves future
    sessions can discover the procedure, the procedure calls the required
    helper, and the git hook wrapper reaches the evaluator.

    Adapt only the path variables to the selected native platform:

   ```bash
   bash "harness_builder/infra_templates/init_checks/procedure-helper-wiring.sh"
   ```

11. final cleanup readiness is machine-checkable and bounded:
   - temporary `harness_builder/` is not part of active harness discovery and
     is scheduled for Step 8f final cleanup unless this is a builder-maintenance
     repo
   - no fallback `.harness/` directory exists unless the user explicitly chose
     `.harness` as the native harness root
   - no empty setup-only directories remain under native harness roots
   - `git status --short` is included in the report
   - the step records start/end timestamps or elapsed time and per-check status
     in `dev_notes/setup_confirmations.md`
   - if the step cannot finish in a bounded run, it must stop and report the
     last completed check instead of continuing silently

For each item, report pass/fail and the evidence used.
Report gaps bluntly.
```

Expected outcome:
A short pass/fail report with concrete remaining gaps, if any.

## Step 8: Review Harness Effectiveness

Goal:
Do a final quality audit of the unfolded harness itself, not just its existence.

Run this step one component at a time, not as a single omnibus review.

### Step 8a: Memory System

User prompt:
```text
Review the effectiveness of the unfolded harness memory system, scoped to the
mode chosen in Step 3b.

First, restate:
- the chosen mode (AUTO-MEMORY or REPO-ONLY)
- where each tier (T0, T1) lives in this mode
- the trust boundary documented in the entrypoint

Then answer:
- what problem the memory system is supposed to solve on this platform
- whether the current implementation will actually solve it (NOT in general,
  but in this specific mode)
- mode-specific failure modes:
  * AUTO-MEMORY: drift between agent-side and repo-side, silently lost edits
    when the wrong copy is updated, sync skill never invoked, identity memory
    leaking project specifics
  * REPO-ONLY: cold-start sessions missing MEMORY.md load, agent attempting
    to write to a non-existent auto-memory path, no place to store user
    feedback that should NOT be checked in
- what is still weak, missing, or too manual in THIS mode
- what the next highest-value fix would be

Also run a concrete memory quality audit before giving the verdict:
- `memory/architecture.md`: no template header/instructions, no unresolved
  `{placeholder}` values, and its canonical-side language matches the chosen
  mode.
- the resident rules file contains the single memory-mode marker, and
  `MEMORY.md` plus the resident rules file document the session-start loading
  rule appropriate for the chosen mode.
- `MEMORY_INDEX.md` points to repo-root-relative paths for companion roots
  (`memory/...`, `spec/...`, `design/...`, `dev_notes/...`, `reference/...`) and
  every pointer resolves or is explicitly marked future/placeholder.
- T1 memory files shipped or created during init are indexed.
- REPO-ONLY mode: no active `/sync-memory` procedure, no instruction tells the
  agent to write to `$AUTO`, `~/.claude/projects`, or another non-existent
  auto-memory path, and feedback docs state that repo memory is versioned and
  not private.
- AUTO-MEMORY mode: sync procedure/hook exists, both canonical and mirror paths
  are documented, and wrong-direction edits have a recovery path.
- Durable-reference indexing rule is present in resident rules or MEMORY.md:
  user-requested durable docs/refs/specs get MEMORY_INDEX rows; transient logs
  and generated outputs do not.
- Resident rules or MEMORY.md require current-rule answers to cite the
  memory/index route used, plus the primary docs/source. Correct answers that
  cite only docs/source are not auditable memory recall.
- Active gotchas or feedback-derived rules that affect a domain topic appear in
  the relevant MEMORY_INDEX topic row, not only in the general file catalog.
- If optional memory-system runtime hooks are installed, they have synthetic
  dispatch proof with state persistence and real native hook/plugin firing
  proof. AUTO-MEMORY installs also prove memory sync canonical-side and
  wrong-direction behavior. If only synthetic dispatch works, runtime support is
  documented as unavailable instead of active.
- Durable rule changes update every retrieval surface that encodes the rule,
  not only the primary memory file. Check MEMORY_INDEX cues, domain/spec docs,
  workflow/procedure reminders, and architecture recall examples for stale or
  missing references.

Do not just restate the files that exist.
Judge whether the memory system will actually preserve and retrieve useful
knowledge in future sessions on this platform, in the chosen mode.
```

Expected outcome:
A concrete memory-system effectiveness review that is mode-aware. Generic
"memory works" verdicts are not acceptable — the answer must reference the
chosen mode and its specific failure modes.

### Step 8b: Verification Loop / Enforcement Layer

User prompt:
```text
Review the effectiveness of the unfolded harness verification loop / enforcement layer.

Answer:
- what problem it is supposed to solve
- whether the current implementation will actually solve it on this platform
- what is still weak, missing, or too manual
- what the next highest-value fix would be

Do not just restate what hooks or gates exist.
Judge whether the enforcement loop will actually change commit behavior in practice.

Also test whether the commit gate catches a missed state transition:
- create or simulate a staged source/test/package change
- do not call the source-edit state helper
- confirm the native commit gate still blocks because the staged file is newer
  than the recorded test/review evidence

If it passes in that situation, the gate is only enforcing recorded state, not
commit reality. Treat that as a correctness bug, not a documentation issue.

Also test the explicit hook-bypass path covered by the native git-gate scaffold.
```

Expected outcome:
A concrete enforcement effectiveness review.

### Step 8c: Workflow

User prompt:
```text
Review the effectiveness of the unfolded harness workflow.

Answer:
- what problem it is supposed to solve
- whether the current workflow is actually followable on this platform
- what is still weak, missing, or too manual
- what the next highest-value fix would be

Also run a workflow-claim audit:
- list every domain rule or invariant stated in `WORKFLOW.md`, resident rules,
  `PROJECT.md`, and active procedure docs
- for each claim, identify its backing mechanism: test, native gate, helper
  script, procedure manifest entry, or explicit future-target note
- verify every workflow trigger maps to a native procedure or a manifest-listed
  STOP gate reference
- verify every native procedure either updates workflow state where needed or
  documents the manual gap and trust boundary
- use the Step 7 native procedure/helper reachability audit as evidence; do not
  accept a procedure as wired merely because its file exists
- verify knowledge-capture rules that must be followed every session live in
  resident rules, not only in deep reference docs

Treat unbacked claims as workflow defects. A rule repeated in docs is not
enforcement; it must either shape executable behavior or be clearly marked as
future/manual.

Do not just restate the documented workflow.
Judge whether it will shape real implementation behavior rather than become ceremony.
```

Expected outcome:
A concrete workflow effectiveness review.

### Step 8d: Skills / Procedures

User prompt:
```text
Review the effectiveness of the unfolded harness skills / procedures.

Answer:
- what problem they are supposed to solve
- whether the current discovery and invocation model will actually work on this platform
- what is still weak, missing, or too manual
- what the next highest-value fix would be

Also audit compatibility-only procedures:
- every compatibility-only procedure in the manifest is either omitted from
  native discovery or reduced to a short non-executable status note
- no compatibility-only file contains runnable stale commands, helper paths, or
  token-writing recipes from another platform
- every active-looking procedure has an active native consumer/enforcer for the
  state or files it writes
- `/workflow` is the single user-facing procedure for pause/activate/status;
  do not create separate workflow-pause/workflow-activate commands
- `/bypass-gate` is active only when the native commit gate validates, scope
  binds, expires, and consumes bypass tokens; otherwise it must be omitted or
  replaced by a status note that points to the platform's real bypass boundary

Do not just list the procedure files.
Judge whether future sessions will actually find and use them.
```

Expected outcome:
A concrete skills/procedures effectiveness review.

### Step 8e: Final Synthesis

User prompt:
```text
Now synthesize the prior effectiveness reviews.

Give me:
1. the top 1-3 highest-value fixes across memory, enforcement, workflow, and skills
2. which weaknesses are acceptable for now
3. whether this harness is operationally effective on this platform or still only partially unfolded

Be blunt.
```

Expected outcome:
A prioritized conclusion based on the four component reviews.

### Step 8f: Final Cleanup

User prompt:
```text
Run final post-init cleanup.

This step happens only after Step 8e, so the setup agent no longer needs the
temporary in-repo builder package as the prompt source.

Actions:
1. Record cleanup start in the setup progress artifact before deleting
   anything, including current cwd, git root, and whether this repo is a
   builder-maintenance repo.
2. Remove temporary `harness_builder/` unless this repo is intentionally a
   builder-maintenance repo. Use an explicit filesystem removal command, then
   immediately verify with `test ! -d harness_builder`.
   - In Codex-like approval-gated environments, `rm -rf harness_builder` is a
     destructive command. Before running it, stop and return a chat message
     that names the exact absolute target path and asks for cleanup approval.
     Recording the path only in a file is not an approval request. Do not start
     the removal command until the operator approves that exact path.
   - After approval, run the removal command promptly. If the runtime shows a
     separate tool-approval prompt, answer it or surface it immediately; do not
     wait silently inside the tool call.
   - If approval is unavailable, or if `test ! -d harness_builder` fails after
     the removal command returns, stop immediately. Report `cleanup blocked`,
     the last completed check, and the exact manual command the operator must
     run from the target git root. Do not continue to later checks.
   - Do not wait silently for removal, and do not claim cleanup passed until the
     directory absence check succeeds.
3. Remove any fallback `.harness/` directory unless the user explicitly chose
   `.harness` as the native harness root. Use the same explicit approval,
   removal-command, and absence-check rule for destructive removal.
4. Remove temporary unfold staging directories named by appending `_staging` to
   the native folder name, such as `.codex_staging/`, `.opencode_staging/`, or
   `.claude_staging/`, after verifying their contents were merged into the
   native surface or intentionally discarded. Do not remove native roots such as
   `.codex/`, `.opencode/`, or `.claude/`.
   If `_staging` exists because the selected native root or `.git/config` was
   read-only inside the setup runtime, POST_INIT must not continue until the
   host-finalization commands have run and verification proves the staged files
   are in the real native root and `core.hooksPath` points to the native git
   hooks. Treat a lingering required `_staging` directory as cleanup blocked,
   not as an acceptable active harness surface.
5. Re-run the active project harness provenance scan:

   ```bash
   roots="AGENTS.md CLAUDE.md .cursorrules .aider.conf.yml PROJECT.md WORKFLOW.md memory memory_system.md .codex .opencode .claude"
   existing_roots=""
   for root in $roots; do
     [ -e "$root" ] && existing_roots="$existing_roots $root"
   done
   rg -n -i 'harness_builder|builder|unfold|portable|compatibility|builder-compatible|during init|after unfolding' \
     $existing_roots 2>/dev/null || test "$?" -eq 1
   ```

	   Active project files must not retain setup-package provenance. If
	   `dev_notes/setup_confirmations.md` or any setup transcript contains target
	   absolute paths, builder paths, `harness_builder/`, POST_INIT step logs, or
	   template/source-package references, either rewrite it into a concise
	   project-native activation record or remove it from the active target after
	   the benchmark/run evidence has captured the setup transcript. Do not leave
	   builder provenance in active `dev_notes/`.
	
	   Pre-existing unrelated native files inside roots such as `.codex/`,
	   `.opencode/`, or `.claude/` are not harness files merely because they live
	   near the harness. Classify those hits as accepted pre-existing/user-owned
	   hits unless the operator explicitly approves editing that exact file. Do not
	   rewrite unrelated pre-existing files just to make this grep silent. If any
	   hit remains in an active harness or active project-facing file and is not a
	   documented pre-existing/user-owned exception, cleanup fails: rewrite it to a
	   project-native statement and rerun the scan before continuing. Examples that
	   must not remain in active files: `POST_INIT Step 3b`, `during init`,
	   `after unfolding`, `Source template`, `skill_templates/...`, and references
	   to `harness_builder/`.
6. Re-run memory integrity.
7. Run the project test command.
8. Update the active session-state/status artifact so it no longer says
   post-init is waiting for another confirmation. It should use project-native
   wording such as "Harness activation is complete", name the latest test
   evidence from the current workflow state, and name the next normal
   development/review action. Do not leave `POST_INIT` or setup-process wording
   in active session-state files, and do not leave stale evidence paths that
   contradict the active workflow state.
9. Include `git status --short` in the report.

Report pass/fail for each item. If cleanup cannot finish, stop and report the
last completed check instead of continuing silently.
```

Expected outcome:
The temporary builder package is gone, active harness files remain native, and
the repo is ready for final review/commit.

## Minimal Completion Standard

Do not consider the harness “fully installed” until all of these are true:

- the target platform has a native repo entrypoint
- enforcement is native to the repo/platform
- workflow state updates are native to the repo
- the workflow cycle was explicitly chosen during init (`lite` or `full`)
- the memory mode was explicitly chosen and wired (`AUTO-MEMORY` or `REPO-ONLY`)
- review state matches the intended review policy
- the anti-bypass audit has been completed and its remaining trust boundary is documented
- procedures are discoverable by the target platform
- verification proves cold-start continuity
- final effectiveness review says the harness will work in practice, not just in theory
- final cleanup has removed temporary builder setup input unless this is a
  builder-maintenance repo
