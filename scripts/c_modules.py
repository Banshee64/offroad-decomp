#!/usr/bin/env python3
"""C modules: one source file for several retail functions.

A module is a C file under src/ (outside src/c_targets) whose first lines hold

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
MODULE_RE = re.compile(r"/\*\s*module:\s*(0x[0-9A-Fa-f]{8})\s+(0x[0-9A-Fa-f]{8})\s*\*/")
VIEW_DIR = REPO / "build" / "function_views"
SOURCE_DIRS = ("src/game", "src/audio", "src/libultra")


def address(name: str) -> int:
    return int(name[5:], 16)


def modules(repo: Path = REPO) -> list[tuple[Path, int, int]]:
    found = []
    for directory in SOURCE_DIRS:
        for path in sorted((repo / directory).glob("*.c")):
            match = MODULE_RE.search(path.read_text(errors="replace")[:2000])
            if match:
                found.append((path, int(match.group(1), 16), int(match.group(2), 16)))
    return found


def module_for(name: str, repo: Path = REPO):
    a = address(name)
    for path, start, end in modules(repo):
        if start <= a < end:
            return path, start, end
    return None


def aliases(repo: Path = REPO) -> dict[str, str]:
    """Readable function name -> func_XXXXXXXX, from offroad_names.h."""
    table = {}
    for line in (repo / "include" / "offroad_names.h").read_text().splitlines():
        m = re.match(r"#define (\w+) (func_[0-9A-F]{8})\b", line)
        if m:
            table[m.group(1)] = m.group(2)
    return table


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
            if head.rstrip().endswith(")"):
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
                if head.rstrip().endswith(")"):
                    k = text.find("\n", i)
                    close(n if k < 0 else k + 1)
                    head_end = None
                    i = k + 1 if k >= 0 else n
                    continue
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


def view_text(path: Path, name: str, repo: Path = REPO) -> str:
    """Every declaration of the module plus the functions in name's row (a
    row can hold several functions); helpers without an address stay too."""
    names = aliases(repo)
    start, end = address(name), row_end(name, repo)
    parts, found = [], False
    for chunk, defined in items(path.read_text()):
        target = names.get(defined, defined) if defined else None
        if target is None or not re.fullmatch(r"func_[0-9A-F]{8}", target):
            parts.append(chunk)
        elif start <= address(target) < end:
            parts.append(chunk)
            found = True
    if not found:
        raise SystemExit(f"{path} does not define {name}")
    return "".join(parts)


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
    return sorted((repo / "src" / "c_targets").glob("*.c")) + [p for p, _s, _e in modules(repo)]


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


def resolve_includes(text: str, repo: Path = REPO) -> str:
    """Point each `#include "src/c_targets/func_X.c"` of a host-test harness
    at a file that exists: the c_targets file, or the module view."""
    def repl(m):
        name = m.group(1)
        if (repo / "src" / "c_targets" / f"{name}.c").exists():
            return m.group(0)
        return f'#include "{function_source(name, repo)}"'
    return re.sub(r'#include "src/c_targets/(func_[0-9A-F]{8})\.c"', repl, text)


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
            print(f"{path.relative_to(REPO)}\t0x{start:08X}\t0x{end:08X}\t{len(functions(path))} functions")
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
