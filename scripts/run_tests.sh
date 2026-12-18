#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
BIN="$ROOT/bminor"
PASS=0
FAIL=0

if [[ ! -x "$BIN" ]]; then
  echo "missing binary: build with 'make' first" >&2
  exit 1
fi

echo "== good parse tests =="
for f in "$ROOT"/tests/good/*.bminor; do
  if "$BIN" --parse "$f" >/dev/null; then
    echo "PASS  $f"
    PASS=$((PASS + 1))
  else
    echo "FAIL  $f (expected success)"
    FAIL=$((FAIL + 1))
  fi
done

echo "== bad input tests (must report errors) =="
for f in "$ROOT"/tests/bad/*.bminor; do
  if "$BIN" --parse "$f" >/dev/null 2>&1; then
    echo "FAIL  $f (expected failure)"
    FAIL=$((FAIL + 1))
  else
    echo "PASS  $f"
    PASS=$((PASS + 1))
  fi
done

echo
echo "passed=$PASS failed=$FAIL"
[[ "$FAIL" -eq 0 ]]
