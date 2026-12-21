#!/usr/bin/env python3
"""Audit mapped compiler rodata against the ROM; does not rebuild objects."""
import struct
import subprocess
import tempfile
from pathlib import Path

from kmc_text_blob import KMC_RODATA_RE, SECTION_SYMBOL_ADDRS, RELOC_SECTION_RE, read_function_symbol
from verify_fx_constructor_data import POOL_RELOC_RE
from c_modules import rom_offset

# Standalone KMC objects pad these pools to 16 bytes. In the linked ROM the
# next mapped pool begins immediately after the listed payload, at 8-byte alignment.
POOL_PAYLOAD_SIZES = {
    "func_80031B08": 40,
    "func_80031C9C": 8,
    "func_80032630": 32,
    "func_80035358": 24,
    "func_80046814": 8,
    "func_80046964": 8,
    "func_80030718": 8,
    "func_80030544": 8,
    "func_8003AF08": 16,
    "func_8004E248": 52,
    "func_8004D1B4": 8,
    "func_80064B40": 24,
    "func_800650E0": 8,
    "func_80065944": 8,
    "func_80065ED8": 24,
}


def main() -> int:
    root = Path(__file__).resolve().parent.parent
    rom = (root / "baseroms/offroad.us.z64").read_bytes()
    failed = False
    print("name\tstatus\tbytes\tdetail")
    mappings = dict(SECTION_SYMBOL_ADDRS)
    payload_sizes = dict(POOL_PAYLOAD_SIZES)
    for source in sorted((root / "src/c_targets").glob("func_*.c")):
        match = KMC_RODATA_RE.search(source.read_text(errors="replace"))
        if match:
            mappings.setdefault(source.stem, {".rodata": int(match.group(1), 16)})
            if match.group(2):
                payload_sizes.setdefault(source.stem, int(match.group(2)))
    # A module (scripts/c_modules.py) is one object: its kmc-rodata marker
    # maps the whole object's pool, and rows inside it have no object of
    # their own (an old per-row object in the build directory is stale).
    import c_modules
    module_objs = {}
    for module, start, _end in c_modules.modules(root):
        rows = [r for r, _n in c_modules.manifest_rows(root) if start <= c_modules.address(r) < _end]
        for row in rows:
            mappings.pop(row, None)
        match = KMC_RODATA_RE.search(module.read_text(errors="replace"))
        if match:
            stem = c_modules.object_stem(module, root)
            mappings[stem] = {".rodata": int(match.group(1), 16)}
            module_objs[stem] = (root / "split/offroad.us/build" / f"{stem}.module.kmc.o",
                                        rows[0], start)
    for name, sections in mappings.items():
        obj = root / "split/offroad.us/build" / f"{name}.text.kmc.o"
        if name in module_objs:
            obj = module_objs[name][0]
        if not obj.exists():
            source = root / "src/c_targets" / f"{name}.c"
            if source.exists() and "OFFROAD_GAS_EXACT" in source.read_text():
                print(f"{name}\tunused_mapping\t0\tdirect-assembly target")
                continue
            print(f"{name}\tmissing\t0\tobject not built")
            failed = True
            continue
        if name in module_objs:
            offset, _ = read_function_symbol("mips64-elf-readelf", obj, module_objs[name][1])
            text_base = module_objs[name][2] - offset
        else:
            offset, _ = read_function_symbol("mips64-elf-readelf", obj, name)
            text_base = int(name[5:], 16) - offset
        with tempfile.TemporaryDirectory(prefix="offroad-pool-audit-") as tmp:
            output = Path(tmp) / "pool.bin"
            subprocess.run(["mips64-elf-objcopy", "-O", "binary", "--only-section=.rodata",
                            "--set-section-flags", ".rodata=alloc,load,readonly,data,contents",
                            str(obj), str(output)], check=True)
            data = bytearray(output.read_bytes())
        section = None
        unsupported = []
        relocs = subprocess.check_output(["mips64-elf-readelf", "-rW", str(obj)], text=True)
        for line in relocs.splitlines():
            match = RELOC_SECTION_RE.match(line)
            if match:
                section = match.group(1)
                continue
            if section not in (".rel.rodata", ".rela.rodata") or "R_MIPS_" not in line:
                continue
            match = POOL_RELOC_RE.match(line)
            if section != ".rel.rodata" or not match or match.group(3) != ".text":
                unsupported.append(line.strip())
                continue
            position = int(match.group(1), 16)
            value = struct.unpack_from(">I", data, position)[0] + text_base
            struct.pack_into(">I", data, position, value)
        if not data and not unsupported and not any(
                "R_MIPS_" in line and line.split()[-1] == ".rodata"
                for line in relocs.splitlines()):
            print(f"{name}\tunused_mapping\t0\tno generated pool or pool references")
            continue
        if unsupported or not data:
            print(f"{name}\tunsupported\t{len(data)}\t{unsupported or 'empty pool'}")
            failed = True
            continue
        start = rom_offset(sections[".rodata"])
        payload_size = payload_sizes.get(name, len(data))
        if name in module_objs:
            # The object's own alignment padding: zeros past the last pool.
            payload_size = len(data.rstrip(b"\0")) + -len(data.rstrip(b"\0")) % 4
        padding = data[payload_size:]
        if payload_size > len(data) or any(padding):
            print(f"{name}\tunsupported\t{len(data)}\tunexpected pool size or nonzero padding")
            failed = True
            continue
        data = data[:payload_size]
        expected = rom[start:start + len(data)]
        mismatch = next((i for i, pair in enumerate(zip(data, expected))
                         if pair[0] != pair[1]), None)
        if mismatch is not None or len(expected) != len(data):
            print(f"{name}\tmismatch\t{len(data)}\tfirst difference {mismatch}")
            failed = True
        else:
            print(f"{name}\texact\t{len(data)}\t{len(padding)} standalone padding bytes excluded")
    return int(failed)


if __name__ == "__main__":
    raise SystemExit(main())
