# Hook Templates — Model-Agnostic Enforcement

Hooks enforce workflow gates structurally. Without hooks, rules in CLAUDE.md are
"advisory" — the agent may follow them, but competing instructions or context
pressure can override. Hooks make enforcement **structural**: the action is blocked
before it happens, regardless of the agent's reasoning.

## Behavioral Specification (all platforms)

These behaviors should be enforced regardless of platform:

| Trigger | Action | Escalation |
|---------|--------|-----------|
| Source file edited | Track dirty state, count edits | 1-2: gentle → 3-4: firm → 5+: BLOCK |
| Critical domain file edit | Check if research was done | BLOCK if no research reads (Gate 1) |
| Test output detected | Mark tested, reset edit count | If tests pass: set review_pending |
| Test code modified | Set audit pending | Gate 6: requires /test-audit before commit |
| Commit attempted | Verify tests + review + audit | HARD DENY if prerequisites unmet |
| Review skill invoked | Clear review_pending | Reset nudge counter |
| Context compaction | Re-inject CLAUDE.md directives | Keeps rules salient post-compaction |

## Platform Implementations

### Claude Code (recommended — strongest enforcement)

Use `.claude/settings.json` hooks with modular gate files:
- `PreToolUse` — gates that block actions (edit tracking, skill-first, research)
- `PostToolUse` — state tracking (edit counts, test detection, commit gates)  
- `PostCompact` — re-inject CLAUDE.md after context compaction

Reference implementations: `state.cjs`, `commit-gate.cjs`, `edit-test-gate.cjs`

### Git Hooks (any platform)

`pre-commit` hook checks for test and review evidence before allowing commit:
```bash
#!/bin/bash
STATE=".claude/workflow_state.json"
if [ -f "$STATE" ]; then
  # Check test evidence
  LAST_TEST=$(python3 -c "import json; print(json.load(open('$STATE')).get('last_unit_test',''))")
  if [ -z "$LAST_TEST" ]; then
    echo "ERROR: No test evidence found. Run tests before committing."
    exit 1
  fi
  # Check review evidence
  REVIEW_PENDING=$(python3 -c "import json; print(json.load(open('$STATE')).get('review_pending', False))")
  if [ "$REVIEW_PENDING" = "True" ]; then
    echo "ERROR: Review pending. Run /review before committing."
    exit 1
  fi
  # Check test audit (if applicable)
  AUDIT_PENDING=$(python3 -c "import json; d=json.load(open('$STATE')); print(d.get('test_code_pending_audit',False) or d.get('remote_test_pending_audit',False))")
  if [ "$AUDIT_PENDING" = "True" ]; then
    echo "ERROR: Test audit pending. Run /test-audit before committing."
    exit 1
  fi
fi
```

**Note**: Git hooks enforce at commit time but cannot provide real-time nudges
(escalating edit warnings) or track state during the session. For full behavioral
coverage, combine with CI/CD stages or use Claude Code hooks.

### Cursor / Windsurf

Add to `.cursorrules` or system prompt:
```
BEFORE committing: verify tests pass, review complete, no secrets staged.
BEFORE editing domain-critical files: read spec first.
AFTER editing source: run unit tests before any other action.
```
Note: directive-based enforcement is weaker than structural hooks.

### CI/CD (all platforms)

Pipeline stages enforce the same gates:
```yaml
stages:
  - test      # Unit + integration tests must pass
  - review    # Code review required (human or AI)
  - audit     # Test quality audit for new/modified tests
  - deploy    # Only after all gates pass
```
