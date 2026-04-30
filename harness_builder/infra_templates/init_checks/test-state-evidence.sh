#!/usr/bin/env bash
set -u

script_dir="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd -P)"
. "$script_dir/lib.sh"
require_tool node

state_path="$(detect_workflow_state_path)"
require_sha="${REQUIRE_UNIT_EVIDENCE_SHA:-1}"

node - "$state_path" "$require_sha" <<'NODE'
const fs = require('fs');
const statePath = process.argv[2];
const requireSha = process.argv[3] !== '0';
const state = JSON.parse(fs.readFileSync(statePath, 'utf8'));
for (const key of ['last_unit_test', 'last_unit_test_command', 'last_unit_test_evidence']) {
  if (!state[key]) {
    console.error(`missing ${key}`);
    process.exit(1);
  }
}
console.log('last_unit_test:', state.last_unit_test);
console.log('command:', state.last_unit_test_command);
console.log('evidence:', state.last_unit_test_evidence);
if (requireSha) {
  if (!state.last_unit_test_evidence_sha256) {
    console.error('missing last_unit_test_evidence_sha256');
    process.exit(1);
  }
  if (!/^[a-f0-9]{64}$/i.test(state.last_unit_test_evidence_sha256)) {
    console.error('invalid last_unit_test_evidence_sha256');
    process.exit(1);
  }
  console.log('evidence sha256:', state.last_unit_test_evidence_sha256);
}
NODE
