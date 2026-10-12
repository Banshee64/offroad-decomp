#!/usr/bin/env bash
set -euo pipefail

if [[ $# -ne 2 ]]; then
  echo "usage: $0 <expected.z64> <actual.z64>" >&2
  exit 2
fi

expected="$1"
actual="$2"

sha1sum "$expected" "$actual"
sha256sum "$expected" "$actual"

if cmp -s "$expected" "$actual"; then
  echo "MATCH"
else
  echo "MISMATCH" >&2
  cmp -l "$expected" "$actual" | head >&2
  exit 1
fi
