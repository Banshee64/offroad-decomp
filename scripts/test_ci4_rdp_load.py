#!/usr/bin/env python3
"""Run the CI4 raw-texel probe with an external angrylion-rdp-plus checkout."""
import argparse
import hashlib
import json
import subprocess
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--angrylion', required=True, type=Path)
    parser.add_argument('--report', type=Path, default=ROOT / 'build/reports/ci4_rdp_load.json')
    args = parser.parse_args()
    upstream = args.angrylion.resolve()
    revision = subprocess.check_output(['git', '-C', str(upstream), 'rev-parse', 'HEAD'], text=True).strip()
    if subprocess.check_output(['git', '-C', str(upstream), 'status', '--porcelain'], text=True).strip():
        raise ValueError('Use a clean upstream checkout for reproducible RDP results')
    sources = [ROOT / 'scripts/ci4_load_probe.c', ROOT / 'src/nonmatching/geometry/ci4_tile_commands.c']
    with tempfile.TemporaryDirectory(prefix='offroad-rdp-load-') as temp:
        binary = Path(temp) / 'probe'
        subprocess.run(['gcc', '-O2', '-ffunction-sections', '-fdata-sections',
                        '-I', str(upstream / 'src/core'), '-I', str(ROOT / 'include'),
                        *map(str, sources), '-Wl,--gc-sections', '-lm', '-o', str(binary)], check=True)
        result = json.loads(subprocess.check_output([str(binary)], text=True))
    result.update(upstream='https://github.com/ata4/angrylion-rdp-plus', revision=revision,
                  sources={str(p.relative_to(ROOT)): hashlib.sha256(p.read_bytes()).hexdigest() for p in sources},
                  scope='Synthetic CI4 data, retail-shaped commands, upstream load and raw fetch. '
                        'No palette, filtering, RSP interpolation, overlapping strides, or live frame validation.',
                  finding='For tested non-overlapping tiles, local texel S reads source (left & ~1) + S; '
                          'odd left bounds therefore read one source column earlier than direct atlas UVs.')
    args.report.parent.mkdir(parents=True, exist_ok=True)
    args.report.write_text(json.dumps(result, indent=2) + '\n')
    print(json.dumps(result, indent=2))


if __name__ == '__main__':
    main()
