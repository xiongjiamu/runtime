/**
 * Memory canonical-side classifier — SSOT for the Memory Sync Rule.
 *
 * Single source of truth consumed by (some shipped in subsequent commits —
 * sequencing libs-first):
 *   - hooks/claude-code/memory-sync-gate.cjs (PostToolUse auto-sync)
 *   - workflow/memory_sync_rule.md (shell sync_memory function)
 *   - skill_templates/resume/SKILL.md (Step 9b bootstrap drift classifier)
 *   - skill_templates/lint-memory/SKILL.md (Check 7 mirror drift audit)
 *
 * Without this module, the rule lives in 4 places (a JS function in
 * memory-sync-gate.cjs and three near-identical shell `case` statements in
 * the docs/skills above). Classifying the same filename set four different
 * ways is exactly the drift-risk SSOT extraction prevents.
 *
 * The rule (per builder's memory_system.md §Canonical-Ownership Rule):
 *   - `MEMORY.md`            → auto-canonical (auto-save appends §Preferences)
 *   - `MEMORY_INDEX.md`      → auto-canonical (T0 identity tier)
 *   - `feedback_*.md`        → auto-canonical (auto-memory save pattern writes here)
 *   - `lessons_learned*.md`  → repo-canonical, sync-skipped (table row 65:
 *                              "Repo | Not synced" — repo is authoritative,
 *                              auto-memory mirror NEVER created. Caller-side
 *                              SKIP filter excludes these from sync_memory.)
 *   - everything else (.md)  → repo-canonical (human/harness curated)
 *
 * Adding a new split: edit BOTH `canonicalSide()` below AND the table in
 * workflow/memory_sync_rule.md. The table is the human-readable
 * documentation; this function is the programmatic enforcer.
 *
 * Scope: flat `.md` basenames only. Subdirectories, non-.md files, and
 * `README.md` are OUT of scope (handled by callers via SKIP sets).
 *
 * PORTING NOTE: this module is platform-agnostic. The "auto" side maps to
 * whatever platform-specific auto-memory directory `getAutoMemoryDir()`
 * (in `auto-memory-path.cjs`) resolves to. On REPO-ONLY platforms (where
 * `getAutoMemoryDir()` returns null), callers should treat all sides as
 * repo-canonical and skip the sync mechanism entirely.
 */

'use strict';

/**
 * Classify a flat memory-file basename.
 * @param {string} basename e.g. 'MEMORY.md', 'feedback_testing.md', 'gotchas.md'
 * @returns {'auto'|'repo'} which side is canonical
 */
function canonicalSide(basename) {
  if (basename === 'MEMORY.md') return 'auto';
  if (basename === 'MEMORY_INDEX.md') return 'auto';
  // Require .md suffix on prefix-matched cases — defensive against a caller
  // accidentally passing a directory basename (e.g. `feedback_compiled`)
  // through the classifier. SKIP sets in memory-sync-gate/lint-memory/resume
  // already filter non-.md inputs upstream, but keeping the classifier
  // honest is cheap.
  if (basename.startsWith('feedback_') && basename.endsWith('.md')) return 'auto';
  // lessons_learned*.md is repo-canonical AND sync-skipped (memory_system.md
  // table row 65: "Not synced" mirror). Returning 'repo' is correct for the
  // canonical question; the caller-side SKIP filter (e.g., the case
  // statement in memory_system.md sync_memory) is what excludes them from
  // the sync mechanism.
  return 'repo';
}

// ── CLI entry (used by shell callers in workflow/memory_sync_rule.md /
// skill_templates/resume/SKILL.md / skill_templates/lint-memory/SKILL.md) ──
// Usage:
//   node memory-canonical.cjs classify <basename>
//     → prints 'auto' or 'repo' to stdout, exit 0
//   node memory-canonical.cjs classify-many            (reads basenames from stdin, one per line)
//     → prints '<basename>\t<side>' per line, exit 0
//       (use this in a shell loop to avoid per-file node startup cost)
if (require.main === module) {
  const arg = process.argv[2];
  if (arg === 'classify') {
    const basename = process.argv[3];
    if (!basename) {
      console.error('Usage: node memory-canonical.cjs classify <basename>');
      process.exit(2);
    }
    console.log(canonicalSide(basename));
    process.exit(0);
  } else if (arg === 'classify-many') {
    // Batch mode — amortizes node startup across many lookups. Callers that
    // classify a whole canonical set (often ~30 files) should prefer this.
    let buf = '';
    process.stdin.setEncoding('utf-8');
    process.stdin.on('data', chunk => { buf += chunk; });
    process.stdin.on('end', () => {
      for (const line of buf.split('\n')) {
        const f = line.trim();
        if (!f) continue;
        console.log(`${f}\t${canonicalSide(f)}`);
      }
      process.exit(0);
    });
  } else {
    console.error('Usage: node memory-canonical.cjs classify <basename>');
    console.error('       node memory-canonical.cjs classify-many   (stdin: basenames, one per line)');
    process.exit(2);
  }
}

module.exports = { canonicalSide };
