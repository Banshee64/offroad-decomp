#!/usr/bin/env python3
"""Diagnose lookup compiler options without changing active build flags or reports."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess
import tempfile

import kmc_text_blob as kmc

ROOT = Path(__file__).resolve().parent.parent
VARIANTS = {
    'baseline': [],
    'no-sched1': ['-fno-schedule-insns'],
    'no-sched2': ['-fno-schedule-insns2'],
    'no-delay': ['-fno-delayed-branch'],
    'o1': ['-O1'],
    'o3': ['-O3'],
    'mips2': ['-mips2'],
    'r4300': ['-mcpu=r4300'],
}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--variant', choices=VARIANTS)
    args = parser.parse_args()
    destination = ROOT / 'build/lookup-scheduling'
    destination.mkdir(parents=True, exist_ok=True)
    workspace = Path(tempfile.mkdtemp(prefix='probe-', dir=destination))
    compiler = ROOT / 'sdk/partner106/toolroot/gcc'
    bin_dir = compiler / 'mipse/bin'
    env = {**os.environ, 'WINEDEBUG': '-all', 'WINEDLLOVERRIDES': 'winedbg.exe=d',
           'GCCDIR': str(compiler), 'GCC_CELF': 'on', 'N64ALIGN': 'on'}
    readelf, objcopy = shutil.which('mips64-elf-readelf'), shutil.which('mips64-elf-objcopy')
    assert readelf and objcopy
    rom = (ROOT / 'baseroms/offroad.us.z64').read_bytes()
    rows = []
    for start, end in ((0x80042540, 0x80042600), (0x80042600, 0x800426E8)):
        name = f'func_{start:08X}'
        source = ROOT / 'src/nonmatching' / f'{name}.c'
        original = source.read_bytes()
        reference = rom[start - 0x80000000 + 0xC00:end - 0x80000000 + 0xC00]
        for variant, extra in VARIANTS.items():
            if args.variant and variant != args.variant:
                continue
            flags = list(kmc.KMC_FLAGS)
            if variant == 'mips2':
                flags[flags.index('-mips3')] = '-mips2'
            else:
                flags.extend(extra)
            stem = f'{name.lower()}-{variant}'
            obj = workspace / f'{stem}.o'
            blob = workspace / f'{stem}.bin'
            command = ['timeout', '-k', '2s', '20s', 'wine', str(bin_dir / 'Exew32.exe'),
                       str(bin_dir / 'Gcc.out'), '-c', *flags,
                       '-I', str(ROOT / 'include'), str(source), '-o', str(obj)]
            compiled = subprocess.run(command, cwd=bin_dir, env=env, text=True,
                                      stdout=subprocess.PIPE, stderr=subprocess.STDOUT, timeout=25)
            (workspace / f'{stem}.log').write_text(compiled.stdout)
            row = {'function': name, 'variant': variant, 'flags': flags,
                   'driver_exit': compiled.returncode, 'source_sha256': hashlib.sha256(original).hexdigest()}
            rows.append(row)
            # This legacy driver may fault after generating a valid object.
            # Unique per-run paths prevent accepting stale output.
            if not obj.exists():
                row['status'] = 'no-object'
                print(name, variant, 'no-object', flush=True)
                continue
            subprocess.run([objcopy, '-O', 'binary', '--only-section=.text', str(obj), str(blob)], check=True)
            offset, size = kmc.read_function_symbol(readelf, obj, name)
            kmc.patch_known_relocations(ROOT, readelf, obj, blob, start - offset)
            body = blob.read_bytes()[offset:]
            same = sum(body[i:i + 4] == reference[i:i + 4] for i in range(0, len(reference), 4))
            match = body[:len(reference)] == reference and not any(body[len(reference):])
            row.update(status='match' if match else 'nonmatching', elf_bytes=size,
                       extracted_bytes=len(body), identical_position_words=same,
                       reference_words=len(reference) // 4, body_sha256=hashlib.sha256(body).hexdigest())
            print(name, variant, row['status'], f'{same}/{len(reference)//4} words', flush=True)
        assert source.read_bytes() == original, 'source changed during probe'
    report = {'artifact_directory': str(workspace), 'rom_sha256': hashlib.sha256(rom).hexdigest(),
              'scope': 'Isolated diagnostic compiler options, relocated complete routine comparisons; no active build changes. Positional word counts are not asm-differ penalties.',
              'results': rows}
    (workspace / 'report.json').write_text(json.dumps(report, indent=2) + '\n')
    (destination / 'latest.json').write_text(json.dumps(report, indent=2) + '\n')
    print('Report:', destination / 'latest.json', flush=True)


if __name__ == '__main__':
    main()
