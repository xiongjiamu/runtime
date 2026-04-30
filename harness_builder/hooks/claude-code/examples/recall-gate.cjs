#!/usr/bin/env node
/**
 * Recall Gate -- REFERENCE EXAMPLE (not wired by default).
 *
 * This file is a TEMPLATE / WORKED EXAMPLE for adopters who want a
 * domain-specific recall gate. Unlike `recall-inject.cjs` (which is
 * generic, ships ready-to-wire, and does ambient keyword-overlap recall
 * from MEMORY_INDEX.md), `recall-gate.cjs` is INHERENTLY project-specific:
 * its value is in mapping concrete source files to the spec / design / doc
 * files an adopter must read before editing them.
 *
 *   ┌────────────────────┬─────────────────────────────┬──────────────────┐
 *   │ Hook               │ Mechanism                   │ Customization    │
 *   ├────────────────────┼─────────────────────────────┼──────────────────┤
 *   │ recall-inject.cjs  │ Token-overlap vs            │ Generic;         │
 *   │ (wired)            │ MEMORY_INDEX.md             │ index-driven     │
 *   │                    │                             │                  │
 *   │ recall-gate.cjs    │ src-file -> spec-file       │ Domain-specific; │
 *   │ (this file -- ex.) │ allowlist + spec-read       │ adopters fill    │
 *   │                    │ tracking                    │ FILE_TO_SPEC     │
 *   └────────────────────┴─────────────────────────────┴──────────────────┘
 *
 * Why it ships as an example, not a wired hook:
 *   The FILE_TO_SPEC and SUBSYS_TO_SPEC maps below MUST be authored by
 *   the adopter for their specific subsystem layout and spec convention.
 *   Shipping a wired-but-empty hook would produce zero nudges (every
 *   `lookupSpec()` returns null) -- silent dead weight. Shipping a wired
 *   hook with example data would produce wrong nudges. Examples + adopt-
 *   then-wire is the cleaner pattern.
 *
 * What IS generic (port verbatim):
 *   - The state-tracking shape (`spec_reads: { [basename]: ISO_ts }`)
 *   - The PostToolUse Read recording path
 *   - The PreToolUse Edit|Write|MultiEdit nudge path
 *   - The "soft nudge, never deny" stance (research-gate or design-gate
 *     are the harder gates; this one is just a reminder)
 *   - The HW_CRITICAL skip pattern (avoid double-nudging when a stricter
 *     gate already covers the file)
 *
 * What is PROJECT-SPECIFIC (must be edited):
 *   - SPEC_RE: the path pattern your spec files follow
 *   - RUNTIME_SRC_RE: the path pattern your runtime/library source follows
 *   - HW_CRITICAL: file basename pattern your harder gate already covers
 *     (set to `/$.^/` if you have no such overlap)
 *   - FILE_TO_SPEC: src-basename -> [spec-files] map
 *   - SUBSYS_TO_SPEC: src-subsystem -> [spec-files] fallback map
 *
 * Adoption recipe:
 *   1. Copy this file to `.claude/hooks/workflow/recall-gate.cjs` (the
 *      install location every other builder hook uses, per
 *      infra_templates/INDEX.md). The `examples/` segment is dropped.
 *   2. Change `require('../state.cjs')` (line near the top) to
 *      `require('./state.cjs')` -- after the move, state.cjs is a sibling,
 *      not a parent. The example file ships with the parent path because
 *      that's where state.cjs lives RELATIVE TO `examples/`; ignoring this
 *      step makes the hook crash silently on every invocation with
 *      `Cannot find module '../state.cjs'`.
 *   3. Edit the five PROJECT-SPECIFIC constants above for your layout.
 *      Smoke-test by hand-piping a fake PreToolUse event for one of your
 *      mapped files (see test snippet at the bottom of this file).
 *      NOTE: with empty FILE_TO_SPEC / SUBSYS_TO_SPEC, the smoke test
 *      produces no visible output -- `lookupSpec()` returns null so the
 *      Edit branch silently exits. Add at least one entry matching the
 *      smoke-test path before testing.
 *   4. Add the registration block to `.claude/settings.json`:
 *      - PostToolUse matcher Read              -> recall-gate.cjs
 *      - PreToolUse matcher Edit|Write|MultiEdit -> recall-gate.cjs
 *      (See `infra_templates/settings.json.template` for the JSON shape;
 *      the template does NOT include recall-gate by default -- you add it.)
 *   5. Add `spec_reads: {}` to `state.cjs` DEFAULT_STATE (without it the
 *      first invocation reads `state.spec_reads === undefined`, the
 *      defensive fallback at line ~150 below would treat it as empty
 *      anyway, but declaring it keeps the schema honest).
 *   6. Verify: edit a mapped file, expect a nudge naming the spec(s) you
 *      haven't Read this session.
 *
 * State (must add to your `state.cjs` DEFAULT_STATE):
 *   spec_reads: {} -- map of basename -> ISO timestamp of most-recent Read.
 *
 * The example data below is illustrative only. It maps generic/synthetic
 * subsystem names to generic/synthetic spec filenames so the structure is
 * apparent. Replace with YOUR project's actual mapping before wiring.
 */
const path = require('path');
const { readState, updateState, readInput, emit } = require('../state.cjs');

// ─── PROJECT-SPECIFIC CONSTANTS (edit these) ─────────────────────────

// Match paths to your spec files -- the regex captures the spec basename
// in group 1, which is also the key used in FILE_TO_SPEC values.
// EXAMPLE shape: numbered spec files like `spec/01_lifecycles.md`,
// `spec/04_memory.md`. Adapt to your actual layout.
const SPEC_RE = /(?:^|\/)spec\/(\d{2}_[a-z_]+\.md)$/;

// Match the runtime / library source paths the gate should fire for.
// EXAMPLE shape: `src/<subsystem>/**/*.{cc,cpp,c,h,hpp}` (single canonical
// layout — keep RUNTIME_SRC_RE consistent with the lookupSpec subsystem
// parser at the bottom of this file). Adapt to your actual layout; if
// your code lives under multiple roots (`src/`, `include/`, `lib/`),
// extend the regex AND the lookupSpec subsystem parser to match.
const RUNTIME_SRC_RE = /\bsrc\/[^/]+\/.*\.(?:cc|cpp|c|h|hpp)$/;

// Files already covered by a STRICTER gate (research-gate, design-gate,
// or similar HARD-DENY gate). Skip those here to avoid double-nudging.
// Set to `/(?!)/` (never matches) if you have no overlap.
const HW_CRITICAL = /(?!)/;

// src basename -> [spec files] map. EXAMPLE entries are illustrative;
// replace with your actual project's source-to-spec mapping.
const FILE_TO_SPEC = {
  // 'core_module.cc':     ['01_lifecycles.md'],
  // 'driver_bridge.cc':   ['02_execution.md', '08_driver_contract.md'],
  // 'memory_pool.cc':     ['04_memory.md'],
  // 'sync_event.cc':      ['03_synchronization.md'],
};

// Fallback: src-subsystem -> [spec files]. Used when a basename isn't in
// FILE_TO_SPEC (e.g., a newly added file under a known subsystem).
const SUBSYS_TO_SPEC = {
  // 'core':   ['01_lifecycles.md'],
  // 'driver': ['08_driver_contract.md'],
  // 'memory': ['04_memory.md'],
  // 'sync':   ['03_synchronization.md'],
};

// ─── END PROJECT-SPECIFIC -- code below is generic ───────────────────

function lookupSpec(filePath) {
  const base = path.basename(filePath);
  if (FILE_TO_SPEC[base]) return FILE_TO_SPEC[base];
  // Fallback: parse subsystem from .../src/<subsys>/file
  const m = filePath.match(/\/src\/([^/]+)\//);
  if (m && SUBSYS_TO_SPEC[m[1]]) return SUBSYS_TO_SPEC[m[1]];
  return null;
}

function main() {
  const input = readInput();
  const event = input.hook_event_name || '';
  const tool = input.tool_name || '';
  let toolInput = input.tool_input || {};
  if (typeof toolInput === 'string') {
    try { toolInput = JSON.parse(toolInput); } catch { toolInput = {}; }
  }
  const filePath = toolInput.file_path || '';

  // PostToolUse Read: record spec reads.
  if (event === 'PostToolUse' && tool === 'Read' && filePath) {
    const m = filePath.match(SPEC_RE);
    if (m) {
      updateState(state => {
        if (!state.spec_reads || typeof state.spec_reads !== 'object') {
          state.spec_reads = {};
        }
        state.spec_reads[m[1]] = new Date().toISOString();
      });
    }
    return;
  }

  // PreToolUse Edit|Write|MultiEdit: nudge if mapped spec(s) not Read.
  if (event === 'PreToolUse' &&
      (tool === 'Edit' || tool === 'Write' || tool === 'MultiEdit') &&
      filePath) {
    if (!RUNTIME_SRC_RE.test(filePath)) return;
    // Stricter gate covers HW-critical files -- skip to avoid double-nudging.
    if (HW_CRITICAL.test(filePath)) return;

    const specs = lookupSpec(filePath);
    if (!specs) return;

    const state = readState();
    const reads = (state.spec_reads && typeof state.spec_reads === 'object')
      ? state.spec_reads : {};
    const missing = specs.filter(m => !reads[m]);
    if (missing.length === 0) return;

    const base = path.basename(filePath);
    const list = missing.map(m => `spec/${m}`).join(', ');
    emit(
      `[Recall] Editing ${base} but haven't read ${list} this session. ` +
      `Consider reading before editing -- the spec documents invariants the ` +
      `code must satisfy. (Soft nudge, not blocking. Proceeds if you've ` +
      `already loaded context elsewhere.)`
    );
    return;
  }
}

try { main(); } catch (e) { console.error('recall-gate error:', e.message); }

/* ─── Smoke test snippet (run by hand after editing constants) ───────
 *
 * # Prerequisite: add at least one entry to FILE_TO_SPEC matching the
 * # smoke-test path -- e.g. 'memory_pool.cc': ['04_memory.md']
 *
 * # 1. Pretend you're editing a mapped file -- expect a nudge:
 * echo '{"hook_event_name":"PreToolUse","tool_name":"Edit",
 *        "tool_input":{"file_path":"src/memory/memory_pool.cc"}}' | \
 *   node .claude/hooks/workflow/recall-gate.cjs
 *
 * # 2. Now "read" the spec, then re-try the edit -- expect silence:
 * echo '{"hook_event_name":"PostToolUse","tool_name":"Read",
 *        "tool_input":{"file_path":"spec/04_memory.md"}}' | \
 *   node .claude/hooks/workflow/recall-gate.cjs
 * echo '{"hook_event_name":"PreToolUse","tool_name":"Edit",
 *        "tool_input":{"file_path":"src/memory/memory_pool.cc"}}' | \
 *   node .claude/hooks/workflow/recall-gate.cjs
 *
 * Expected: nudge first, silent second (spec_reads now contains
 * '04_memory.md').
 */
