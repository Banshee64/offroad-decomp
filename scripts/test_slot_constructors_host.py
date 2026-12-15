#!/usr/bin/env python3
"""Check exact slot constructors and guarded callers, with allocation/lookup stubs."""
from pathlib import Path
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
HARNESS = r'''
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <setjmp.h>
#define OFFROAD_HOST_TEST
#include "src/c_targets/func_8003BE78.c"
#include "src/c_targets/func_8003C080.c"
#include "src/c_targets/func_8003BC50.c"
#include "src/c_targets/func_8003BD1C.c"
#include "src/c_targets/func_8003C1D4.c"
s32 D_8006E658; u32 D_80103B78, D_80097088, D_8006EA20[4], D_8006EA58[4], D_8007F9B0;
u32 D_801E1118[4], D_80105FA4, D_80096970, D_8006EA90[4];
s32 D_80096A34;
u32 *D_8006EB00[4];
u32 D_801EC970[4], D_800903EC, D_80102118;
s32 D_800971BC;
static u32 model[189], owner[128], object[24], entry[12], templates[4][4];
static u32 want_object[24], want_entry[12];
static float velocity[3];
static int kind, slot, selector, choice, failed, stage, lookup_calls, allocation_calls, motion_calls;
static int attached, change_flags, cases, random_calls;
static u32 input_flags;
static u32 *want_template;
static jmp_buf failure_boundary;
static u32 seed = 0x314159;
static u32 random32(void) { seed = seed * 1664525u + 1013904223u; return seed; }
static u32 bits(float value) { u32 result; memcpy(&result, &value, 4); return result; }
static void check(void) {
    assert(!memcmp(object, want_object, sizeof object));
    assert(!memcmp(entry, want_entry, sizeof entry));
}
s32 func_80046814(u32 bound) {
    assert(kind == 3 && bound == 4); random_calls++;
    /* Owner was captured before this call and must not be reread. */
    model[4] = 0;
    return choice;
}
void *func_80044510(u32 *source) {
    assert(source == want_template && allocation_calls++ == 0);
    return failed ? 0 : (void *)object;
}
Particle *func_8003BDAC(ParticleSprite *created, SceneObject *parent, u32 flags) {
    assert(stage++ == 0 && (u32 *)parent == owner && flags == input_flags);
    if (kind == 4 && failed) {
        assert(created == 0); longjmp(failure_boundary, 1);
    }
    assert((u32 *)created == object);
    object[6] = want_object[6] = flags | 0x1000;
    return (Particle *)entry;
}
static void expected_fields(void) {
    u32 *part = model + (slot * 26 + 70);
    if (kind == 4) {
        want_object[18] = (u32)D_800971BC;
        want_object[19] = D_800903EC;
        want_object[20] = D_80102118;
        return;
    }
    int fixed = kind == 1 || kind == 3;
    want_object[18] = fixed ? (u32)(uintptr_t)D_801E1118 : (u32)D_8006E658;
    want_object[19] = fixed ? D_80096970 + D_8006EA90[selector] : D_80097088 + D_8006EA20[selector];
    want_object[20] = fixed ? D_80105FA4 : D_80103B78;
    if (!fixed) {
        u32 mode = D_8006EA58[selector];
        want_object[23] = mode == 255 ? mode : mode | 0x60000000;
    }
    want_entry[2] = (u32)(uintptr_t)part;
    want_entry[3] = want_entry[4] = want_entry[5] = want_entry[9] = 0;
    if (attached) want_object[6] |= 4;
    else want_object[4] = (u32)(uintptr_t)owner + slot * 20 + 128;
}
void func_800448E8(SceneObject *created) {
    assert((u32 *)created == object && stage == 1 && (attached || kind == 4));
    expected_fields(); check(); motion_calls++;
    model[62] = 0x71234567;
    if (kind == 4) velocity[1] = -10.0f;
}
float func_8004239C(s32 phase, float *out) {
    assert(kind != 4 && phase == (s32)model[62] && out == (float *)&entry[8]);
    assert(stage == 1 && lookup_calls++ == 0);
    expected_fields(); check();
    *out = -0.5f;
    if (change_flags) object[6] ^= 3;
    return 0.25f;
}
static void run(int trial) {
    const s32 counts[] = {-2147483647-1, -1, 0, 89, 90, 99, 100};
    kind = trial % 5; slot = (trial / 5) % 4; selector = (trial / 20) % 4;
    failed = (trial & 128) != 0; attached = (trial & 256) != 0;
    change_flags = (trial & 512) != 0; choice = (trial / 80) % 6;
    D_80096A34 = counts[(trial / 160) % 7];
    stage = lookup_calls = allocation_calls = motion_calls = random_calls = 0;
    for (int i = 0; i < 24; i++) want_object[i] = object[i] = random32();
    for (int i = 0; i < 12; i++) want_entry[i] = entry[i] = random32();
    for (int i = 0; i < 189; i++) model[i] = random32();
    for (int i = 0; i < 128; i++) owner[i] = random32();
    for (int i = 0; i < 4; i++) {
        D_8006EB00[i] = templates[i];
        D_8006EA20[i] = random32(); D_8006EA90[i] = random32();
        D_8006EA58[i] = i == 0 ? 255 : random32();
    }
    D_8007F9B0 = 0x100;
    owner[5] = attached ? 0x100 : 0;
    model[4] = (u32)(uintptr_t)owner;
    model[slot * 26 + 70] = (trial & 1024) ? 0x80000000 : 0;
    model[slot * 26 + 88] = selector;
    model[62] = 1234;
    velocity[0] = -3.25f; velocity[1] = 6.0f; velocity[2] = 18.5f;
    D_8006E658 = (s32)random32(); D_80103B78 = random32(); D_80097088 = random32();
    D_80105FA4 = random32(); D_80096970 = random32();
    D_800971BC = random32(); D_800903EC = random32(); D_80102118 = random32();
    input_flags = kind == 2 ? 1 : kind == 3 ? 32 : kind == 4 ? 12 : (trial / 40) % 4;
    want_template = kind == 4 ? D_801EC970 : kind == 3 ? templates[choice >= 4 ? 3 : choice] : templates[2];
    volatile int allowed = kind < 2 || (kind == 2 && D_80096A34 < 90) ||
                  (kind == 3 && D_80096A34 < 90 && (model[slot * 26 + 70] & 0xc0000000)) ||
                  (kind == 4 && D_80096A34 < 100);
    u32 *volatile result = 0;
    if (setjmp(failure_boundary)) {
        assert(kind == 4 && allowed && failed && stage == 1 && allocation_calls == 1);
        assert(!memcmp(object, want_object, sizeof object)); cases++; return;
    }
    switch (kind) {
    case 0: result = (u32 *)func_8003BE78((ParticleSprite *)object, (Racer *)model, (RacerBody *)owner, slot, input_flags); break;
    case 1: result = (u32 *)func_8003C080((ParticleSprite *)object, (Racer *)model, (RacerBody *)owner, slot, input_flags); break;
    case 2: result = (u32 *)func_8003BD1C((Racer *)model, (RacerBody *)owner, slot, want_template); break;
    case 3: func_8003BC50((Racer *)model, slot); break;
    case 4: result = (u32 *)func_8003C1D4((RacerBody *)owner, (RacerVec3 *)velocity); break;
    }
    assert(!(kind == 4 && allowed && failed));
    if (!allowed || (kind >= 2 && failed)) {
        assert(stage == 0 && !result && !lookup_calls && !motion_calls);
        assert(allocation_calls == (allowed && kind >= 2)); check(); cases++; return;
    }
    assert(stage == 1 && allocation_calls == (kind >= 2));
    assert(random_calls == (kind == 3));
    expected_fields();
    want_object[6] = input_flags | 0x1000 | (attached && kind != 4 ? 4 : 0);
    if (kind == 4) {
        want_entry[6] = bits(velocity[0]);
        want_entry[7] = bits(velocity[1] + 9.68f);
        want_entry[8] = bits(velocity[2]);
        assert(result == object && motion_calls == 1 && !lookup_calls);
    } else {
        if (change_flags) want_object[6] ^= 3;
        int fixed = kind == 1 || kind == 3;
        float scale = !fixed && (want_object[6] & 1) ? -10.56f : -28.8f;
        want_entry[6] = bits(0.25f * scale); want_entry[8] = bits(-0.5f * scale);
        want_entry[7] = bits(fixed || (want_object[6] & 1) ? 0.0f : (want_object[6] & 2) ? 5.94f : 9.68f);
        assert(motion_calls == attached && lookup_calls == 1);
        if (kind != 3) assert(result == (kind == 2 ? object : entry));
    }
    check(); cases++;
}
int main(void) {
    assert((uintptr_t)model <= UINT32_MAX && (uintptr_t)object <= UINT32_MAX);
    for (int i = 0; i < 16384; i++) run(i);
    printf("Slot constructors and allocation gates: %d cases passed\n", cases);
}
'''


def main():
    with tempfile.TemporaryDirectory(prefix="slot-constructors-") as tmp:
        source, binary = Path(tmp) / "test.c", Path(tmp) / "test"
        variants = [("baseline", HARNESS)]
        mutations = [
            ("func_8003C080", "wheel = &racer->wheel[slot];", "wheel = &racer->wheel[slot ^ 1];"),
            ("func_8003BE78", "if (object->tag & 1)", "if (object->tag & 2)"),
            ("func_8003C1D4", "object = ObjAlloc(template);",
             "object = func_80044510(template); if (!object) return 0;"),
        ]
        for name, before, after in mutations:
            active = ROOT / "src/c_targets" / (name + ".c")
            text = active.read_text()
            assert text.count(before) == 1, (name, before)
            variants.append((name, HARNESS.replace(
                '#include "src/c_targets/' + name + '.c"', text.replace(before, after))))
        for name, harness in variants:
            source.write_text(harness)
            # -m32: the particle records (Racer, RacerBody, ParticleSprite,
            # Particle) hold pointers, laid over the harness word arrays.
            subprocess.run(["cc", "-m32", "-std=gnu99", "-O2", "-Wall", "-Wextra", "-Werror",
                        "-no-pie", "-fno-strict-aliasing", "-ffp-contract=off",
                        "-fsanitize=undefined", "-fno-sanitize-recover=all",
                        "-I", str(ROOT), "-I", str(ROOT / "include"),
                        str(source), "-o", str(binary)], check=True)
            if name == "baseline":
                subprocess.run([str(binary)], check=True)
            else:
                result = subprocess.run([str(binary)], capture_output=True, text=True)
                assert result.returncode != 0, f"mutation escaped: {name}"
        print("Slot constructor tests reject all 3 deliberate mutations")


if __name__ == "__main__":
    main()
