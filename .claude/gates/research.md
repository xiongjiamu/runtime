# Gates 1-2: Research Before Runtime Edits

**Gate 1** fires when editing domain-critical runtime code in `src/runtime/`, especially stream, device, event, memory, or scheduler paths.

**Gate 2** fires when a fix attempt did not solve the problem.

## Action Required

### Gate 1
1. Use `/research` to understand the current runtime behavior before editing.
2. Capture findings in `investigations/<topic>.md`.
3. For non-obvious fixes, cite the evidence source in code comments or commit notes.

### Gate 2
1. Stop guessing.
2. Update the evidence file with what the failed attempt taught you.
3. Re-read relevant code, tests, and design notes before the next change.
4. Change method or hypothesis, not just effort.

## Why This Exists

Runtime refactors are easy to destabilize when they are driven by intuition instead of observed behavior. Evidence first prevents drift and wasted debug loops.
