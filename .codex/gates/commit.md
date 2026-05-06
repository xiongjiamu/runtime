# Gate 8: Pre-Commit Checklist

Triggered before `git commit`.

## Required

- Relevant UT evidence was recorded through `/test-unit`.
- Self-review and external review were completed for verification-relevant changes.
- Memory integrity is clean when memory or retrieval surfaces changed.
- Knowledge-capture decision is explicit.
- No build artifacts, caches, credentials, or large generated binaries are staged.

## Enforcement

Run `.codex/git-hooks/pre-commit`. Git also runs `.codex/git-hooks/prepare-commit-msg`, which routes to the same gate so `git commit --no-verify` is still checked.
