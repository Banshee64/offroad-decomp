#!/usr/bin/env bash
set -euo pipefail

if [[ $# -ne 3 ]]; then
  echo "usage: $0 <rom> <config.yaml> <output-dir>" >&2
  exit 2
fi

rom="$1"
config="$2"
out="$3"
repo_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
n64split="$repo_root/tools/bin/n64split"

mkdir -p "$out"
find "$out" -mindepth 1 -maxdepth 1 ! -name '.gitkeep' -exec rm -rf -- {} +
"$n64split" -c "$config" -o "$out" "$rom"
