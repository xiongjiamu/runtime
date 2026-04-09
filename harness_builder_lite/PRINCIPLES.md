# Principles for Success

Hard-won lessons from agent-driven software development. Read this after setup
for deeper understanding of WHY the harness works the way it does.

These principles are **reference material** — the setup guide (`harness-init.md`)
and operating docs (CLAUDE.md, WORKFLOW.md) encode them as actionable rules.
Come here when you want the full reasoning behind a rule.

---

### 1. The Behavioral Spec Is the Product
The code is an implementation; the behavioral spec is the portable specification. If the
behavioral spec is complete and accurate, the code can be regenerated. Invest in the spec
from session 1 — don't treat it as documentation written after the fact.

### 2. Save Obsessively — Compaction Is Coming
Context compaction WILL erase your conversation. The only things that survive are files
and PostCompact re-injection (which re-surfaces CLAUDE.md directives). Captain's log,
session state, and gotchas are your lifeline. If you haven't written it to disk, it
never happened. Every 3-4 tool calls without saving -> stop and save now.

### 3. Tests Are the Specification
Tests define correct behavior. Never modify a test to make it pass — if a test fails,
your code is wrong. Read tests BEFORE writing code to understand what's expected.

### 4. Provisional Conclusions Kill Projects
"The platform doesn't support X" — wrong, our usage was wrong (5 sessions wasted).
"The framework has a bug" — wrong, our implementation was missing pieces (4 sessions
wasted). Never propagate a conclusion to prescriptive docs until it's validated. Mark
as `[PROVISIONAL]` and verify before building on it.

### 5. Research Before Implementing
Before implementing a new mechanism, research how it's done elsewhere — reference codebases,
documentation, existing implementations (3-4 targeted queries, 2-3 levels deep). This
research should be step 1 of every milestone, not step 6. Late research is the single
biggest source of rework — you build assumptions that turn out to be wrong.

### 6. The Harness Evolves
`/optimize-harness quick` (at session start) integrates feedback with fact-check and
effectiveness test gates. `/optimize-harness full` (at milestone close) adds structural
review for a lean, effective harness. The effectiveness test: would adding this rule
actually change behavior? Nothing gets deleted — it gets relocated to the right tier.

### 7. Review Everything
+1 (self-review) catches 60% of issues. +2 (external review) catches another 20%.
The remaining 20% are found by integration testing. Skip any layer and bugs compound.

### 8. Design Effective Directives
Rules in operating docs must be **self-contained** — the agent should be able to follow
any directive without reading another file. Include a one-line WHY inline. Historical
evidence (session numbers, root cause narratives) stays in `lessons_learned.md` as source
material for `/optimize-harness quick`, not for the working agent. Skills contain procedures
and classification aids, not history. If a reference is removed and the rule still works,
the reference was unnecessary.

### 9. Update = Rewrite, Not Append
When updating any file — docs, skills, harness configs — read the whole thing first,
then integrate new information into the existing structure. Never tack new sections onto
the end. Appending creates bloat, redundancy, and scattered knowledge. The result should
read as if written fresh with current knowledge, not as original + patches.

### 10. Rules Are Advisory, Hooks Are Law
Written rules (CLAUDE.md, WORKFLOW.md, skills) are **probabilistic** — the agent follows
them ~80% of the time but drops to ~20% when a direct user instruction competes for
attention. Hooks are **deterministic** — they physically block actions regardless of context.

**Implications for harness design**:
- Critical rules (violation = wasted work) -> **hook-enforce**. Written rule is explanation only.
- Advisory rules (violation = suboptimal) -> **lean written rule only**. Accept ~80% compliance.
- More rules != more compliance. Each rule dilutes attention for every other rule.
  CLAUDE.md is an attention budget, not an append-only log.
- Hook health is existential: broken hook = zero enforcement, silently. Test at session start.
- When `/optimize-harness` promotes a lesson: ask "does this need a hook?" BEFORE "where
  should I write this?" (Enforcement classification -> Content classification).

### 11. The Agent Can't Audit Its Own Work
The agent that wrote the code is blind to its own assumptions. Self-review (+1) catches
~60% of issues. External review (+2) catches another ~20%. Test auditing by a separate
agent catches assertion gaps that the test author would never notice. Isolation is not optional.

### 12. Verify, Don't Trust
After deploying to a target environment, VERIFY the correct build is loaded before
running any test. After fixing a bug, VERIFY the fix works (don't just reason about it).
After updating docs, VERIFY cross-document consistency. Trust no output without verification.

### 13. Test Infrastructure Is Product Infrastructure
TEST_PLAN.md files, log capture, deployment verification scripts, and audit trails are
not overhead — they're the foundation of confidence. A test that runs but doesn't capture
output is a test that can't be audited.

### 14. The Harness Extracts Itself — Bidirectionally
`/extract-harness` synchronizes methodology between the current harness and the portable
harness_builder package. The flow is **bidirectional**:
- **Outward**: current harness -> improve templates (fill gaps)
- **Inward**: harness-init -> flag practices from other projects -> ASK user -> user decides

### 15. Observe Before Theorizing
Never hypothesize about why something fails without first observing it fail. Collect
multi-layer data (application timing, API traces, system state) BEFORE forming theories.
Most wrong conclusions come from theorizing based on code reading alone.

### 16. One Idea Per Experiment
During optimization or debugging, isolate exactly one variable per experiment. Mixed
changes make it impossible to attribute results.

### 17. No Premature Verdicts
Don't declare victory without evidence of success, or failure without evidence of
impossibility. "Tests pass" doesn't mean the feature is correct. "It didn't work"
doesn't mean it's impossible. Patience with rigor.

### 18. No Circling
After N failures at the same level, the APPROACH is wrong — not the execution. Each
retry must bring genuinely new data or a fundamentally different method. When circling
is detected: step back, re-observe, change the level of abstraction.

### 19. Establish Facts Before Fixing External-System Bugs
When debugging failures involving external systems, establish facts BEFORE attempting fixes:
1. **Baseline**: Does the reference/stock system exhibit the same behavior?
2. **Observe**: Collect data on BOTH systems — don't theorize from code reading alone.
3. **Hypothesize**: Only after steps 1-2. Each hypothesis must cite observed data.
4. **Time-box**: Max 2 attempts per hypothesis. After 2 failures -> re-observe.
