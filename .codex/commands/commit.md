---
description: "Repo-hygienic commit flow with native gate preflight."
---

# Commit

## Step 1: Inspect and Stage Deliberately

```bash
git status --short
git diff --cached --name-status
```

Prefer explicit `git add <path>` commands. Avoid staging build artifacts, caches, credentials, or local-only files.

## Step 2: Hygiene Check

```bash
git diff --cached --name-only | grep -E '(^build/|^build_out/|^output/|\.o$|\.so$|\.pyc$|\.env$|credentials\.)' && exit 1 || true
git diff --cached --name-only | grep -E '(__pycache__/|\.vscode/|\.idea/)' && exit 1 || true
```

## Step 3: Evidence Checklist

Before preflight, state the knowledge-capture decision:

- gotcha written
- feedback written
- lesson written
- docs/spec updated
- no durable knowledge capture needed, with reason

Expected staged evidence can include `.codex/workflow_state.json`, `dev_notes/test_runs/`, `dev_notes/review_evidence/`, memory updates, and docs updates.

## Step 4: Native Gate

```bash
.codex/git-hooks/pre-commit
```

The hook validates test evidence, review evidence, memory integrity, and staged scope freshness. Do not use `--no-verify`, hook rewiring, or disabled hook paths as a recovery mechanism.

## Step 5: Commit

Draft a concise message focused on why the change exists, then run `git commit -m`.
