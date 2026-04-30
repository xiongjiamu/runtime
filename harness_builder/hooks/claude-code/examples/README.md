# Hooks Examples

This directory holds **reference examples** of hook patterns that are too
domain-specific to ship as ready-to-wire defaults. Files here are NOT
registered in `.claude/settings.json` — adopters copy, customize, and
register them individually.

## When to put a hook here vs. in the parent `claude-code/` directory

| Property | `claude-code/<hook>.cjs` (wired) | `claude-code/examples/<hook>.cjs` |
|----------|----------------------------------|-----------------------------------|
| Mechanism | Generic — works for any project | Project-specific — needs adopter data |
| Ships wired | Yes (`settings.json.template` registers it) | No — adopter must copy + register |
| Adopter touches code | Rarely — only PORTING NOTE knobs | Always — fills in domain maps / regexes |
| Smoke test useful out of box | Yes | No (empty maps → silent no-op) |

If a hook can do something useful with zero adopter customization, it goes
in the parent dir. If it requires the adopter to author the data that
makes it work (allowlists, file-to-spec mappings, domain regexes), it
belongs here.

## Current examples

| File | Pattern | Adopter task |
|------|---------|--------------|
| `recall-gate.cjs` | Soft nudge to read a mapped spec/design file before editing matched src files | Fill in `FILE_TO_SPEC`, `SUBSYS_TO_SPEC`, and the `RUNTIME_SRC_RE` / `SPEC_RE` patterns; add `spec_reads: {}` to `state.cjs` DEFAULT_STATE |

## Adoption flow

For each example you want to use:

1. **Read the example file's docstring** end-to-end. The header lists what's
   generic (port verbatim), what's project-specific (must edit), and the
   recipe for adopting.
2. **Copy** the file from `examples/` to the install location every other
   builder hook uses — `.claude/hooks/workflow/<name>.cjs` per
   `infra_templates/INDEX.md`. Do not edit the example in-place — keep
   the example clean for future re-reference.
3. **Adjust the require path** for any sibling lib the example needs
   (`require('../state.cjs')` → `require('./state.cjs')` after the move).
   The example file ships with parent-relative paths because that's what
   resolves from `examples/`; the docstring's adoption recipe lists the
   exact lines to update.
4. **Edit** the project-specific constants for your layout.
5. **Add state fields** the example uses to your `state.cjs DEFAULT_STATE`
   (the example docstring lists them).
6. **Smoke-test by hand** with the snippet at the bottom of the example
   file (pretend-events piped via `echo … | node …`). NOTE: with
   shipped-empty data maps, the smoke test is silent until you fill at
   least one entry — see the example's docstring step 3.
7. **Register** the hook in `.claude/settings.json` by adding a block to
   the appropriate event(s) — examples are NOT pre-registered in
   `infra_templates/settings.json.template`. Use the template as a
   reference for the JSON shape (matchers, command path, statusMessage,
   timeout).

## Authoring new examples

When a new pattern is too project-specific to wire by default but useful
enough to share:

1. Place under `claude-code/examples/<name>.cjs`.
2. Header MUST contain: (a) why-it-ships-as-example rationale, (b) what's
   generic vs. project-specific, (c) adoption recipe (numbered steps),
   (d) state fields required.
3. Inline a smoke-test snippet at the bottom (commented-out shell block).
4. Add a row to the *Current examples* table above.
5. Do NOT add the example to `settings.json.template` — only wired hooks
   appear there.
