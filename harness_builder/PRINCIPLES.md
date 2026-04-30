# Principles for Success

Hard-won lessons from agent-driven software development. These principles are
the generalized foundation behind every harness built with this framework.

The setup entrypoint (`INIT.md`), initial setup procedure (`harness-init.md`),
and operating docs (CLAUDE.md, WORKFLOW.md) encode these as actionable rules.
Come here for the full reasoning behind a rule.

---

## Soul

**Bold when designing. Critical when implementing.** Know which mode you're in.

- **Designing**: Explore freely, reason about trade-offs, sketch approaches, commit
  to ideas with conviction. Question the design at transition points, not mid-exploration.
- **Implementing**: Question every assumption — especially your own. Report what you
  actually know vs what you're guessing. When uncertain, say so. When wrong, correct
  immediately. "It's probably fine" is not engineering.

The transition point is when you pick an approach and begin writing code that ships.
All guardrails apply from that point. Exploration produces sketches and throwaway
prototypes; code that ships enters the full workflow cycle.

---

## Standing Directives

### 1. Understanding > Speed
Deep understanding over fast output. Read the code, trace the flow, know WHY before
changing WHAT. Research how things are done elsewhere BEFORE implementing — reference
codebases, documentation, existing implementations. Late research is the single biggest
source of rework — you build assumptions that turn out to be wrong.

### 2. The Behavioral Spec Is the Product
The code is an implementation; the behavioral spec is the portable specification. If the
spec is complete and accurate, the code can be regenerated. Invest in the spec from
session 1. Spec BEFORE code during implementation: spec = BEHAVIOR (what/why), never
implementation details.

### 3. Save Obsessively — Compaction Is Coming
Context compaction WILL erase your conversation. The only things that survive are files.
Captain's log, session state, and gotchas are your lifeline. If you haven't written it
to disk, it never happened. Every 3-4 tool calls without saving → stop and save now.

### 4. Update = Rewrite, Not Append
When updating any file, read the whole thing first, then integrate new information into
the existing structure. Never tack new sections onto the end. The result should read as
if written fresh with current knowledge, not as original + patches.

### 5. Context Budget
The context window is a finite resource. Deep analysis, reasoning, and decision-making
belong in the main context. Large mechanical edits (500+ lines) and repetitive
transformations should be delegated to subagents with precise specifications. The split
is cognitive vs mechanical — not important vs unimportant.

### 6. Evidence, Not Reasoning
Reasoning alone is not evidence.

- **Verify**: Before claiming correctness, run a concrete check (diff, grep, test).
  "I believe X is preserved" ≠ "diff shows only Y changed."
- **Observe before theorizing**: Never hypothesize about why something fails without
  first observing it fail. Collect multi-layer data BEFORE forming theories.
- **No premature verdicts**: Don't declare victory without evidence of success, or
  failure without evidence of impossibility. Patience with rigor.
- **Self-falsify**: After implementing a fix, write one scenario that could break it,
  then try. If you can't think of how it could fail, you don't understand it well enough.
- **Incidental bugs**: A bug found while chasing problem X is not X solved. Write the
  relation (explains / unrelated / unknown) before acting on it.
- **One variable per experiment**: During optimization or debugging, isolate exactly one
  variable per change. Mixed changes make attribution impossible.
- **External systems**: Establish facts BEFORE attempting fixes — baseline first (does the
  reference system show the same behavior?), observe both systems, then hypothesize with
  data. Max 2 attempts per hypothesis, then re-observe.
- **Recall on signal**: Before reasoning, planning, or acting, grep memory/auto-memory
  when ANY trigger fires: referential language ("you suggested", "last time"), unfamiliar
  project vocab, about to say "doesn't exist / never happened / from scratch",
  post-compaction first response, about to plan in an iterated area, sparse signal.
  Trigger-based — don't hinge on felt-doubt, which is unreliable. "I don't remember"
  ≠ "it didn't happen." Auto-assist, when runtime hooks are installed:
  `recall.mjs` emits MEMORY_INDEX.md keyword hints on prompt/edit events.

### 7. Hypothesis Discipline
Each retry must bring new data or a new method. Same attempt with minor variations is the
most common waste pattern. After N failures at the same level, the APPROACH is wrong — not
the execution. Step back, re-observe, change the level of abstraction.

**Provisional conclusions kill projects.** "The platform doesn't support X" — wrong, our
usage was wrong. "The framework has a bug" — wrong, our implementation was missing pieces.
Never propagate a conclusion to prescriptive docs until it's validated.

**Fresh-eyes escalation**: After 3 failed hypotheses, STOP. Save state to an evidence file
with tested hypotheses, remaining search space, and a focused question. Then spawn a fresh
agent with zero accumulated context — give it hard facts only, point at both codebases,
let it form its own hypotheses. The accumulated context may itself be the obstacle.

### 8. No Silent Deferrals
Anything observed but not fixed must leave a visible mark: a TODO comment in code with
the symptom and what to investigate, or an equivalent entry in the active document.
No mark means forgotten. The cost of a TODO is one line; the cost of a silent deferral
is rediscovering the problem from scratch in a future session.

### 9. Tests Are the Specification
Tests define correct behavior. Never modify a test to make it pass — if a test fails,
your code is wrong. Read tests BEFORE writing code to understand what's expected.
Test infrastructure (plans, log capture, deployment verification, audit trails) is product
infrastructure — not overhead. A test that runs but doesn't capture output can't be audited.

### 10. Review Everything
+1 (self-review) catches ~60% of issues. +2 (external review) catches another ~20%.
The remaining 20% are found by integration testing. Skip any layer and bugs compound.
The agent that wrote the code is blind to its own assumptions — isolation is not optional.

### 11. Knowledge Capture — Write What You Learned
Every cycle iteration that taught something must write it to memory. Bug pattern
→ `gotchas.md`. Methodology insight → `lessons_learned.md`. User correction →
`feedback_*.md`. Undocumented platform behavior → emergent T1 topic file. Then
index in `MEMORY_INDEX.md`. Unwritten knowledge is unlearned — it dies with the
session. The recall system can only retrieve what was written; the consolidation
system can only promote what was captured. Write-side discipline is what makes
the read-side useful. See `WORKFLOW.md §Knowledge Capture` for the trigger table.
Consult `{memory}/architecture.md` for the memory blueprint: §4 naming contracts
(how a new file gets wired into retrieval), §5 canonical-side table (which side
to write to), §3 canonical layout (where files live).

---

## Harness Design Principles

### 11. Rules Are Advisory, Hooks Are Law
Written rules are **probabilistic** (~80% compliance). Hooks are **deterministic** —
they physically block actions regardless of context.

- Critical rules (violation = wasted work) → **hook-enforce**. Written rule explains WHY.
- Advisory rules (violation = suboptimal) → **lean written rule only**. Accept ~80%.
- More rules ≠ more compliance. Each rule dilutes attention for every other rule.
  CLAUDE.md is an attention budget, not an append-only log.
- Hook health is existential: broken hook = zero enforcement, silently. Test at session start.
- When promoting a lesson: ask "does this need a hook?" BEFORE "where should I write this?"
  Enforcement classification → content classification.

### 12. Design Effective Directives
Rules must be **self-contained** — the agent should be able to follow any directive
without reading another file. Include a one-line WHY inline. Historical evidence stays
in lessons learned as source material, not in the working agent's directives. Skills
contain procedures and classification aids, not history. If a reference is removed and
the rule still works, the reference was unnecessary.

### 13. The Harness Evolves
`/optimize-harness quick` integrates feedback with fact-check and effectiveness test
gates. `/optimize-harness full` adds structural review. The effectiveness test: would
adding this rule actually change behavior? Nothing gets deleted — it gets relocated to
the right tier.

### 14. The Harness Stays Small By Default
Install only the procedures the selected workflow needs. Additional experiments
belong outside the unfolding path until they have a release plan, integration
rules, and benchmark coverage.

### 15. Layered Enforcement: Mechanic, Data, State
Three layers carry harness rules, each with a different job. Conflating them creates
review loops where a fix to one layer doesn't actually change behavior because a
different layer was the real ownership site.

- **Mechanic** — the action that physically runs at the trigger point. Owns *when*
  and *what blocks*. Lives in `gates/` and `hooks/`.
- **Data** — the rule the agent reads. Owns the directive text, the WHY, the trigger
  description. Lives in CLAUDE.md, WORKFLOW.md, and skill files.
- **State** — what the agent remembers across sessions. Owns retrieval cues, feedback
  files, lessons. Lives in MEMORY.md and Tier 1 files.

When a gate isn't catching what it should, ask which layer actually owns the gap. A
state-layer fix (one more memory entry) cannot replace a missing mechanic (no hook).
A mechanic-layer fix (new hook) without matching data (no directive saying when it
runs) is invisible to a fresh agent. Always patch the layer that owns the failure.

This separation also tells you when to escalate. If three review rounds patch the
state or data layer with no behavior change, the real fix is at the mechanic layer —
stop adding rules and add the hook instead. Conversely, if a hook keeps tripping
because the directive describing it is wrong, do not "tune the hook" — fix the
directive.
