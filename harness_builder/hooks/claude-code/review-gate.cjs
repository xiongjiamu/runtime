#!/usr/bin/env node
// Review Gate — track/nudge review debt after tests pass or harness edits
// Platform: Claude Code (.claude/hooks/workflow/)
//
// PROBLEM THIS SOLVES:
// "Tests pass" is necessary but not sufficient — code that compiles and
// passes unit tests can still have logic bugs, missed edge cases, or design
// drift. Review is the catch for what tests miss. Without a visible debt
// signal, /review gets skipped under deadline pressure ("just commit and we'll
// review later" = never). This hook keeps review debt visible during work;
// commit-gate/native git pre-commit are the hard delivery walls.
//
// HOW IT WORKS:
//   PostToolUse:
//     - Edit/Write to harness file → review_pending = true
//     - Bash that ran tests + both unit+smoke fresh → review_pending = true
//     - Skill /review → review_pending = false (clears)
//     - Bash `<external_reviewer> review ...` → clean verdict clears, findings
//       set review_in_progress
//   PreToolUse:
//     - If review_pending and tool is not a read/build/review/bypass-mint:
//       sparse warnings on larger edit/action bursts.
//     - On git commit attempts, emit a clear reminder; commit-gate/native git
//       pre-commit performs the hard block.
//     - Optional: content-addressed proof check (if proofs lib in use)
//
// FOR NON-CLAUDE-CODE PLATFORMS:
// Equivalent: a git pre-commit hook that requires a "reviewed: <tree-sha>"
// marker file before allowing the commit through. The marker is written by
// /review (or by `codex review --uncommitted` after a clean verdict). See
// hooks/docs/porting_guide.md §"Review gate" + design_notes/
// content_addressed_proofs.md for the proof pattern.
//
// PORTING INSTRUCTIONS (this file):
// 1. HARNESS_PATHS — adjust the regex to match your project's harness files.
//    The default catches CLAUDE.md, WORKFLOW.md, and anything under .claude/.
// 2. EXTERNAL_REVIEWER — by default this hook recognizes `codex review` as
//    the +2 reviewer. If your project uses a different CLI (gemini, gpt,
//    custom), change EXTERNAL_REVIEWER_RE. The clean-verdict heuristic
//    below is heuristic — adapt to your reviewer's output format.
// 3. TEST_PASS_RE / SMOKE_PASS_RE — tune to your test runner's success
//    output. The defaults are generic (gtest "[ PASSED ] N tests" + a
//    "PASS, 0 FAIL" pattern) and may not fit your harness.
// 4. The proofs.cjs require is OPTIONAL — wrapped in try/catch so the gate
//    works whether or not your project has adopted content-addressed proofs.

const { readState, updateState, readInput, emit, readToolOutput, isWorkflowPaused } = require('./state.cjs');
const fs = require('fs');

// Optional: content-addressed proofs. If your harness has adopted them, this
// require resolves; otherwise the try/catch below treats it as a no-op.
let proofs = null;
try { proofs = require('../lib/proofs.cjs'); } catch { /* not adopted — fine */ }

// ─────────────────────────────────────────────────────────────────────────────
// PROJECT CONFIG
// ─────────────────────────────────────────────────────────────────────────────

// Harness file patterns. Edits invalidate review (harness controls behavior).
const HARNESS_PATHS = /(?:^|\/)(?:CLAUDE|WORKFLOW)\.md$|(?:^|\/)\.claude\/(?:commands|hooks|gates|workflow)\/.+\.(?:md|cjs|js)$|(?:^|\/)\.claude\/settings\.json$/;

// External reviewer CLI. The default matches several common reviewer CLIs
// invoked via Bash (codex, gemini, a `review` wrapper script). MUST be tuned
// per project — if your +2 is a human, an IDE extension, or a subagent Agent
// call (not Bash), this hook can't detect it from a Bash command. In that
// case, delete the EXTERNAL_REVIEWER branch below and clear `review_pending`
// from inside the `/review` skill itself (after the external step returns).
const EXTERNAL_REVIEWER_RE = /\b(?:codex|gemini)\s+review\b|\b\.?\/?review\b.*\-\-(?:commit|uncommitted|pr)/;

// Test-pass detection (PostToolUse Bash output). Adjust to your test runner.
// - TEST_PASS_RE: matches UNIT test success (gtest "[ PASSED ] N tests" style + "tests passed")
// - SMOKE_REMOTE_RE: matches commands that run the SMOKE suite (typically a
//   remote/integration runner). Replace with your project's command —
//   e.g. /\bssh\s+\S+/, /\bkubectl\s+exec\b/, /bin\/remote\b/, or a wrapper
//   script name. Default: no-match (no command is classified as smoke-remote)
//   — the safe/generic choice. Delete this branch if the project has no
//   remote smoke tier.
// - SMOKE_PASS_RE: matches smoke-runner success output. The defaults are
//   generic ("N/M passed", "N PASS, 0 FAIL") — adapt to your runner.
const TEST_PASS_RE = /\[\s*PASSED\s*\]\s*\d+\s*test|tests? passed/;
const SMOKE_REMOTE_RE = /(?!)/; // matches nothing — adapt per project
const SMOKE_PASS_RE = /\d+\/\d+\s*(?:PASS|passed)|\d+\s*PASS,\s*0\s*FAIL/;

// ─────────────────────────────────────────────────────────────────────────────

function bothTestsPassed(state) {
  if (!state.last_unit_test || !state.last_smoke_test) return false;
  if (!state.last_edit) return true;
  const le = new Date(state.last_edit);
  return new Date(state.last_unit_test) >= le && new Date(state.last_smoke_test) >= le;
}

function main() {
  const input = readInput();
  const event = input.hook_event_name || '';
  const tool = input.tool_name || '';
  let toolInput = input.tool_input || {};
  if (typeof toolInput === 'string') {
    try { toolInput = JSON.parse(toolInput); } catch { toolInput = {}; }
  }
  // Object-shaped tool_response — must unwrap. Naïve String(tool_response)
  // yields "[object Object]" and every output-parsing branch silently
  // matches nothing. See state.cjs §readToolOutput.
  const output = readToolOutput(input);
  const state = readState();

  // ── PostToolUse: harness Edit/Write → set review_pending ──
  // Harness files control agent behavior; edits deserve /review just like
  // source code. Without this branch, editing CLAUDE.md or a skill/hook goes
  // entirely unreviewed because test-pass is the only other trigger.

  const invalidateForHarnessEdit = () => {
    let firstTime = false;
    updateState(next => {
      firstTime = !next.review_pending;
      next.last_review = null;
      // Harness edits invalidate review only — do NOT bump `last_edit`.
      // `last_edit` is the SOURCE freshness timestamp used by commit-gate /
      // edit-test-gate / perf gate to judge whether unit/smoke/perf results
      // are still valid. A harness-only edit (CLAUDE.md, a hook, a skill)
      // does not make test results stale — poisoning this timestamp would
      // force a full retest after every documentation tweak.
      next.last_harness_edit = new Date().toISOString();
      next.review_pending = true;
      next.review_nudge_count = 0;
    });
    if (firstTime && !isWorkflowPaused(readState())) {
      emit('[Workflow] Harness file edited. Run /review recent before moving on.');
    }
  };

  if (event === 'PostToolUse' && (tool === 'Edit' || tool === 'Write' || tool === 'MultiEdit')) {
    const fp = toolInput.file_path || '';
    if (HARNESS_PATHS.test(fp) && !state.review_in_progress) {
      invalidateForHarnessEdit();
      return;
    }
  }

  // Shell-based harness edits (sed -i, > redirect, cp/mv/tee → harness path)
  // bypass Edit|Write. Detect by scanning the command for a mutation verb
  // paired with a harness path token. Not bulletproof — exotic constructions
  // (variable-indirect paths, `sh -c '...'` interpolations) are out of scope.
  if (event === 'PostToolUse' && tool === 'Bash' && !state.review_in_progress) {
    const cmd = toolInput.command || '';
    const touchesHarnessPath =
      /CLAUDE\.md|WORKFLOW\.md|\.claude\/(?:commands|hooks|gates|workflow|settings\.json)/.test(cmd);
    if (touchesHarnessPath) {
      const isMutation =
        /\bsed\s+(?:-[a-zA-Z]*i|--in-place)\b/.test(cmd) ||
        /\b(?:cp|mv)\s+\S+\s+\S*(?:CLAUDE\.md|WORKFLOW\.md|\.claude\/)/.test(cmd) ||
        /\btee\s+(?:-[aA]\s+)?\S*(?:CLAUDE\.md|WORKFLOW\.md|\.claude\/)/.test(cmd) ||
        /(?:^|[\s;&|(])(?:>>?|&>)\s*\S*(?:CLAUDE\.md|WORKFLOW\.md|\.claude\/)/.test(cmd);
      if (isMutation) {
        invalidateForHarnessEdit();
        return;
      }
    }
  }

  // ── PostToolUse Bash: detect test pass → set review_pending ──

  if (event === 'PostToolUse' && tool === 'Bash') {
    if (TEST_PASS_RE.test(output)) {
      if (bothTestsPassed(state) && !state.last_review) {
        updateState(next => {
          if (bothTestsPassed(next) && !next.last_review) {
            next.review_pending = true;
            next.review_nudge_count = 0;
          }
        });
        if (!isWorkflowPaused(readState())) {
          emit('[Workflow] OK Both test signals green. Next: /review recent.');
        }
      }
      return;
    }
    const cmd = toolInput.command || '';
    const isRemote = SMOKE_REMOTE_RE.test(cmd) && /smoke|test/.test(cmd);
    if (isRemote && SMOKE_PASS_RE.test(output)) {
      if (bothTestsPassed(state) && !state.last_review) {
        updateState(next => {
          if (bothTestsPassed(next) && !next.last_review) {
            next.review_pending = true;
            next.review_nudge_count = 0;
          }
        });
        if (!isWorkflowPaused(readState())) {
          emit('[Workflow] OK Both test signals green. Next: /review recent.');
        }
      }
      return;
    }
  }

  // ── PostToolUse Skill /review → mark reviewed IF review actually converged ──
  //
  // The /review skill spans multiple rounds — it might exit because the loop
  // converged clean (gate should clear), because the user aborted, or because
  // it hit the round-5 circuit breaker with outstanding findings. A Skill
  // PostToolUse fires on ALL of those paths indistinguishably, so we cannot
  // clear the gate on skill-invocation alone without letting failed reviews
  // satisfy the commit-gate.
  //
  // Evidence that the skill actually converged clean:
  //   1. A review proof minted for the current staged tree (primary signal —
  //      /review Step 7 mints this only on clean verdict).
  //   2. Otherwise, leave the gate state alone and let the Bash external-
  //      reviewer handler below clear it via verdict inspection if a clean
  //      reviewer command was run during the skill.
  if (event === 'PostToolUse' && tool === 'Skill' && /review/.test(String(toolInput.skill || ''))) {
    // Proofs-mode (strong): a content-addressed proof proves the review
    // actually converged clean on the current staged tree. Aborted reviews
    // and circuit-breaker exits don't mint a proof → gate stays pending.
    if (proofs) {
      try {
        const stagedTree = proofs.getStagedTree && proofs.getStagedTree();
        if (stagedTree && proofs.findProof && proofs.findProof('review', stagedTree)) {
          updateState(next => {
            next.last_review = new Date().toISOString();
            next.review_pending = false;
            next.review_nudge_count = 0;
            next.review_in_progress = false;
            next.failure_count = 0;
            next.last_proof_tree = stagedTree;
          });
          return;
        }
      } catch { /* proofs lib error — fall through */ }
      // Proofs installed but no matching proof: leave state alone. The
      // Bash external-reviewer handler below may still clear the gate if a
      // recognized CLI ran during the skill.
      return;
    }
    // Timestamp-mode (weak, default): proofs lib not adopted. Human-
    // reviewer and fresh-subagent fallback paths documented by the
    // /review skill have no Bash signal we can match on, so the skill
    // invocation itself is the only evidence of review completion.
    // TRADEOFF: this lets an aborted skill invocation still clear the gate.
    // Upgrade to proofs for a strong guarantee — see
    // `design_notes/content_addressed_proofs.md`.
    updateState(next => {
      next.last_review = new Date().toISOString();
      next.review_pending = false;
      next.review_nudge_count = 0;
      next.review_in_progress = false;
      next.failure_count = 0;
    });
    return;
  }

  // ── PostToolUse Bash external reviewer → mark reviewed (clean verdict) ──
  // Catches: codex review --uncommitted, codex review --commit, etc.
  if (event === 'PostToolUse' && tool === 'Bash') {
    const cmd = toolInput.command || '';
    if (EXTERNAL_REVIEWER_RE.test(cmd)) {
      // Output-redirect blindness: `<reviewer> review ... > /tmp/x.out 2>&1`
      // makes PostToolUse `output` empty (stdout went to the file). Detect a
      // `>` redirect, read the target file, and use that as the verdict source.
      let verdict = output;
      // Redirect-target capture: handle `>` and `>>`, accept only file-shaped
      // targets (skip fd duplication like `2>&1`), and require a real
      // separator before `>` so `2>` doesn't match.
      const redir = cmd.match(/(?:^|[\s;&|()])>{1,2}\s*(?!&\d)(\S+)(?:\s|$)/);
      if (redir && (!output || output.length < 100)) {
        try {
          const txt = fs.readFileSync(redir[1].replace(/^['"]|['"]$/g, ''), 'utf-8');
          verdict = txt.length > 50000 ? txt.slice(-50000) : txt;
        } catch { /* file unreadable — fall back to original empty output */ }
      }
      // "Clean" detection — heuristic. Two-part check that's strictly safer
      // than a narrow regex:
      //   1. Severity markers ([P0]/[P1]/[P2]/[P3]) absent — structured
      //      review output ALWAYS tags real findings with a severity. Their
      //      presence beats any "no blocking issues" summary phrase.
      //   2. Verdict contains an explicit clean phrase OR is empty/short
      //      (zero-output review = no findings).
      const hasSeverityMarker = /\[P[0-3]\]|\bP[0-3]\b\s*[:.\-—]/i.test(verdict);
      const cleanRe = /did not identify.*(?:issue|defect|problem|finding)|no\s+(?:obvious|blocking|actionable|new)?\s*(?:issues?|defects?|findings?|problems?)|do(?:es)?\s+not\s+show\s+(?:an?\s+)?(?:obvious\s+)?(?:blocking\s+)?(?:defect|issue|problem)|\bclean\b|\bLGTM\b/i;
      // Empty/short verdict counts as clean per the comment above — some
      // reviewer wrappers signal "no findings" by exiting 0 with no output.
      // CRITICAL: only treat empty output as clean when the reviewer
      // EXITED SUCCESSFULLY. A failed reviewer (auth error, network failure,
      // wrapper crash) also produces empty/short output but must not clear
      // review_pending — that would let a failed review attempt satisfy the
      // gate.
      const exitCode = input.tool_result?.exit_code ?? input.tool_response?.exit_code ?? input.exit_code ?? null;
      const exitedCleanly = exitCode === 0 || exitCode === null; // null = unknown on older platforms
      const isEmptyVerdict = verdict.trim().length < 50 && exitedCleanly;
      if (!hasSeverityMarker && (cleanRe.test(verdict) || isEmptyVerdict)) {
        updateState(next => {
          next.last_review = new Date().toISOString();
          next.review_pending = false;
          next.review_nudge_count = 0;
          next.review_in_progress = false;
          next.failure_count = 0;
        });
        return;
      }
      // Reviewer ran but found issues — mark in-progress (still needs triage+fix).
      // Severity-marker presence ALSO routes here, even if a clean phrase appeared.
      if (hasSeverityMarker || (verdict && verdict.length > 100)) {
        updateState(next => {
          next.review_in_progress = true;
        });
        return;
      }
    }
  }

  // ── PreToolUse: review-pending nudges ──

  // Key off review_pending alone — do NOT also require `!state.last_review`.
  // When source is edited after a clean review, edit-test-gate re-sets
  // `review_pending = true` but leaves `last_review` populated (so callers can
  // still see when review last ran). If this guard also checked `!last_review`,
  // the stale-review case would silently skip the entire escalation block and
  // the user would only discover the problem at commit time.
  if (event === 'PreToolUse' && state.review_pending && !state.review_in_progress && !isWorkflowPaused(state)) {
    // OPTIONAL: content-addressed proof clearance.
    // Check FIRST: if /review minted a proof for the current staged tree,
    // the gate is satisfied. Tree changes (further edits or staging) →
    // proof key changes → check fails → gate re-blocks automatically.
    // No-op if proofs.cjs not in use (proofs === null).
    if (proofs) {
      try {
        const stagedTree = proofs.getStagedTree && proofs.getStagedTree();
        if (stagedTree && proofs.findProof && proofs.findProof('review', stagedTree)) {
          updateState(next => {
            next.last_review = new Date().toISOString();
            next.review_pending = false;
            next.review_nudge_count = 0;
            next.review_in_progress = false;
            next.failure_count = 0;
            next.last_proof_tree = stagedTree;
          });
          return;
        }
      } catch { /* proofs lib error — fall through to existing logic */ }
    }

    const cmd = toolInput.command || '';
    // Read-only git introspection (status, diff, log, show, branch,
    // write-tree, rev-parse) is always safe — it never mutates the repo.
    // bypass-gate Step 3 binds tokens to the staged tree via these.
    const isBuild = tool === 'Bash' &&
      /\bmake\b|\bcmake\b|\bgtest\b|\bpytest\b|\bgit\s+(status|diff|log|show|branch|write-tree|rev-parse)\b/.test(cmd);
    const isReviewCmd = tool === 'Bash' && EXTERNAL_REVIEWER_RE.test(cmd);
    const isReviewSkill = tool === 'Skill' && /review/.test(String(toolInput.skill || ''));
    // bypass-gate is the user-authorized escape hatch for ANY blocked gate.
    // It MUST be reachable here, otherwise the hard-deny becomes a deadlock —
    // the only way out is through bypass-gate, and bypass-gate would itself
    // be blocked.
    const isBypassSkill = tool === 'Skill' && /^bypass-gate$/.test(String(toolInput.skill || ''));
    // bypass-gate Step 4 writes the authorization token to
    // .claude/bypass/active/<gate>-<timestamp>-<rand>.json. Exempting it
    // here closes the gap where a review-pending bypass attempt Skill-calls
    // through, runs git write-tree/rev-parse through, then dies at the
    // token Write.
    const isBypassWrite = tool === 'Write' &&
      /(?:^|\/)\.claude\/bypass\/(?:active|consumed)\//.test(String(toolInput.file_path || ''));
    // OPTIONAL: proof minting must reach the lib even when review_pending
    // is set. /review's mint step runs `node .claude/hooks/lib/proofs.cjs
    // write review '<json>'` AFTER a clean verdict; without this exemption a
    // separate review_pending (e.g., from a concurrent harness edit) would
    // block the mint and leave the gate in a "reviewed but not provable" state.
    //
    // SCOPE: gated on `state.review_in_progress`. Without this guard the
    // exemption would let any Bash caller mint a proof keyed by the current
    // staged tree and clear the gate without any review having happened.
    const isProofMint = tool === 'Bash' &&
      /\bnode\s+\S*\.claude\/hooks\/lib\/proofs\.cjs\b/.test(cmd) &&
      !!state.review_in_progress;
    const isReadOnly = ['Read', 'Glob', 'Grep', 'WebFetch', 'WebSearch', 'ListMcpResourcesTool', 'ReadMcpResourceTool'].includes(tool);

    if (!isBuild && !isReviewCmd && !isReviewSkill && !isBypassSkill && !isBypassWrite && !isProofMint && !isReadOnly) {
      let n = 0;
      updateState(next => {
        if (!next.review_pending || next.review_in_progress) return;
        next.review_nudge_count = (next.review_nudge_count || 0) + 1;
        n = next.review_nudge_count;
      });
      if (!n) return;
      const isCommitAttempt = tool === 'Bash' && /\bgit\s+commit\b/.test(cmd);
      if (isCommitAttempt) {
        emit('[Workflow] REVIEW PENDING: git commit requires fresh /review evidence. The commit gate/native git pre-commit is the hard enforcement layer.');
        return;
      }
      if (n === 10 || (n > 10 && n % 10 === 0)) {
        emit(`[Workflow] WARN REVIEW PENDING (${n} actions since review debt): continue iterating if needed, but run /review recent before commit.`);
      }
    }
  }
}

try { main(); } catch (e) { console.error('review-gate error:', e.message); }
