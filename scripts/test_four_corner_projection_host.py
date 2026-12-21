#!/usr/bin/env python3
"""Exercise the recovered four-corner projection caller on a native host."""
import subprocess
import tempfile
from pathlib import Path
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "scripts"))
from c_modules import function_source, resolve_includes  # functions merged into modules


ROOT = Path(__file__).resolve().parent.parent
SOURCE = function_source("func_80043784")


HARNESS = r'''#define OFFROAD_HOST_TEST
#include "offroad_types.h"
#include "FUNC_SOURCE"

s32 D_80103A18 = 11;
s32 D_8012C504 = 22;
s32 D_8012C494 = 33;
s32 D_80090488 = 44;
s32 D_801038AC = 1000;
s32 D_800969B4 = 2000;
static u32 packet[16];
DrawBlit *D_8010600C = (DrawBlit *)packet;
static s32 seen_vectors[4][3];
static s32 seen_phases[4][3];
static int transform_count;
static DrawSprite3D *seen_input;
static u32 seen_field4, seen_field38;
static void *submitted;

void func_800434E0(s32 *output, s32 *vector, s32 *phases) {
    int i;
    for (i = 0; i != 3; i++) {
        seen_vectors[transform_count][i] = vector[i];
        seen_phases[transform_count][i] = phases[i];
        output[i] = vector[i];
    }
    transform_count++;
}
float func_80042A30(float value) { (void)value; return -0.5f; }
void func_800436F8(DrawSprite3D *input, u32 field4, u32 field38) {
    seen_input = input;
    seen_field4 = field4;
    seen_field38 = field38;
}
void func_80015160(DrawBlit *value) { submitted = value; }

static int projected(s32 component, s32 origin) {
    return (s32)(128.0f * (float)component + 0.01f) + origin;
}

int main(void) {
    DrawSprite3D input = {
        300, 210,
        {{1, 2, 3}, {4, 5, 6}, {-7, -8, 9}, {10, -11, 12}}
    };
    s32 expected[4][3] = {
        {45, 12, 3}, {48, 15, 6}, {37, 2, 9}, {54, -1, 12}
    };
    int i, j;
    func_80043784(&input, 0x12345678, 0x9abcdef0);
    if (transform_count != 4 || seen_input != &input ||
        seen_field4 != 0x12345678 || seen_field38 != 0x9abcdef0 ||
        submitted != (void *)packet) return 1;
    for (i = 0; i != 4; i++) {
        for (j = 0; j != 3; j++) {
            if (seen_vectors[i][j] != expected[i][j]) return 2;
        }
        if (seen_phases[i][0] != 11 || seen_phases[i][1] != 22 ||
            seen_phases[i][2] != 33) return 3;
        if (packet[2 + i * 2] != (u32)projected(expected[i][0], 1256) ||
            packet[3 + i * 2] != (u32)projected(expected[i][1], 2200)) return 4;
    }
    return 0;
}
'''


def main():
    with tempfile.TemporaryDirectory(prefix="offroad-four-corner-host-") as temp:
        temp = Path(temp)
        source = temp / "test.c"
        binary = temp / "test"
        source.write_text(HARNESS.replace("FUNC_SOURCE", str(SOURCE)))
        subprocess.run(["cc", "-std=c99", "-I", str(ROOT / "include"),
                        str(source), "-o", str(binary)], check=True)
        subprocess.run([str(binary)], check=True)
    print("four-corner projection: host semantic harness passed")


if __name__ == "__main__":
    main()
