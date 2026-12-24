#!/usr/bin/env python3
"""Check RSP matrix word layout, signed conversion, truncation and identity."""
import subprocess
import sys
import tempfile
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "scripts"))
from c_modules import function_source, resolve_includes  # functions merged into modules

ROOT = Path(__file__).resolve().parent.parent
HARNESS = r'''
#include <assert.h>
#include <string.h>
#include "src/c_targets/func_8005D420.c"
#include "src/c_targets/func_8005D5B0.c"

int main(void) {
    struct { u32 before, words[16], after; } packed;
    struct { u32 before; float values[4][4]; u32 after; } decoded;
    float input[4][4] = {
        {1.5f, -2.25f, 0.0f, -0.5f},
        {32767.0f, -32768.0f, 1.0f/65536, -1.0f/65536},
        {0.5f/65536, -0.5f/65536, 2.75f, -3.75f},
        {1.0f, 0.0f, 0.0f, 1.0f}
    };
    const u32 expected[16] = {
        0x0001fffd, 0x0000ffff, 0x7fff8000, 0x0000ffff,
        0x00000000, 0x0002fffc, 0x00010000, 0x00000001,
        0x8000c000, 0x00008000, 0x00000000, 0x0001ffff,
        0x00000000, 0xc0004000, 0x00000000, 0x00000000
    };
    const u32 ident[16] = {
        0x00010000, 0, 0x00000001, 0,
        0, 0x00010000, 0, 0x00000001,
        0, 0, 0, 0, 0, 0, 0, 0
    };
    int i, j;
    packed.before = decoded.before = 0x12345678;
    packed.after = decoded.after = 0xabcdef01;
    memset(packed.words, 0xa5, sizeof(packed.words));
    func_8005D420(input, packed.words);
    assert(memcmp(packed.words, expected, sizeof(expected)) == 0);
    assert(packed.before == 0x12345678 && packed.after == 0xabcdef01);

    /* Decode independently supplied words, not just the encoder's output. */
    memcpy(packed.words, expected, sizeof(expected));
    func_8005D4B8(decoded.values, packed.words);
    for (i = 0; i < 4; i++)
        for (j = 0; j < 4; j++)
            assert(decoded.values[i][j] == ((i == 2 && j < 2) ? 0.0f : input[i][j]));
    assert(decoded.before == 0x12345678 && decoded.after == 0xabcdef01);
    assert(memcmp(packed.words, expected, sizeof(expected)) == 0);
    func_8005D5B0(packed.words);
    assert(memcmp(packed.words, ident, sizeof(ident)) == 0);
    assert(packed.before == 0x12345678 && packed.after == 0xabcdef01);
    return 0;
}
'''


def main():
    with tempfile.TemporaryDirectory(prefix="offroad-matrix-") as directory:
        source = Path(directory) / "test.c"
        binary = Path(directory) / "test"
        source.write_text(resolve_includes(HARNESS))
        for optimization in ("-O0", "-O2"):
            subprocess.run(["cc", "-std=c99", optimization, "-fsanitize=undefined",
                            "-fno-sanitize-recover=all", "-I", str(ROOT),
                            "-I", str(ROOT / "include"), str(source),
                            "-o", str(binary)], check=True)
            subprocess.run([str(binary)], check=True)
    print("Matrix conversions: packing, signed values, truncation, identity and canaries passed (O0/O2, UBSan)")


if __name__ == "__main__":
    main()
