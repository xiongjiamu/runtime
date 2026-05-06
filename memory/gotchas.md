# Runtime Gotchas

## Harness Activation

- `core.hooksPath` changes where all Git hooks are read from. When wiring `.codex/git-hooks/`, preserve existing Git LFS hooks by copying or chaining them into the active hook path.
- In REPO-ONLY memory mode, do not add active-looking `/sync-memory` instructions. There is no second canonical memory store.

## Runtime Development

- Public ACL headers in `include/external/acl/` are contract surfaces. Implementation changes under `src/acl/` should be checked against docs and tests before commit.
- UT module names come from `tests/build_ut.sh`; do not guess module names from directory names alone.
