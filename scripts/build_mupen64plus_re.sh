#!/usr/bin/env bash
set -euo pipefail

repo_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
core_dir="$repo_root/third_party/mupen64plus-core-re"

git -C "$core_dir" submodule update --init --recursive

make -C "$core_dir/projects/unix" clean >/dev/null 2>&1 || true
CC="${CC:-gcc-14}" \
CXX="${CXX:-g++-14}" \
CFLAGS="${CFLAGS:--fcommon -fpermissive -Wno-incompatible-pointer-types -I/usr/include/minizip}" \
make -C "$core_dir/projects/unix" all -j"$(nproc)"

mkdir -p "$repo_root/tools/lib"
cp "$core_dir/projects/unix/libmupen64plus.so.2.0.0" "$repo_root/tools/lib/"
ln -sfn libmupen64plus.so.2.0.0 "$repo_root/tools/lib/libmupen64plus.so.2"
ln -sfn libmupen64plus.so.2 "$repo_root/tools/lib/libmupen64plus.so"
