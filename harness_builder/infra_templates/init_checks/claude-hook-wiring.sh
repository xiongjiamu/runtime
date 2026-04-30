#!/usr/bin/env bash
set -u

settings_path="${CLAUDE_SETTINGS_PATH:-.claude/settings.json}"
hook_root="${HOOK_ROOT:-.claude/hooks/workflow}"

if [ ! -f "$settings_path" ]; then
  echo "SKIP: $settings_path not found; Claude Code event hooks not installed" >&2
  exit 0
fi

node - "$settings_path" "$hook_root" <<'NODE'
const fs = require('fs');
const settingsPath = process.argv[2];
const hookRoot = process.argv[3];
const requiredWorkflowHooks = [
  'commit-gate.cjs',
  'edit-test-gate.cjs',
  'plan-sync-gate.cjs',
  'review-gate.cjs',
  'skill-presence-block.cjs',
  'skill-presence-nudge.cjs',
];
const legacyMemoryHooks = [
  'memory-sync-gate.cjs',
  'pre-compact-save.cjs',
  'recall-inject.cjs',
];

const settings = JSON.parse(fs.readFileSync(settingsPath, 'utf8'));
const registered = new Set();
const runtimeDispatch = '.claude/hook-runtime/adapters/claude-code/dispatch.mjs';
const runtimeRequirements = [
  { event: 'UserPromptSubmit', label: 'runtime recall prompt' },
  { event: 'PreToolUse', tools: ['Edit', 'Write', 'MultiEdit'], label: 'runtime recall edit/write' },
  { event: 'PostToolUse', tools: ['Edit', 'Write', 'MultiEdit'], label: 'runtime memory sync' },
  { event: 'PostToolUse', tools: ['Bash'], label: 'runtime recall-on-error' },
  { event: 'PreCompact', label: 'runtime pre-compact snapshot' },
  { event: 'PostCompact', label: 'runtime post-compact recall reset' },
];

function matcherTools(entry) {
  return new Set(String(entry.matcher || '').split('|').map(part => part.trim()).filter(Boolean));
}

function entryHasRuntimeDispatch(entry) {
  return (entry.hooks || []).some(hook => String(hook.command || '').includes(runtimeDispatch));
}

function hasRuntimeRequirement(requirement) {
  for (const entry of settings.hooks?.[requirement.event] || []) {
    if (!entryHasRuntimeDispatch(entry)) continue;
    if (!requirement.tools) return true;
    const tools = matcherTools(entry);
    if (requirement.tools.every(tool => tools.has(tool))) return true;
  }
  return false;
}

for (const entries of Object.values(settings.hooks || {})) {
  for (const entry of entries || []) {
    for (const hook of entry.hooks || []) {
      const command = String(hook.command || '');
      const match = command.match(/\.claude\/hooks\/workflow\/([^"\s]+\.cjs)/);
      if (!match) continue;
      registered.add(match[1]);
      if (!fs.existsSync(`${hookRoot}/${match[1]}`)) {
        console.error(`MISSING registered hook file: ${hookRoot}/${match[1]}`);
        process.exitCode = 1;
      }
    }
  }
}
for (const hook of requiredWorkflowHooks) {
  if (!registered.has(hook)) {
    console.error(`UNREGISTERED event hook: ${hook}`);
    process.exitCode = 1;
  }
}
const anyLegacyMemoryRegistered = legacyMemoryHooks.some(hook => registered.has(hook));
const allLegacyMemoryRegistered = legacyMemoryHooks.every(hook => registered.has(hook));
const missingRuntimeRequirements = runtimeRequirements
  .filter(requirement => !hasRuntimeRequirement(requirement))
  .map(requirement => requirement.label);
const runtimeDispatchRegistered = missingRuntimeRequirements.length < runtimeRequirements.length;
const fullRuntimeRegistered = missingRuntimeRequirements.length === 0;
if (!allLegacyMemoryRegistered && !fullRuntimeRegistered) {
  console.error('UNREGISTERED memory-system hooks: expected legacy Claude memory hooks or portable hook-runtime dispatch');
  if (runtimeDispatchRegistered) {
    console.error(`MISSING runtime memory event coverage: ${missingRuntimeRequirements.join(', ')}`);
  }
  process.exitCode = 1;
}
if (anyLegacyMemoryRegistered && runtimeDispatchRegistered) {
  console.error('DUPLICATE memory-system hooks: legacy Claude memory hooks and portable hook-runtime dispatch are both registered');
  process.exitCode = 1;
}
if (!process.exitCode) console.log('Claude hook wiring ok');
NODE
