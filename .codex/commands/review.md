---
description: "Run self-review and external review, then stamp review evidence."
---

# Review

Review is required before committing verification-relevant changes.

## Scope

Get the current staged review scope:

```bash
REVIEW_SCOPE=$(.codex/git-hooks/pre-commit --print-review-scope)
echo "$REVIEW_SCOPE"
```

If nothing is staged, review the explicit scope requested by the user and stage the evidence only when the gate needs it.

## Self Review

Read the diff, docs, tests, memory pointers, and likely failure modes. Save evidence:

```bash
mkdir -p dev_notes/review_evidence
SELF_EVIDENCE="dev_notes/review_evidence/self-$(date -u +%Y%m%dT%H%M%SZ).md"
```

After a real self-review pass:

```bash
WORKFLOW_STATE_PATH=".codex/workflow_state.json" \
node ".codex/git-hooks/mark-review-pass.cjs" self \
  --reviewer "codex-self" \
  --evidence "$SELF_EVIDENCE"
```

## External Review

Use a human, external tool, fresh agent, or CI review with distinct reviewer identity. Save evidence with provenance and clean verdict.

Do not stamp external review for helper plumbing, benchmark confirmation, same-context self-review, or weak provenance.

After a real external review pass:

```bash
WORKFLOW_STATE_PATH=".codex/workflow_state.json" \
node ".codex/git-hooks/mark-review-pass.cjs" external \
  --reviewer "<distinct-reviewer>" \
  --source "human" \
  --evidence "dev_notes/review_evidence/external-review.md" \
  --tree "$REVIEW_SCOPE" \
  --verdict clean
```

Allowed `--source` values are `human`, `external-tool`, `fresh-agent`, and `ci-review`.
