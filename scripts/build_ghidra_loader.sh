#!/usr/bin/env bash
set -euo pipefail

repo_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
ghidra_dir="${GHIDRA_INSTALL_DIR:-${1:-}}"

if [[ -z "$ghidra_dir" || ! -x "$ghidra_dir/ghidraRun" ]]; then
  echo "usage: GHIDRA_INSTALL_DIR=/path/to/ghidra $0" >&2
  echo "   or: $0 /path/to/ghidra" >&2
  exit 2
fi

export GHIDRA_INSTALL_DIR="$ghidra_dir"
export JAVA_HOME="${JAVA_HOME:-/usr/lib/jvm/java-21-openjdk}"

"$ghidra_dir/support/gradle/gradlew" -p "$repo_root/third_party/N64LoaderWV"
mkdir -p "$repo_root/ghidra/extensions"
cp "$repo_root"/third_party/N64LoaderWV/dist/*.zip "$repo_root/ghidra/extensions/"
