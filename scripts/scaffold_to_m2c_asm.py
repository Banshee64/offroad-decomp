#!/usr/bin/env python3
"""Convert an OFFROAD_GAS_EXACT scaffold into m2c-friendly MIPS assembly.

Raw `lui $r, 0x80xx` + low-16 uses are paired into %hi(D_xxxxxxxx)/%lo(...)
symbol references so decompilers see globals instead of address arithmetic.
Only high halves in KSEG0 (0x8000..0x807F) are treated as addresses.
"""
import re
import sys
from pathlib import Path

STR_RE = re.compile(r'"((?:[^"\\]|\\.)*)"')
MEM_RE = re.compile(r'^(-?(?:0x[0-9a-fA-F]+|\d+))\((\$\w+)\)$')
NON_WRITERS = re.compile(r'^(?:s[bhwd]|swc1|sdc1|swl|swr|b\w*|j|jr|jal|mtc1|ctc1|mult\w*|div\w*|teq|tne|break)$')


def scaffold_lines(source: str) -> list[str]:
    text = ''.join(STR_RE.findall(source.split('__asm__', 1)[1]))
    text = text.encode().decode('unicode_escape')
    return [line.strip() for line in text.split('\n') if line.strip()]


def to_int(text: str) -> int:
    return int(text, 0)


def sext16(value: int) -> int:
    value &= 0xFFFF
    return value - 0x10000 if value & 0x8000 else value


def local_jump_targets(name: str, lines: list[str]) -> dict[int, str]:
    """`j func_X` targets inside this function's own range. n64split names
    every `j` target as a function, so a jump to a shared tail would otherwise
    read as a tail call; map each such target's instruction index to a label."""
    try:
        start = int(name.rsplit('_', 1)[1], 16)
    except (IndexError, ValueError):
        return {}
    count = sum(1 for line in lines if not line.startswith('.') and not line.endswith(':'))
    targets = {}
    for line in lines:
        m = re.match(r'^j\s+func_([0-9A-Fa-f]{8})$', line)
        if m:
            addr = int(m.group(1), 16)
            if start < addr < start + 4 * count and (addr - start) % 4 == 0:
                targets[(addr - start) // 4] = f'.L{addr:08X}'
    return targets


def convert(name: str, lines: list[str]) -> str:
    out = [f'glabel {name}']
    his: dict[str, tuple[int, int]] = {}  # reg -> (out index of lui, high)
    local = local_jump_targets(name, lines)
    pos = 0
    for line in lines:
        if line.startswith('.set'):
            continue
        if not line.endswith(':'):
            if pos in local and f'{local[pos]}:' not in out:
                out.append(f'{local[pos]}:')
                his.clear()
            pos += 1
            m = re.match(r'^j\s+func_([0-9A-Fa-f]{8})$', line)
            if m and f'.L{m.group(1).upper()}' in local.values():
                line = f'j .L{m.group(1).upper()}'
        if line.endswith(':'):
            out.append(f'.{line}' if re.match(r'^L[0-9A-Fa-f]{8}:$', line) else line)
            his.clear()
            continue
        parts = line.replace(',', ' ').split()
        op, args = parts[0], parts[1:]
        args = [f'.{a}' if re.match(r'^L[0-9A-Fa-f]{8}$', a) else a for a in args]
        text = f'{op} {", ".join(args)}'.strip()
        if op == 'lui' and 0x8000 <= to_int(args[1]) < 0x8080:
            his[args[0]] = (len(out), to_int(args[1]))
            out.append(text)
            continue
        # Pair a low half with a pending high half on the same base register.
        paired = False
        if args:
            mem = MEM_RE.match(args[-1])
            if mem and mem.group(2) in his:
                index, high = his[mem.group(2)]
                addr = ((high << 16) + sext16(to_int(mem.group(1)))) & 0xFFFFFFFF
                sym = f'D_{addr:08X}'
                out[index] = f'lui {mem.group(2)}, %hi({sym})'
                text = f'{op} {", ".join(args[:-1] + [f"%lo({sym})({mem.group(2)})"])}'
                paired = True
            elif op == 'addiu' and len(args) == 3 and args[1] in his:
                index, high = his[args[1]]
                addr = ((high << 16) + sext16(to_int(args[2]))) & 0xFFFFFFFF
                sym = f'D_{addr:08X}'
                out[index] = f'lui {args[1]}, %hi({sym})'
                text = f'addiu {args[0]}, {args[1]}, %lo({sym})'
                paired = True
        out.append(text)
        # Any instruction writing its first operand ends that register's pending
        # high half; stores, branches and jumps do not write it.
        # `addu $at, $at, $idx` between lui and the low use is array indexing;
        # keep the pending high half so the access becomes sym[idx].
        indexing = op == 'addu' and len(args) == 3 and args[0] in (args[1], args[2])
        if args and args[0].startswith('$') and not NON_WRITERS.match(op) and not indexing:
            his.pop(args[0], None)
        if op in ('jal', 'jalr'):
            for reg in ('$1', '$2', '$3', '$4', '$5', '$6', '$7', '$8', '$9', '$10',
                        '$11', '$12', '$13', '$14', '$15', '$24', '$25', '$31'):
                his.pop(reg, None)
    return '\n'.join(out) + '\n'


ABI = ['zero', 'at', 'v0', 'v1', 'a0', 'a1', 'a2', 'a3', 't0', 't1', 't2', 't3', 't4', 't5',
       't6', 't7', 's0', 's1', 's2', 's3', 's4', 's5', 's6', 's7', 't8', 't9', 'k0', 'k1',
       'gp', 'sp', 'fp', 'ra']


def abi_names(text: str) -> str:
    return re.sub(r'\$(\d+)\b', lambda m: '$' + ABI[int(m.group(1))], text)


def main() -> None:
    source = Path(sys.argv[1])
    name = sys.argv[2] if len(sys.argv) > 2 else source.stem
    sys.stdout.write('.set noat\n.set noreorder\n\n' + abi_names(convert(name, scaffold_lines(source.read_text()))))


if __name__ == '__main__':
    main()
