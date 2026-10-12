#!/usr/bin/env bash
set -euo pipefail

if [[ $# -lt 2 || $# -gt 3 ]]; then
  echo "usage: $0 <rom-or-ram-dump> <output> [extra-signature-dir]" >&2
  exit 2
fi

input="$1"
output="$2"
extra="${3:-}"
repo_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
n64sym="$repo_root/tools/bin/n64sym"

mkdir -p "$(dirname "$output")"

if [[ -n "$extra" ]]; then
  "$n64sym" "$input" -s -l "$extra" -f n64split -o "$output"
else
  "$n64sym" "$input" -s -f n64split -o "$output"
fi

echo "wrote $output"
