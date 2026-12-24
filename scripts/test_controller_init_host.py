#!/usr/bin/env python3
"""Exercise controller startup timing, idempotence, and DMA sequencing."""
import subprocess
import sys
import tempfile
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "scripts"))
from c_modules import function_source, resolve_includes  # functions merged into modules

ROOT = Path(__file__).resolve().parents[1]
HARNESS = r'''
#define OFFROAD_HOST_TEST
#include <assert.h>
#include "src/c_targets/func_8005E710.c"
u32 D_80085A60;
unsigned long long D_80085AB0;
u8 D_800970E4, D_80102110;
OSPifRam D_80094B00;
OSMesgQueue D_8012C470;
void *D_801021C0;
static unsigned long long now, expected_delay;
static int events[16], count, dma_count;
static OSMesgQueue main_queue;
static void *timer_queue, *timer_message;
static void event(int value) { assert(count < 16); events[count++] = value; }
unsigned long long func_80062010(void) { event(1); return now; }
unsigned long long func_80069C40(unsigned long long a, unsigned long long b) {
    assert(b == 2); return a / b;
}
void func_80061EF0(OSMesgQueue *q, OSMesg *buffer, s32 n) {
    assert(n == 1);
    if (q == &D_8012C470) { assert(buffer == &D_801021C0); event(9); }
    else { timer_queue = q; timer_message = buffer; event(2); }
}
s32 func_80062810(OSTimer *t, unsigned long long value,
                  unsigned long long interval, OSMesgQueue *q, void *m) {
    assert(t && q == timer_queue && m == timer_message);
    assert(value == expected_delay && interval == 0); event(3); return 0;
}
s32 func_800623F0(OSMesgQueue *q, OSMesg *m, s32 flags) {
    assert(flags == 1 && m);
    if (q == &main_queue) event(6);
    else { assert(q == timer_queue && m == timer_message); event(4); }
    return 0;
}
void func_8005E994(u8 command) {
    assert(command == 0 && D_800970E4 == 4); event(5);
}
s32 func_80066490(s32 direction, void *buffer) {
    assert(buffer == &D_80094B00 && direction == (dma_count == 0));
    dma_count++; event(direction ? 10 : 11); return direction ? -7 : -9;
}
void func_8005E8E0(u8 *pattern, OSContStatus *data) {
    *pattern = 5; data->type = 0x500; event(7);
}
void func_80066550(void) { assert(D_80102110 == 0); event(8); }
static void scenario(unsigned long long ticks, int wait) {
    static const int early[] = {1,2,3,4,5,10,6,11,6,7,8,9};
    static const int late[] = {1,5,10,6,11,6,7,8,9};
    const int *expected = wait ? early : late;
    int n = wait ? 12 : 9;
    int i;
    u8 pattern = 0;
    OSContStatus data;
    D_80085A60 = 0; D_80102110 = 0xff; count = dma_count = 0;
    now = ticks; expected_delay = D_80085AB0 / 2 - ticks;
    assert(func_8005E710(&main_queue, &pattern, &data) == -9);
    assert(pattern == 5 && data.type == 0x500 && D_80085A60 == 1);
    assert(count == n && dma_count == 2);
    for (i = 0; i < n; i++) assert(events[i] == expected[i]);
    assert(func_8005E710(&main_queue, &pattern, &data) == 0);
    assert(count == n);
}
int main(void) {
    D_80085AB0 = 200;
    scenario(20, 1); scenario(100, 0); scenario(101, 0);
    D_80085AB0 = 0x200000010ULL;
    scenario(0xffffffffULL, 1);
    return 0;
}
'''
with tempfile.TemporaryDirectory() as temp:
    source = Path(temp) / "test.c"
    executable = Path(temp) / "test"
    source.write_text(resolve_includes(HARNESS))
    subprocess.run(["gcc", "-std=c99", "-Wall", "-Wextra", "-Werror",
                    "-I", str(ROOT), "-I", str(ROOT / "include"),
                    str(source), "-o", str(executable)], check=True)
    subprocess.run([str(executable)], check=True)
print("PASS: controller startup, timing boundaries, 64-bit borrow, and idempotence")
