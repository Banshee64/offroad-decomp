#!/usr/bin/env python3
"""C modules: one source file for several retail functions.

A module is a C or assembly (.s) file under one of SOURCE_DIRS, in any
subdirectory, whose first lines hold

    /* module: 0x80044300 0x80045940 */

It replaces every row of configs/offroad.c_replacements.tsv whose address lies
in [start, end). The build compiles it once and cuts each row's bytes out of
its .text by address, so the module's first function must start at `start`.

Tools that need one function's source (host tests, score.py) use
function_source(name): the c_targets file if there is one, otherwise a view
of the module with every declaration and only that function's definition.

Usage: c_modules.py list | c_modules.py view func_XXXXXXXX [OUT.c]
"""
import re
import sys
from pathlib import Path

REPO = Path(__file__).resolve().parent.parent
# A K&R definition head so far: name(identifier list), then parameter
# declarations (`ALSynth *drvr;`), the last one not yet terminated.
KR_HEAD_RE = re.compile(r"\w+\s*\(\s*(?!void\b)[A-Za-z_]\w*(?:\s*,\s*[A-Za-z_]\w*)*\s*\)\s*(?:[^;{()]+;\s*)*[^;{()]+$")
KR_DEF_RE = re.compile(r"\w+\s*\(\s*(?!void\b)[A-Za-z_]\w*(?:\s*,\s*[A-Za-z_]\w*)*\s*\)\s*(?:[^;{()]+;\s*)+$")
MODULE_RE = re.compile(r"/\*\s*module:\s*(0x[0-9A-Fa-f]{8})\s+(0x[0-9A-Fa-f]{8})\s*\*/")
VIEW_DIR = REPO / "build" / "function_views"
SOURCE_DIRS = ("src/game", "src/audio", "src/libultra", "src/libgcc", "src/frontend")

# Code loaded at run time from an asset: (asset, RAM start, ROM start, end of
# code, end of the asset). Its function starts are listed in
# configs/offroad.us.overlay_functions.tsv.
OVERLAYS = (
    ("asset_05", 0x8030CA40, 0x38A370, 0x8031D0B0, 0x803222E0),  # front end
)
OVERLAY_FUNCTIONS = REPO / "configs" / "offroad.us.overlay_functions.tsv"


def rom_offset(addr: int) -> int:
    """ROM offset of a code or data address (main segment or an overlay)."""
    for _asset, ram, rom, _code_end, end in OVERLAYS:
        if ram <= addr < end:
            return addr - ram + rom
    return addr - 0x80000400 + 0x1000


def in_overlay(addr: int) -> bool:
    return any(ram <= addr < end for _asset, ram, _rom, _code_end, end in OVERLAYS)


def address(name: str) -> int:
    return int(name[5:], 16)


def modules(repo: Path = REPO) -> list[tuple[Path, int, int]]:
    found = []
    for directory in SOURCE_DIRS:
        paths = [p for p in (repo / directory).rglob("*") if p.suffix in (".c", ".s")]
        for path in sorted(paths):
            match = MODULE_RE.search(path.read_text(errors="replace")[:2000])
            if match:
                found.append((path, int(match.group(1), 16), int(match.group(2), 16)))
    return found


def object_stem(module: Path, repo: Path = REPO) -> str:
    """Build-object name of a module: its path under src/ with '/' as '_'
    (src/audio/interrupt.s -> audio_interrupt), unique across directories."""
    return "_".join(module.resolve().relative_to((repo / "src").resolve()).with_suffix("").parts)


def module_for(name: str, repo: Path = REPO):
    a = address(name)
    for path, start, end in modules(repo):
        if start <= a < end:
            return path, start, end
    return None


def aliases(repo: Path = REPO) -> dict[str, str]:
    """Readable function name -> func_XXXXXXXX, from the #define aliases in
    include/ (offroad_names.h and the subsystem headers)."""
    table = {}
    for header in sorted((repo / "include").glob("*.h")):
        for m in re.finditer(r"^#define (\w+) (func_[0-9A-F]{8})\b", header.read_text(errors="replace"), re.M):
            table.setdefault(m.group(1), m.group(2))
    return table


def is_definition_head(head: str) -> bool:
    """The text before a top-level brace is a function head: ANSI (ends with
    ')') or K&R (an identifier list, then the parameter declarations)."""
    head = head.rstrip()
    return head.endswith(")") or bool(KR_DEF_RE.search(head))


def items(text: str) -> list[tuple[str, str | None]]:
    """Split C source into top-level items: (text, defined function or None).

    Comments and blank lines before an item belong to it. Preprocessor lines
    are items of their own. A function definition is an item whose text
    before its first top-level brace ends with ')'."""
    out, start, i, n = [], 0, 0, len(text)
    depth, head_end = 0, None

    def close(end):
        nonlocal start
        chunk = text[start:end]
        name = None
        if head_end is not None:
            head = re.sub(r"/\*.*?\*/|//[^\n]*", "", text[start:head_end], flags=re.S)
            if is_definition_head(head):
                m = re.search(r"(\w+)\s*\(", head)
                name = m.group(1) if m else None
        out.append((chunk, name))
        start = end

    at_line_start = True
    while i < n:
        c = text[i]
        if text.startswith("/*", i):
            j = text.index("*/", i + 2) + 2
            i = j
            continue
        if text.startswith("//", i):
            i = text.find("\n", i)
            i = n if i < 0 else i
            continue
        if c in "\"'":
            j = i + 1
            while text[j] != c:
                j += 2 if text[j] == "\\" else 1
            i = j + 1
            at_line_start = False
            continue
        if c == "#" and depth == 0 and at_line_start:
            j = i
            while True:
                k = text.find("\n", j)
                k = n if k < 0 else k
                if text[k - 1] == "\\" and k < n:
                    j = k + 1
                    continue
                break
            if text[start:i].strip() and not re.fullmatch(r"(\s|/\*.*?\*/)*", text[start:i], flags=re.S):
                close(i)
            head_end = None
            close(min(k + 1, n))
            i = k + 1
            at_line_start = True
            continue
        if c == "\n":
            at_line_start = True
            i += 1
            continue
        if not c.isspace():
            at_line_start = False
        if c == "{":
            if depth == 0 and head_end is None:
                head_end = i
            depth += 1
        elif c == "}":
            depth -= 1
            if depth == 0:
                head = re.sub(r"/\*.*?\*/|//[^\n]*", "", text[start:head_end], flags=re.S)
                if is_definition_head(head):
                    k = text.find("\n", i)
                    close(n if k < 0 else k + 1)
                    head_end = None
                    i = k + 1 if k >= 0 else n
                    continue
        elif c == ";" and depth == 0 and KR_HEAD_RE.search(
                re.sub(r"/\*.*?\*/|//[^\n]*", "", text[start:i], flags=re.S)):
            pass  # a K&R definition: parameter declarations before the body
        elif c == ";" and depth == 0:
            k = text.find("\n", i)
            rest = text[i + 1:(n if k < 0 else k)]
            end = (n if k < 0 else k + 1) if not rest.strip() or rest.strip().startswith("/*") else i + 1
            head_end = None
            close(end)
            i = end
            continue
        i += 1
    if text[start:].strip():
        out.append((text[start:], None))
    elif start < n:
        out.append((text[start:], None))
    return out


def functions(path: Path, repo: Path = REPO) -> dict[str, str]:
    """func_XXXXXXXX -> definition text, for each function a module defines."""
    names = aliases(repo)
    result = {}
    for chunk, name in items(path.read_text()):
        if name:
            result[names.get(name, name)] = chunk
    return result


def row_end(name: str, repo: Path = REPO) -> int:
    """End address of a manifest row (the next row's start)."""
    for row, size in manifest_rows(repo):
        if row == name:
            return address(name) + size
    raise SystemExit(f"{name} is not in the manifest")


def view_text(path: Path, name, repo: Path = REPO) -> str:
    """Every declaration of the module plus the functions in name's row (a
    row can hold several functions); helpers without an address stay too.
    `name` may be a list of rows: their functions all go in one view.

    A harness may include views of several rows of one module, each where
    its own macros apply. So the module's declarations and helpers sit
    inside `#ifndef OFFROAD_VIEW_<module>` and only the first view defines
    them, and each #define is preceded by an #undef: a macro can change
    between the functions of a module."""
    names = aliases(repo)
    rows = [name] if isinstance(name, str) else list(name)
    ranges = [(address(r), row_end(r, repo)) for r in rows]
    guard = "OFFROAD_VIEW_" + re.sub(r"\W", "_", path.stem).upper()
    parts, found = [], set()
    for chunk, defined in items(path.read_text()):
        target = names.get(defined, defined) if defined else None
        if target is None or not re.fullmatch(r"func_[0-9A-F]{8}", target):
            parts.append(chunk)
            continue
        for row, (start, end) in zip(rows, ranges):
            if start <= address(target) < end:
                parts.append(chunk)
                found.add(row)
                break
    missing = [r for r in rows if r not in found]
    if missing:
        raise SystemExit(f"{path} does not define {' '.join(missing)}")
    code = [p for p in parts if row_function(p, names)]
    out = []
    for part in without_unused_gfx(parts, code):
        if part in code:
            out.append(part)
        elif re.sub(r"/\*.*?\*/", "", part, flags=re.S).lstrip().startswith("#"):
            out.append(re.sub(r"^#define\s+(\w+)", r"#undef \1\n\g<0>", part, flags=re.M))
        elif re.fullmatch(r"(\s*extern\b[^;{]*;)+\s*", re.sub(r"/\*.*?\*/", "", part, flags=re.S)):
            out.append(part)  # repeatable; macros a harness sets before this view apply
        elif part.strip():
            out.append(f"#ifndef {guard}\n{part.rstrip()}\n#endif\n")
        else:
            out.append(part)
    out.append(f"#ifndef {guard}\n#define {guard}\n#endif\n")
    return "".join(out)


def row_function(chunk: str, names: dict[str, str]) -> bool:
    """Whether chunk defines a function that has a func_ address."""
    found = items(chunk)
    if not found or not found[-1][1]:
        return False
    return bool(re.fullmatch(r"func_[0-9A-F]{8}", names.get(found[-1][1], found[-1][1])))


# offroad_gfx.h pulls in the SDK's gbi.h, which host tests cannot include. A
# view whose functions build no display list leaves it out, together with the
# declarations that need its types.
GFX_TOKENS = re.compile(r"\b(Gfx|Vtx|Mtx|gDisplayListHead|gVtxHead|SetVtx|gSP\w*|gDP\w*|G_[A-Z0-9_]+)\b")


def without_unused_gfx(parts: list[str], code: list[str]) -> list[str]:
    if any(GFX_TOKENS.search(re.sub(r"/\*.*?\*/", "", p, flags=re.S)) for p in code):
        return parts
    kept = []
    for part in parts:
        if part in code:
            kept.append(part)
            continue
        bare = re.sub(r"/\*.*?\*/", "", part, flags=re.S)
        if GFX_TOKENS.search(bare) and not bare.lstrip().startswith("#"):
            continue
        kept.append("".join(l for l in part.splitlines(True) if '"offroad_gfx.h"' not in l))
    return kept


def source_path(name: str, repo: Path = REPO) -> Path:
    """The file that holds name's code: its c_targets file or its module."""
    single = repo / "src" / "c_targets" / f"{name}.c"
    if single.exists():
        return single
    found = module_for(name, repo)
    if not found:
        raise SystemExit(f"no source for {name}")
    return found[0]


def all_sources(repo: Path = REPO) -> list[Path]:
    """Every C source of the build: c_targets files and modules."""
    return sorted((repo / "src" / "c_targets").glob("*.c")) + [p for p, _s, _e in modules(repo) if p.suffix == ".c"]


def function_source(name: str, repo: Path = REPO) -> Path:
    """Path of a C file that defines just `name` (with its declarations)."""
    single = repo / "src" / "c_targets" / f"{name}.c"
    if single.exists():
        return single
    found = module_for(name, repo)
    if not found:
        raise SystemExit(f"no source for {name}")
    path = VIEW_DIR / "src" / "c_targets" / f"{name}.c"
    text = view_text(found[0], name, repo)
    path.parent.mkdir(parents=True, exist_ok=True)
    if not path.exists() or path.read_text() != text:
        path.write_text(text)
    return path


def resolve_includes(text: str, repo: Path = REPO, inline: bool = False) -> str:
    """Point each `#include "src/c_targets/func_X.c"` of a host-test harness
    at a file that exists: the c_targets file, or a module view (see
    view_text: several views of one module can share a harness). With
    inline, the included text replaces each #include line instead."""
    def repl(m):
        path = function_source(m.group(1), repo)
        return path.read_text() if inline else f'#include "{path}"'
    return re.sub(r'#include "src/c_targets/(func_[0-9A-F]{8})\.c"', repl, text)


def mutate(harness: str, name: str, old: str, new: str, repo: Path = REPO) -> str:
    """A harness with its c_targets includes inlined and `old` replaced by
    `new` inside function `name` (where it must occur once): for the
    mutation checks of host tests."""
    text = resolve_includes(harness, repo, inline=True)
    single = repo / "src" / "c_targets" / f"{name}.c"
    body = single.read_text() if single.exists() else functions(module_for(name, repo)[0], repo)[name]
    if body.count(old) != 1 or text.count(body) != 1:
        raise SystemExit(f"mutation anchor of {name} occurs {body.count(old)} times: {old!r}")
    return text.replace(body, body.replace(old, new))


def row_source(directory: Path, name: str, repo: Path = REPO) -> Path:
    """directory/name.c if it exists (a draft directory, or src/c_targets),
    else the function's source via function_source."""
    path = Path(directory) / f"{name}.c"
    return path if path.exists() else function_source(name, repo)


def manifest_rows(repo: Path = REPO) -> list[tuple[str, int]]:
    rows = []
    for line in (repo / "configs" / "offroad.c_replacements.tsv").read_text().splitlines()[1:]:
        name, _next, size = line.split("\t")[:3]
        rows.append((name, int(size, 16)))
    return rows


def write_all_views(repo: Path = REPO) -> int:
    """Write a view for every manifest row a module defines code for."""
    count = 0
    for path, start, end in modules(repo):
        if path.suffix != ".c":
            continue
        defined = {address(n) for n in functions(path, repo) if re.fullmatch(r"func_[0-9A-F]{8}", n)}
        for name, size in manifest_rows(repo):
            a = address(name)
            if start <= a < end and any(a <= d < a + size for d in defined):
                function_source(name, repo)
                count += 1
    return count


def main() -> int:
    if sys.argv[1:2] == ["list"]:
        for path, start, end in modules():
            count = len(functions(path)) if path.suffix == ".c" else len(re.findall(r"^\s*\.globl\s", path.read_text(), re.M))
            print(f"{path.relative_to(REPO)}\t0x{start:08X}\t0x{end:08X}\t{count} functions")
    elif sys.argv[1:2] == ["view"]:
        text = view_text(module_for(sys.argv[2])[0], sys.argv[2])
        if len(sys.argv) > 3:
            Path(sys.argv[3]).write_text(text)
        else:
            sys.stdout.write(text)
    elif sys.argv[1:2] == ["views"]:
        print(write_all_views(), "views in", VIEW_DIR)
    else:
        raise SystemExit(__doc__)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
