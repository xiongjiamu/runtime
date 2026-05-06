# Runtime Design Decisions

## Harness M0

- Primary native agent platform is Codex.
- `AGENTS.md` remains the resident entrypoint because it already existed and is auto-loaded by Codex.
- `.codex/` is harness-owned because it was absent before init.
- Memory mode is REPO-ONLY because no Codex persistent agent-side memory surface is proven for this repo.
- Native git gate is the local enforcement layer. Runtime hooks are not enabled without real firing proof.
