#!/usr/bin/env bash
set -euo pipefail

if [[ $# -ne 1 ]]; then
  echo "usage: $0 <rom>" >&2
  exit 2
fi

rom="$1"
if [[ ! -f "$rom" ]]; then
  echo "missing ROM: $rom" >&2
  exit 1
fi

echo "path: $rom"
echo "size: $(stat -c '%s' "$rom") bytes"
echo "sha1: $(sha1sum "$rom" | awk '{print $1}')"
echo "sha256: $(sha256sum "$rom" | awk '{print $1}')"
printf "magic: "
xxd -p -l 4 "$rom"
printf "internal name: "
dd if="$rom" bs=1 skip=32 count=20 status=none | tr '\0' ' ' | sed 's/[[:space:]]*$//'
echo
printf "entry point: 0x"
xxd -p -s 8 -l 4 "$rom"
