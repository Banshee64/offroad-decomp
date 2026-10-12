#!/usr/bin/env bash
set -euo pipefail

repo_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
parent="$(dirname "$repo_root")"
name="${1:-n64-decomp-template}"
archive="$parent/$name.zip"
tmp_archive="$parent/$name.$(date +%Y%m%d-%H%M%S).zip"
stage="$parent/$name.stage.$(date +%Y%m%d-%H%M%S)"

cleanup() {
  rm -rf "$stage"
}
trap cleanup EXIT

mkdir -p "$stage"

cp "$repo_root/templates/n64-decomp-template/README.md" "$stage/README.md"
cp "$repo_root/templates/n64-decomp-template/Makefile" "$stage/Makefile"
cp "$repo_root/.gitignore" "$stage/.gitignore"

mkdir -p \
  "$stage/assets" \
  "$stage/asm" \
  "$stage/baseroms" \
  "$stage/build" \
  "$stage/configs" \
  "$stage/docs" \
  "$stage/ghidra/extensions" \
  "$stage/ghidra/projects" \
  "$stage/notes" \
  "$stage/roms" \
  "$stage/sdk" \
  "$stage/scripts" \
  "$stage/split" \
  "$stage/src" \
  "$stage/templates" \
  "$stage/third_party" \
  "$stage/tools/bin" \
  "$stage/tools/lib"

cp -a "$repo_root/configs/examples" "$stage/configs/"
cp "$repo_root/configs/libultra.json" "$stage/configs/libultra.json"
cp "$repo_root/docs/n64-reversing-skill.md" "$stage/docs/"
cp "$repo_root/docs/tool-inventory.md" "$stage/docs/"
cp "$repo_root/ghidra/.gitkeep" "$stage/ghidra/"
cp -a "$repo_root/ghidra/extensions/." "$stage/ghidra/extensions/"
cp "$repo_root/notes/.gitkeep" "$stage/notes/"
cp "$repo_root/src/.gitkeep" "$stage/src/"
cp -a "$repo_root/templates/n64-decomp-template" "$stage/templates/"
cp -L "$repo_root"/tools/bin/* "$stage/tools/bin/"
cp -a "$repo_root/tools/lib/." "$stage/tools/lib/"

for script in \
  build_ghidra_loader.sh \
  build_mupen64plus_re.sh \
  check_match.sh \
  convert_mode2_form1_iso.py \
  identify_rom.sh \
  index_asm_functions.py \
  install_ghidra_helpers.sh \
  kmc_compile.py \
  kmc_text_blob.py \
  package_template.sh \
  split_rom.sh \
  symbol_scan.sh
do
  cp "$repo_root/scripts/$script" "$stage/scripts/"
done

cp -a "$repo_root/third_party/ApplySig" "$stage/third_party/"
cp -a "$repo_root/third_party/N64LoaderWV" "$stage/third_party/"
cp -a "$repo_root/third_party/ido-static-recomp" "$stage/third_party/"
cp -a "$repo_root/third_party/mupen64plus-core-re" "$stage/third_party/"
cp -a "$repo_root/third_party/n64SplitConfigs" "$stage/third_party/"
cp -a "$repo_root/third_party/n64sym" "$stage/third_party/"
cp -a "$repo_root/third_party/sgi-x" "$stage/third_party/"
cp -a "$repo_root/third_party/sm64tools" "$stage/third_party/"

cd "$stage"
zip -r "$tmp_archive" . \
  -x '.git/*' \
  -x '*.gpr' \
  -x '*.lock' \
  -x '*.lock~' \
  -x '**/__pycache__/*' \
  -x '*.rep/*' \
  -x 'third_party/*/.git/*' \
  -x 'third_party/*/*/.git/*' \
  -x 'third_party/*/*/*/.git/*' \
  -x 'third_party/*/obj/*' \
  -x 'third_party/*/build/*' \
  -x 'third_party/*/*/build/*' \
  -x 'third_party/*/*/*/build/*' \
  -x 'third_party/*/*/*/*/build/*' \
  -x 'third_party/ido-static-recomp/ido/*' \
  -x 'third_party/*/dist/*' \
  -x 'third_party/*/tests/*' \
  -x 'third_party/*/*/tests/*' \
  -x 'third_party/*/*/*/tests/*' \
  -x 'third_party/*/projects/unix/_obj/*' \
  -x 'third_party/*/projects/unix/libRetroReversing/*/*.o' \
  -x 'third_party/*/projects/unix/libRetroReversing/*/*.d' \
  -x 'third_party/*/libRetroReversing/websrc/dist/*' \
  -x '*.o' \
  -x '*.d' \
  -x 'ghidra/projects/*' \
  -x 'ghidra/*.tsv' \
  -x 'ghidra/*.gpr' \
  -x 'ghidra/*.rep/*' \
  -x '.gradle/*' \
  -x '**/.DS_Store'

mv "$tmp_archive" "$archive"
echo "$archive"
