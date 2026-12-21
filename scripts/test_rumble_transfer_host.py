#!/usr/bin/env python3
"""Synthetic branch/state tests for the rumble, transfer, and pak-query group."""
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
s32 D_80102210;
u32 D_800827F4[4];
s32 D_800839CC[4];
GameTask *D_80106000;
s16 D_80102250[4], D_80103AF8[4], D_80096368[4], D_80090484[4];
s16 D_801001B8[4], D_80094B4C[4], D_801021BC[4], D_801067A0[4];
OSPfs D_801037C0[4]; /* gRumbleFs */
OSMesgQueue D_801067D8;
u32 D_800839A0;
s32 D_80000300, D_800839C4[4];
AssetEntry *D_800839A4;
OSPfs D_800D5328[4]; /* -m32: 0x68 bytes, as on the N64 */
u8 D_800839C0[4], D_800839B0[16];
static u32 context[8], task[8], port, tag, transfer_args[4];
static unsigned calls, alloc_ok, transfer_calls, cases, event_count, cursor;
static s32 transfer_result, find_result, free_result, failed_file;
static u32 free_value;
static unsigned find_calls, free_calls, state_calls, mutate;
struct event { int kind; s32 value; };
static struct event events[2048];
static void event(int kind, s32 value) {
    assert(cursor < event_count);
    assert(events[cursor].kind == kind && events[cursor].value == value);
    cursor++;
}
static void expect(int kind, s32 value) {
    assert(event_count < sizeof(events) / sizeof(*events));
    events[event_count++] = (struct event){kind, value};
}
void func_800440E8(u32 a, u32 b) { assert(!calls++ && a == tag && b == tag); }
void *func_80043CF0(OffroadSchedulerCallback entry, u32 value) {
    assert(calls++ == 1 && value == tag);
    assert((uintptr_t)entry == (uintptr_t)func_8004DDC4);
    return alloc_ok ? (void *)task : 0;
}
s32 func_80060440(OSPfs *device) {
    assert(device == &D_801037C0[port]); event(1, 0); return -7;
}
s32 func_800602B0(OSPfs *device) {
    assert(device == &D_801037C0[port]); event(3, 0); return -9;
}
s32 func_800605D0(OSMesgQueue *queue, OSPfs *device, s32 slot) {
    assert(queue == &D_801067D8 && device == &D_801037C0[port] && slot == (s32)port);
    assert(D_80102250[port] == -1); event(5, 0); return -11;
}
void func_80043FF0(void) { event(6, 0); }
void func_80043FBC(s32 zero, s32 delay) {
    unsigned phase = D_800827F4[port];
    assert(zero == 0 && phase <= 1);
    event(phase ? 2 : 4, delay);
    /* A yield may change global timing and the current scheduler context. */
    context[5] = (port + 1) % 4;
    if (mutate) {
        D_80103AF8[port] = 3;
        if (phase) D_80096368[port] = 4;
        else D_80090484[port] = 5;
    }
}
s32 func_8004EBF0(u32 start, u32 dest, s32 length, u32 mode) {
    transfer_calls++;
    assert(start == transfer_args[0] && dest == transfer_args[1]);
    assert((u32)length == transfer_args[2] && mode == transfer_args[3]);
    return transfer_result;
}
s32 func_8004D5C0(OSPfs *device, u32 company, u32 game, u8 *name, u8 *ext, s32 *file) {
    find_calls++;
    assert(device == &D_800D5328[port] && company == 0x3544);
    assert(game == (D_80000300 ? 0x4e4f4645U : 0x4e4f4650U));
    assert(name == D_800839B0 && ext == D_800839C0);
    *file = 7; return find_result;
}
s32 func_8005FD30(OSPfs *device, s32 *bytes) {
    assert(find_calls == 1 && device == &D_800D5328[port]);
    free_calls++; *bytes = free_value; return free_result;
}
s32 func_8005F960(OSPfs *device, s32 file, OSPfsState *state) {
    assert(free_calls == 1 && device == &D_800D5328[port]);
    assert(file == (s32)state_calls++);
    memset(state, 0xa5, 32); return file == failed_file ? -1 : 0;
}
static void test_request(void) {
    static const u32 values[] = {0, 1, 0x7fff, 0x8000, 0xffff, 0x12340001, 0xffffffff};
    unsigned a, b, enabled, blocked, i;
    s16 *arrays[] = {D_80102250, D_80103AF8, D_80096368, D_80090484,
        D_801001B8, D_80094B4C, D_801021BC, D_801067A0};
    assert((uintptr_t)func_8004DDC4 <= UINT32_MAX);
    for (port = 0; port < 4; port++) for (a = 0; a < 7; a++)
    for (b = 0; b < 7; b++) for (enabled = 0; enabled < 2; enabled++)
    for (blocked = 0; blocked < 3; blocked++) for (alloc_ok = 0; alloc_ok < 2; alloc_ok++) {
        u32 v = values[a];
        int eligible = enabled && (s16)v >= (s16)values[b] && blocked != 1;
        for (i = 0; i < 8; i++) {
            unsigned p; for (p = 0; p < 4; p++) arrays[i][p] = -123;
        }
        D_80102250[port] = values[b]; D_800839CC[port] = enabled;
        D_80102210 = blocked; calls = 0; memset(task, 0x55, sizeof(task));
        tag = ((port + 1) << 16) | 0x5a000000;
        func_8004DC50(port, v, v+1, v+2, v+3, v+4, v+5, v+6, v+7);
        assert(calls == (eligible ? 2U : 0U));
        for (i = 0; i < 8; i++) {
            unsigned p; for (p = 0; p < 4; p++) {
                s16 expected = -123;
                if (p == port) expected = eligible && alloc_ok ? (s16)(v+i) : (i ? -123 : (s16)values[b]);
                assert(arrays[i][p] == expected);
            }
        }
        for (i = 0; i < 8; i++) assert(task[i] == (eligible && alloc_ok && i == 5 ? port : 0x55555555));
        cases++;
    }
}
static void test_worker(void) {
    unsigned seed;
    for (port = 0; port < 4; port++) for (seed = 0; seed < 256; seed++)
    for (mutate = 0; mutate < 2; mutate++) {
        s16 duration = seed % 3 == 0 ? -(s16)(seed % 4) : (s16)(1 + seed % 80);
        s16 on = 1 + seed % 7, off = 1 + seed % 5;
        s16 on_delta = seed % 4, off_delta = seed % 3;
        s16 on_limit = (s16)(seed % 5) - 1, off_limit = (s16)(seed % 7) - 1;
        u32 on_count = 0, off_count = 0, active = 0x12345678;
        if (seed == 254) { duration = 1; on = off = 1; on_delta = off_delta = 32767; on_limit = off_limit = 0; }
        if (seed == 255) duration = -32768;
        D_80103AF8[port] = duration; D_80096368[port] = on; D_80090484[port] = off;
        D_801001B8[port] = on_delta; D_80094B4C[port] = off_delta;
        D_801021BC[port] = on_limit; D_801067A0[port] = off_limit;
        D_800827F4[port] = active; D_80102250[port] = 31;
        event_count = cursor = 0;
        while (duration > 0) {
            expect(1, 0); expect(2, on);
            if (mutate) { duration = 3; on = 4; }
            duration = (u16)duration - (u16)on;
            if ((s16)++on_count >= on_limit) { on_count = 0; on = (u16)on + (u16)on_delta; }
            expect(3, 0); expect(4, off);
            if (mutate) { duration = 3; off = 5; }
            duration = (u16)duration - (u16)off;
            if ((s16)++off_count >= off_limit) { off_count = 0; off = (u16)off + (u16)off_delta; }
            active = 0;
        }
        expect(5, 0); expect(3, 0); expect(6, 0);
        context[5] = port; D_80106000 = (GameTask *)context; func_8004DDC4();
        assert(cursor == event_count && D_80103AF8[port] == duration);
        assert(D_80096368[port] == on && D_80090484[port] == off);
        assert(D_800827F4[port] == active && D_80102250[port] == -1); cases++;
    }
}
static void test_transfer(void) {
    static u32 table[16];
    static const u32 values[] = {0, 1, 2, 3, 0x7fffffff, 0x80000000U, 0xfffffffeU, 0xffffffffU};
    unsigned a, b, flags, dest, mode, index;
    D_800839A4 = (AssetEntry *)table; D_800839A0 = 2;
    for (a = 0; a < 8; a++) for (b = 0; b < 8; b++) for (flags = 0; flags < 4; flags++)
    for (dest = 0; dest < 2; dest++) for (mode = 0; mode < 2; mode++)
    for (index = 0; index < 5; index++) {
        u32 slot = index == 4 ? UINT32_MAX : index;
        u32 start = 0xfffffff0U, length = values[a], request = values[b];
        s32 result, expected;
        unsigned i; for (i = 0; i < 4; i++) {
            table[i*4] = start; table[i*4+1] = start + length;
            table[i*4+2] = 0x81234560 + i; table[i*4+3] = flags;
        }
        transfer_args[0] = start; transfer_args[1] = dest ? 0x80400000 : 0x81234560 + index;
        if (mode && request < length) length = request;
        if (mode) length += length & 1;
        transfer_args[2] = length; transfer_args[3] = 6;
        transfer_calls = 0; transfer_result = (s32)values[(a+b) % 8];
        expected = slot > 2 ? -1 : flags & 1 ? 1 : transfer_result;
        result = mode ? func_8004E060(slot, dest ? 0x80400000 : 0, request)
                      : func_8004DFE8(slot, dest ? 0x80400000 : 0);
        assert(result == expected && transfer_calls == (unsigned)(slot <= 2 && !(flags & 1))); cases++;
    }
}
static void test_pak(void) {
    static const u32 sizes[] = {0, 0x7ff, 0x800, 0x801, 0xffffffff};
    unsigned enabled, region, size;
    for (port = 0; port < 4; port++) for (region = 0; region < 2; region++)
    for (enabled = 0; enabled < 2; enabled++) for (find_result = -1; find_result <= 1; find_result++)
    for (free_result = -1; free_result <= 1; free_result++) for (size = 0; size < 5; size++)
    for (failed_file = -1; failed_file < 16; failed_file++) {
        s32 result, expected = 0;
        unsigned found = enabled != 0, freed = found && find_result != 0;
        unsigned queried = freed && !free_result && sizes[size] >= 0x800;
        D_80000300 = region; D_800839C4[port] = enabled; free_value = sizes[size];
        find_calls = free_calls = state_calls = 0;
        if (freed && !free_result && (free_value < 0x800 || failed_file == -1)) expected = 1;
        result = func_8004E0F0(port);
        assert(result == expected && find_calls == found && free_calls == freed);
        assert(state_calls == (queried ? (failed_file < 0 ? 16U : (unsigned)failed_file + 1) : 0)); cases++;
    }
}
int main(void) {
    test_request(); test_worker(); test_transfer(); test_pak();
    printf("rumble/transfer/pak: %u synthetic cases passed\n", cases);
}
'''


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--candidates', action='store_true')
    args = parser.parse_args()
    directory = 'src/nonmatching/state' if args.candidates else 'src/c_targets'
    names = ('8004DC50', '8004DDC4', '8004DFE8', '8004E060', '8004E0F0')
    includes = '\n'.join(f'#include "{directory}/func_{name}.c"' for name in names)
    with tempfile.TemporaryDirectory(prefix='rumble-transfer-') as tmp:
        source, binary = Path(tmp) / 'test.c', Path(tmp) / 'test'
        source.write_text(resolve_includes(HARNESS.replace('@SOURCES@', includes)))
        subprocess.run(['cc', '-m32', '-std=gnu99', '-O2', '-Wall', '-Wextra', '-Werror',
                        '-no-pie', '-fno-strict-aliasing', '-fsanitize=undefined',
                        '-fno-sanitize-recover=all', '-I', str(ROOT), '-I', str(ROOT / 'include'),
                        str(source), '-o', str(binary)], check=True)
        subprocess.run([str(binary)], check=True)


if __name__ == '__main__':
    main()
