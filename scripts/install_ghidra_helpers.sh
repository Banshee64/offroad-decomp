#!/usr/bin/env bash
set -euo pipefail

target="${1:-$HOME/ghidra_scripts}"
repo_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"

mkdir -p "$target"

tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT

git -C "$repo_root/third_party/ApplySig" show celophi-n64loader-fix:ApplySig.py > "$tmp/ApplySig.py"
install -m 0644 "$tmp/ApplySig.py" "$target/ApplySig.py"

echo "installed patched ApplySig.py to $target"
