#!/usr/bin/env bash
set -euo pipefail

compiler="${1:-${MIPS_CC:-mips64-elf-gcc}}"
objdump="${MIPS_OBJDUMP:-mips64-elf-objdump}"
out_dir="${2:-build/cmatch}"

mkdir -p "$out_dir"

if ! command -v "$compiler" >/dev/null 2>&1; then
  echo "missing compiler: $compiler" >&2
  exit 1
fi

if ! command -v "$objdump" >/dev/null 2>&1; then
  echo "missing objdump: $objdump" >&2
  exit 1
fi

probe_src="$out_dir/compiler_probe.c"
cat > "$probe_src" <<'EOF'
float func_80000450(float *a, float *b) {
    return a[0] * b[0] + a[2] * b[2];
}
EOF

"$compiler" -Wall -O2 -mtune=vr4300 -march=vr4300 -G 0 -mno-abicalls -fno-pic \
  -c "$probe_src" -o "$out_dir/math.o"
"$objdump" -dr "$out_dir/math.o" > "$out_dir/math.objdump"

sed -n '1,80p' "$out_dir/math.objdump"
