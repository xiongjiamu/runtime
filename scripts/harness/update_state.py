#!/usr/bin/env python3
import argparse
import hashlib
import json
import subprocess
from datetime import datetime, timezone
from pathlib import Path


ROOT = Path(__file__).resolve().parents[2]
STATE_PATH = ROOT / ".claude" / "workflow_state.json"

DEFAULT_STATE = {
    "dirty": False,
    "edit_count": 0,
    "last_edit": None,
    "last_unit_test": None,
    "unit_test_fingerprint": None,
    "last_review": None,
    "last_self_review": None,
    "self_review_fingerprint": None,
    "last_external_review": None,
    "external_review_fingerprint": None,
    "review_pending": False,
    "review_scope": None,
    "review_rounds": 0,
}


def utc_now():
    return datetime.now(timezone.utc).isoformat().replace("+00:00", "Z")


def worktree_fingerprint():
    diff = subprocess.run(
        ["git", "diff", "--no-ext-diff", "HEAD"],
        cwd=ROOT,
        check=True,
        capture_output=True,
        text=True,
    ).stdout
    return hashlib.sha256(diff.encode("utf-8")).hexdigest()


def load_state():
    if STATE_PATH.exists():
        current = json.loads(STATE_PATH.read_text())
        merged = dict(DEFAULT_STATE)
        merged.update(current)
        return merged
    return dict(DEFAULT_STATE)


def save_state(state):
    STATE_PATH.write_text(json.dumps(state, indent=2) + "\n")


def refresh_review_pending(state):
    current = worktree_fingerprint()
    self_ok = bool(state.get("last_self_review")) and state.get("self_review_fingerprint") == current
    ext_ok = bool(state.get("last_external_review")) and state.get("external_review_fingerprint") == current
    state["review_pending"] = not (self_ok and ext_ok)
    if not state["review_pending"]:
        state["last_review"] = max(state["last_self_review"], state["last_external_review"])


def cmd_test_unit(state):
    state["last_unit_test"] = utc_now()
    state["unit_test_fingerprint"] = worktree_fingerprint()
    state["dirty"] = False
    state["edit_count"] = 0
    save_state(state)


def cmd_mark_edit(state):
    state["dirty"] = True
    state["edit_count"] = int(state.get("edit_count", 0)) + 1
    state["last_edit"] = utc_now()
    state["review_pending"] = True
    save_state(state)


def cmd_review(state, kind, scope, round_no):
    ts = utc_now()
    fingerprint = worktree_fingerprint()
    if kind in ("self", "both"):
        state["last_self_review"] = ts
        state["self_review_fingerprint"] = fingerprint
    if kind in ("external", "both"):
        state["last_external_review"] = ts
        state["external_review_fingerprint"] = fingerprint
    state["review_scope"] = scope
    if round_no is not None:
        state["review_rounds"] = round_no
    refresh_review_pending(state)
    save_state(state)


def main():
    parser = argparse.ArgumentParser()
    sub = parser.add_subparsers(dest="command", required=True)
    sub.add_parser("test-unit")
    sub.add_parser("mark-edit")
    review = sub.add_parser("review")
    review.add_argument("kind", choices=["self", "external", "both"])
    review.add_argument("--scope", default="recent")
    review.add_argument("--round", dest="round_no", type=int)
    args = parser.parse_args()

    state = load_state()
    if args.command == "test-unit":
        cmd_test_unit(state)
    elif args.command == "mark-edit":
        cmd_mark_edit(state)
    elif args.command == "review":
        cmd_review(state, args.kind, args.scope, args.round_no)


if __name__ == "__main__":
    main()
