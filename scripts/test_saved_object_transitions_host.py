#!/usr/bin/env python3
"""Check active saved-state C and two unpromoted transition drafts with helper stubs."""
import argparse
from pathlib import Path
import subprocess
import tempfile
import sys
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "scripts"))
from c_modules import resolve_includes  # functions merged into modules

ROOT = Path(__file__).resolve().parents[1]
HARNESS = r'''
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#define OFFROAD_HOST_TEST
@SOURCES@
GameTask *D_80106000;
u32 D_80101F90[2048];
s32 D_80100200[65536]; /* gPropKnockedAngle */
s32 D_800969AC;
u32 D_8007F970 = 0x80, D_8007F9AC = 0x100, D_8007F9A8 = 0x200, D_8007F96C = 0x400;
static u32 object[32], contexts[2][8];
static u32 events[512][4];
static unsigned event_count, conversions, yields, mode;
static float companion, sine_value;
static void event(u32 kind, u32 a, u32 b, u32 c) {
    assert(event_count < 512);
    events[event_count][0] = kind; events[event_count][1] = a;
    events[event_count][2] = b; events[event_count++][3] = c;
}
static u32 float_bits(float x) { u32 bits; memcpy(&bits, &x, 4); return bits; }
static u32 pointer(void *p) { assert((uintptr_t)p <= UINT32_MAX); return (u32)(uintptr_t)p; }
float func_8004239C(s32 phase, float *out) {
    event(1, phase, 0, 0); *out = companion; return sine_value;
}
s32 func_8002837C(float *value) {
    u32 result;
    assert(*value > -2147483648.0f && *value < 2147483648.0f);
    result = (u32)(s32)*value;
    event(2, float_bits(*value), object[15], object[17]);
    conversions++;
    if (mode & 1) {
        object[15] += 0x13579;
        object[17] -= 0x24680;
        object[5] ^= 0x80;
    }
    *value = 0.125f;
    return result;
}
AnimState *func_80004278(SceneObject *o) {
    u32 *p = (u32 *)o;
    assert(p == object);
    event(3, p[5], p[15], p[17]);
    p[5] ^= 0x1800;
    if (mode & 2) { D_8007F9AC = 0x180; D_8007F96C = 0x8400; }
    return 0;
}
void func_80043FBC(s32 a, s32 b) {
    assert(a == 0 && b == 1);
    event(4, object[15], object[17], ((u32 *)D_80106000)[6]);
    assert(++yields < 64);
    D_800969AC = 1 + yields % 4;
    if (mode & 2) {
        D_80106000 = (GameTask *)contexts[yields & 1];
        ((float *)D_80106000)[6] = (float)(yields * 6);
        object[15] ^= 0x12345678;
        object[17] ^= 0x87654321;
    }
}
void func_80043FF0(void) {
    event(5, object[5], object[22], ((u32 *)D_80106000)[6]);
}
static void cleanup(int finish) {
    u32 flags;
    if (object[5] & D_8007F970) func_80004278((SceneObject *)object);
    flags = object[5] & ~D_8007F9AC;
    object[22] = 0;
    object[5] = flags;
    object[5] = flags & ~D_8007F96C;
    if (finish) func_80043FF0();
}
static void apply_oracle(void) {
    unsigned id = ((u16 *)object)[14];
    float x, z;
    u32 converted;
    if (!(D_80101F90[id / 32] & (1U << (id % 32)))) return;
    if (object[5] & 4) {
        object[16] = D_80100200[id]; object[15] -= 0x40000000U;
    } else {
        z = func_8004239C(object[16] - D_80100200[id], &x);
        x = x * 1073741824.0f;
        converted = func_8002837C(&x); object[15] = object[15] - converted;
        z = z * 1073741824.0f;
        converted = func_8002837C(&z); object[17] = object[17] - converted;
    }
    cleanup(0);
}
static void transition_oracle(int paired) {
    unsigned id = ((u16 *)object)[14];
    u32 x = object[15], z = object[17], phase, converted;
    float first = 0, second = 0, progress, value;
    object[5] &= ~D_8007F9A8;
    D_80100200[id] = ((u32 *)D_80106000)[6];
    phase = object[16] - ((u32 *)D_80106000)[6];
    if (!paired) object[16] = ((u32 *)D_80106000)[6];
    D_80101F90[id / 32] |= 1U << (id % 32);
    if (paired) second = func_8004239C(phase, &first);
    ((u32 *)D_80106000)[6] = 0;
    for (;;) {
        value = (float)D_800969AC * 9.0f;
        progress = ((float *)D_80106000)[6] + value;
        ((float *)D_80106000)[6] = progress;
        value = paired ? (first * progress) * 11930465.0f : progress * 11930465.0f;
        converted = func_8002837C(&value);
        object[15] = x - converted;
        if (paired) {
            value = (second * progress) * 11930465.0f;
            converted = func_8002837C(&value); object[17] = z - converted;
        }
        if (progress >= 90.0f) break;
        func_80043FBC(0, 1);
    }
    cleanup(1);
}
static void reset(unsigned id, unsigned flags, unsigned selected, int step) {
    unsigned i;
    for (i = 0; i < 32; i++) object[i] = 0x81234567U + i * 0x13579U;
    object[5] = 0x700 | flags;
    ((u16 *)object)[14] = id;
    memset(contexts, 0, sizeof(contexts));
    contexts[0][5] = contexts[1][5] = pointer(object);
    contexts[0][6] = 0x76543210;
    D_80106000 = (GameTask *)contexts[0]; D_800969AC = step;
    D_80101F90[id / 32] = selected ? 0xffffffffU : ~(1U << (id % 32));
    D_80100200[id] = 0xfedcba98;
    D_8007F970 = 0x80; D_8007F9AC = 0x100; D_8007F9A8 = 0x200; D_8007F96C = 0x400;
    event_count = conversions = yields = 0;
    memset(events, 0, sizeof(events));
    companion = (id & 1) ? -0.5f : 0.25f;
    sine_value = (id & 2) ? 0.75f : -0.25f;
}
typedef struct {
    u32 object[32], contexts[2][8], events[512][4], saved, bits, masks[2];
    unsigned event_count, conversions, yields, context_index;
    s32 step;
} Snapshot;
static void snapshot(Snapshot *s, unsigned id) {
    memset(s, 0, sizeof(*s));
    memcpy(s->object, object, sizeof(object)); memcpy(s->contexts, contexts, sizeof(contexts));
    memcpy(s->events, events, sizeof(events)); s->saved = D_80100200[id];
    s->bits = D_80101F90[id / 32]; s->masks[0] = D_8007F9AC; s->masks[1] = D_8007F96C;
    s->event_count = event_count; s->conversions = conversions; s->yields = yields;
    s->context_index = D_80106000 == (GameTask *)contexts[1]; s->step = D_800969AC;
}
int main(void) {
    unsigned id, flags, selected, cases = 0, transitions = 0, i, kind;
    static const unsigned ids[] = {0, 1, 31, 32, 63, 255, 256, 32768, 65535};
    static const int steps[] = {-1, 0, 1, 3, 10, 15};
    Snapshot actual, expected;
    for (id = 0; id < 65536; id++) for (flags = 0; flags < 4; flags++)
    for (selected = 0; selected < 2; selected++) {
        mode = id % 4;
        reset(id, (flags & 1 ? 4 : 0) | (flags & 2 ? 0x80 : 0), selected, 1);
        func_80049620((void *)object); snapshot(&actual, id);
        reset(id, (flags & 1 ? 4 : 0) | (flags & 2 ? 0x80 : 0), selected, 1);
        apply_oracle(); snapshot(&expected, id);
        assert(!memcmp(&actual, &expected, sizeof(actual))); cases++;
    }
    for (kind = 0; kind < 2; kind++) for (id = 0; id < sizeof(ids)/sizeof(ids[0]); id++)
    for (flags = 0; flags < 2; flags++) for (selected = 0; selected < 2; selected++)
    for (mode = 0; mode < 4; mode++) for (i = 0; i < sizeof(steps)/sizeof(steps[0]); i++) {
        reset(ids[id], flags ? 0x80 : 0, selected, steps[i]);
        if (kind) func_80049910(); else func_8004976C(); snapshot(&actual, ids[id]);
        reset(ids[id], flags ? 0x80 : 0, selected, steps[i]);
        transition_oracle(kind); snapshot(&expected, ids[id]);
        assert(!memcmp(&actual, &expected, sizeof(actual))); transitions++;
    }
    printf("saved-state application: %u cases passed\n", cases);
    printf("scheduler transitions: %u cases passed\n", transitions);
    return 0;
}
'''


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--candidates', action='store_true')
    args = parser.parse_args()
    directory = 'src/nonmatching/state' if args.candidates else 'src/c_targets'
    includes = f'#include "{directory}/func_80049620.c"\n'
    # The drafts declare gPropKnockedAngle (D_80100200) as u32[]; give them a
    # u32 view of the same words.
    includes += '#define D_80100200 D_80100200_u32_view\n'
    includes += '\n'.join(f'#include "src/nonmatching/state/func_{address}.c"'
                          for address in ('8004976C', '80049910'))
    includes += '\n#undef D_80100200\n'
    includes += '__asm__(".globl D_80100200_u32_view\\n.set D_80100200_u32_view, D_80100200");\n'
    with tempfile.TemporaryDirectory(prefix='saved-object-transitions-') as tmp:
        source, binary = Path(tmp) / 'test.c', Path(tmp) / 'test'
        source.write_text(resolve_includes(HARNESS.replace('@SOURCES@', includes)))
        # func_80049620 takes a SceneObject (32-bit layout over object[]), so
        # the harness is built with -m32.
        subprocess.run(['cc', '-m32', '-std=gnu99', '-O2', '-Wall', '-Wextra', '-Werror',
                        '-no-pie', '-fno-strict-aliasing', '-ffp-contract=off',
                        '-fsanitize=undefined', '-fno-sanitize-recover=all',
                        # func_80049620 tests bit 31 with (1 << bit), as the
                        # target's sllv does; only that shift base check is off.
                        '-fno-sanitize=shift-base',
                        # The s32 angle updates wrap, as the target's subu/addu do.
                        '-fwrapv',
                        '-I', str(ROOT), '-I', str(ROOT / 'include'),
                        str(source), '-o', str(binary)], check=True)
        subprocess.run([str(binary)], check=True)


if __name__ == '__main__':
    main()
