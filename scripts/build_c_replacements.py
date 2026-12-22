#!/usr/bin/env python3
import csv
import hashlib
import re
import subprocess
import sys
from pathlib import Path


def replacement_key(source: Path, helper: Path, name: str, byte_count: str) -> str:
    digest = hashlib.sha256()
    digest.update(b"offroad-c-replacement-v1\n")
    digest.update(name.encode("ascii"))
    digest.update(b"\n")
    digest.update(byte_count.encode("ascii"))
    digest.update(b"\n")
    digest.update(source.read_bytes())
    digest.update(b"\n")
    digest.update(helper.read_bytes())
    # Header users must not reuse blobs compiled against older ABI definitions.
    # Hash the whole small project include tree, including transitive headers.
    if re.search(rb"^\s*#\s*include\b", source.read_bytes(), re.MULTILINE):
        for header in sorted((helper.parent.parent / "include").rglob("*.h")):
            digest.update(str(header.relative_to(helper.parent.parent)).encode())
            digest.update(header.read_bytes())
    # These SDK macro bodies generate instructions in the texture uploaders.
    if re.search(rb'^\s*#\s*include\s*[<"]PR/(?:mbi|gbi)\.h[>"]',
                 source.read_bytes(), re.MULTILINE):
        sdk = helper.parent.parent / "sdk/os20i/extracted-20260903-1/usr/include/PR"
        for name in ("mbi.h", "gbi.h"):
            digest.update(name.encode("ascii"))
            digest.update((sdk / name).read_bytes())
    return digest.hexdigest()


def main() -> int:
    if len(sys.argv) != 3:
        raise SystemExit("usage: scripts/build_c_replacements.py manifest.tsv split_dir")

    repo = Path(__file__).resolve().parent.parent
    manifest = Path(sys.argv[1]).resolve()
    split_dir = Path(sys.argv[2]).resolve()
    build_dir = split_dir / "build"
    build_dir.mkdir(parents=True, exist_ok=True)
    helper = repo / "scripts" / "kmc_text_blob.py"

    with manifest.open() as f:
        rows = list(csv.DictReader(f, delimiter="\t"))

    sys.path.insert(0, str(repo / "scripts"))
    import c_modules
    import kmc_text_blob

    in_module = set()
    for module, start, end in c_modules.modules(repo):
        covered = [row for row in rows if start <= c_modules.address(row["name"]) < end]
        if not covered or c_modules.address(covered[0]["name"]) != start:
            raise SystemExit(f"{module}: its range must start at a manifest row")
        last = covered[-1]
        if c_modules.address(last["name"]) + int(last["byte_count"], 16) != end:
            raise SystemExit(f"{module}: its range must end where a manifest row ends")
        in_module.update(row["name"] for row in covered)
        key = replacement_key(module, helper, module.name,
                              " ".join(f'{r["name"]}:{r["byte_count"]}' for r in covered))
        outputs = [(split_dir / f'{r["name"]}.wrapper.s', build_dir / f'{r["name"]}.text.bin',
                    build_dir / f'{r["name"]}.replacement.sha256') for r in covered]
        obj = build_dir / f"{c_modules.object_stem(module, repo)}.module.kmc.o"
        # The object is kept for audit_compiler_pools.py, so a missing one is rebuilt too.
        if obj.exists() and all(w.exists() and b.exists() and st.exists() and st.read_text().strip() == key
                                for w, b, st in outputs):
            continue
        for _w, _b, st in outputs:
            st.unlink(missing_ok=True)
        obj.unlink(missing_ok=True)
        text = kmc_text_blob.module_text(repo, module, start, end, covered[0]["name"], obj)
        for row, (wrapper, text_bin, stamp) in zip(covered, outputs):
            offset = c_modules.address(row["name"]) - start
            text_bin.write_bytes(text[offset:offset + int(row["byte_count"], 16)])
            kmc_text_blob.write_blob_wrapper(wrapper, text_bin, row["name"])
            if c_modules.in_overlay(c_modules.address(row["name"])):
                # Linked inside the overlay's ROM image, not at its run
                # address: keep the label local, so the main code's absolute
                # symbol for it (undefined_symbols.inc) stays the one used.
                wrapper.write_text(wrapper.read_text().replace(f'.global {row["name"]}\n', ""))
            stamp.write_text(key + "\n")

    for row in rows:
        name = row["name"]
        if name in in_module:
            continue
        source = repo / "src" / "c_targets" / f"{name}.c"
        if not source.exists():
            # A fresh clone has no ROM-derived assembly: stand-ins written from
            # your ROM by scripts/generate_local_sources.py (make setup).
            generated = repo / "src" / "generated" / f"{name}.c"
            source = generated if generated.exists() else source
        wrapper = split_dir / f"{name}.wrapper.s"
        text_bin = build_dir / f"{name}.text.bin"
        stamp = build_dir / f"{name}.replacement.sha256"
        if not source.exists():
            raise SystemExit(f"missing source: {source} (in a fresh clone, run `make setup`)")
        key = replacement_key(source, helper, name, row["byte_count"])
        if wrapper.exists() and text_bin.exists() and stamp.exists() and stamp.read_text().strip() == key:
            continue
        # The legacy driver may leave an old object after failing. A changed
        # source must never acquire a new cache stamp from that stale object.
        for output in (stamp, wrapper, text_bin, text_bin.with_suffix(".full.bin"),
                       text_bin.with_suffix(".kmc.o"),
                       text_bin.with_suffix(".kmc.o").with_name(
                           text_bin.with_suffix(".kmc.o").name.lower())):
            output.unlink(missing_ok=True)
        subprocess.run(
            [
                str(helper),
                str(source),
                name,
                row["byte_count"],
                str(wrapper),
                str(text_bin),
            ],
            check=True,
        )
        stamp.write_text(key + "\n")

    stamp = build_dir / "c_replacements.stamp"
    stamp.write_text("\n".join(row["name"] for row in rows) + "\n")
    print(stamp)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
