#!/usr/bin/env node
// Post-Compaction CLAUDE.md Re-Injection
// Platform: Claude Code (.claude/hooks/workflow/) — uses PostCompact event
//
// PROBLEM THIS SOLVES:
// After compaction, the conversation summary dominates the agent's attention
// and the standing directives in CLAUDE.md (gates, skill triggers, workflow
// rules) fade into "familiar wallpaper" — present in the system prompt but
// not load-bearing in the moment. Real-world symptoms: skipped TEST_PLAN.md
// reads, missed gate triggers, jumped-to conclusions because the methodology
// rules were structurally available but not attentionally salient.
//
// HOW IT WORKS:
//   PostCompact:
//     - Reads CLAUDE.md from the repo root
//     - Emits it as additionalContext, putting the directives in a fresh,
//       attentionally salient position right when the agent restarts.
//
// KEEP CLAUDE.md LEAN: this injection has a recurring token cost. Every
// line in CLAUDE.md is paid again on each compaction event. Aim for ~100
// lines, push detail into skills/WORKFLOW.md.
//
// FOR NON-CLAUDE-CODE PLATFORMS:
// Most platforms don't have compaction events. This hook is CC-specific —
// drop it on platforms that don't compact. Where compaction DOES exist
// (e.g., Cursor's auto-summarize), wire the equivalent post-summary event.
// See hooks/docs/porting_guide.md §"Post-compaction reinjection".

const fs = require('fs');
const path = require('path');
const { readInput, emit } = require('./state.cjs');

function main() {
  const input = readInput();
  const event = input.hook_event_name || '';

  if (event !== 'PostCompact') return;

  // Find CLAUDE.md — walk up from CWD to repo root (cwd may be a subdirectory)
  let dir = process.cwd();
  let claudePath = null;
  for (let i = 0; i < 10; i++) {
    const candidate = path.join(dir, 'CLAUDE.md');
    if (fs.existsSync(candidate)) {
      claudePath = candidate;
      break;
    }
    const parent = path.dirname(dir);
    if (parent === dir) break;
    dir = parent;
  }

  if (claudePath) {
    const content = fs.readFileSync(claudePath, 'utf-8');
    emit(`[Post-Compaction: CLAUDE.md re-loaded — these are your standing directives]\n\n${content}`);
  } else {
    emit('[Post-Compaction] CLAUDE.md not found. Use skills for methodology — do not reconstruct from memory.');
  }
}

try { main(); } catch (e) { console.error('skill-presence-nudge error:', e.message); }
