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
`infra_templates/hooks/porting_guide.md`, but that guidance is scattered across
files and easy for a setup agent to apply incompletely.

This file turns native unfolding into an explicit post-init workflow the user
can run on any platform.

## Design Rationale

This builder uses a Claude-shaped harness layout as the **portable base**.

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
- Claude-shaped harness init is the portable base
- native unfolding is explicit
- human-driven verification closes the gap

## How To Use

This file is for the **human operator**. Use it **after** `harness-init.md`.

Run it one step at a time:
1. read the next step
2. copy only that step's `User prompt`
3. send it to the agent
4. inspect the result
5. only then continue to the next step

Before moving past Step 1, verify that init produced an explicit workflow-mode choice:
- `lite`
- `full`

If that choice was never made explicitly, stop and correct that gap before continuing.

Each step contains:
- Goal
- User prompt
- Expected outcome

## Step 1: Identify Native Surfaces

Goal:
Map the target platform's native surfaces and compare them against the current
portable harness.

User prompt:
```text
Read harness_builder_lite/harness-init.md and harness_builder_lite/POST_INIT.md.
Do not change code yet.

Also read the platform/porting guidance that already exists in the builder,
including:
- harness_builder_lite/infra_templates/hooks/porting_guide.md
- harness_builder_lite/infra_templates/INDEX.md
- harness_builder_lite/skill_templates/INDEX.md

Identify this platform's native:
1. repo auto-load entrypoint
2. workflow/skill discovery path
3. enforcement mechanism
4. workflow state update mechanism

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

Do not rely on chat convention alone.

After implementation, explain exactly how the workflow state changes for:
- source change
- successful test run
- self review complete
- external review complete
- commit gate evaluation
```

Expected outcome:
The repo contains native state update commands, not just documentation.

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

After implementation, run a smoke test that proves the native enforcement blocks
when prerequisites are missing and passes when they are satisfied.
```

Expected outcome:
Real enforcement exists, depends on native state updates, and is verified.

## Step 5: Tighten Review Semantics

Goal:
Ensure “review complete” matches the actual intended review policy.

User prompt:
```text
Model review state explicitly.

I want the workflow truth to distinguish:
- self review (+1)
- external review (+2)
- whether both are fresh relative to the latest edit

If the harness says +1/+2, the native commit gate must enforce +1/+2 rather
than a single boolean.
```

Expected outcome:
The state file and commit gate reflect the real review policy.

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
3. whether test success can be marked complete without a real test execution record
4. whether the commit gate trusts state flags blindly without checking enough provenance
5. whether docs overclaim enforcement beyond what the repo can actually prove

Then implement the strongest practical mitigation for this platform.

Priorities:
1. self review and external review should not collapse into the same mechanical action
2. external review should require separate reviewer provenance or explicit human-authenticated metadata
3. test completion should require stronger evidence than a bare boolean when the platform can support it
4. commit gating should reject missing or malformed provenance for required checks
5. docs should state the trust boundary honestly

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
2. Add a native discovery path or router so future sessions can find and use it.
3. Document:
   - where the portable procedures live
   - how the target platform should discover or invoke them
   - which procedures are mandatory
```

Expected outcome:
The platform has a practical procedure discovery path.

## Step 7: Verify Native Unfolding

Goal:
Prove the harness is fully unfolded for the target platform.

User prompt:
```text
Run a post-init verification pass for the native unfolded harness.

Check:
1. native entrypoint exists and points to the right files
2. native enforcement is active
3. native workflow state commands exist and work
4. review semantics match the intended +1/+2 policy
5. portable artifacts are clearly marked as portable, not primary
6. a future cold-start session on this platform would reliably find the harness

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
Review the effectiveness of the unfolded harness memory system.

Answer:
- what problem it is supposed to solve
- whether the current implementation will actually solve it on this platform
- what is still weak, missing, or too manual
- what the next highest-value fix would be

Do not just restate the files that exist.
Judge whether the memory system will actually preserve and retrieve useful knowledge in future sessions.
```

Expected outcome:
A concrete memory-system effectiveness review.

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

## Minimal Completion Standard

Do not consider the harness “fully installed” until all of these are true:

- the target platform has a native repo entrypoint
- enforcement is native to the repo/platform
- workflow state updates are native to the repo
- the workflow cycle was explicitly chosen during init (`lite` or `full`)
- review state matches the intended review policy
- the anti-bypass audit has been completed and its remaining trust boundary is documented
- procedures are discoverable by the target platform
- verification proves cold-start continuity
- final effectiveness review says the harness will work in practice, not just in theory
