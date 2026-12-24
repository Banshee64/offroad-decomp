#!/usr/bin/env python3
"""Check recovered VI-manager layouts and one-time initialization protocol."""
import subprocess
import sys
import tempfile
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "scripts"))
from c_modules import function_source, resolve_includes  # functions merged into modules

ROOT = Path(__file__).resolve().parent.parent
ABI_CONSTRUCTOR = r'''
#include <stddef.h>
#include "src/c_targets/func_8005DB70.c"
_Static_assert(sizeof(OSDevMgr) == 0x1c, "VI device manager size");
_Static_assert(offsetof(OSDevMgr, evtQueue) == 0xc, "event queue offset");
_Static_assert(sizeof(OSIoMesgHdr) == 8, "VI message header size");
_Static_assert(offsetof(OSIoMesgHdr, retQueue) == 4, "return queue offset");
'''
ABI_LOOP = r'''
#include <stddef.h>
#include "src/c_targets/func_8005DD08.c"
_Static_assert(sizeof(__OSViContext) == 0x30, "VI context size");
_Static_assert(offsetof(__OSViContext, retraceCount) == 2, "retrace count offset");
_Static_assert(offsetof(__OSViContext, msgq) == 0x10, "VI message queue offset");
_Static_assert(offsetof(OSDevMgr, evtQueue) == 0xc, "loop event queue offset");
'''
HARNESS = r'''
#include <assert.h>
#include <stdint.h>
#include <string.h>
#include "src/c_targets/func_8005DB70.c"

OSDevMgr D_80084D20;
OSThread D_8008DFA8;
OSMesgQueue D_8008F160;
u8 vimgr_bss_11C0;
OSMesg D_8008F178[5];
OSIoMesg D_8008F190, D_8008F1A8;
static int timer_calls, queue_calls, event_calls, get_pri_calls, set_pri_calls;
static int disable_calls, create_calls, init_calls, start_calls, restore_calls;
static s32 current_priority;
static s32 set_priorities[2];
static u32 restored_mask;
static void *created_thread, *created_argument, *created_stack;
static void (*created_entry)(void *);
static s32 created_id, created_priority;

void func_80062A10(void) { ++timer_calls; }
void func_80061EF0(OSMesgQueue *queue, OSMesg *messages, s32 count) {
    assert(queue == &D_8008F160 && messages == D_8008F178 && count == 5);
    ++queue_calls;
}
void func_800626A0(OSEvent event, OSMesgQueue *queue, OSMesg message) {
    assert(queue == &D_8008F160);
    assert((event == 7 && message == &D_8008F190) ||
           (event == 3 && message == &D_8008F1A8));
    ++event_calls;
}
OSPri func_80061FF0(OSThread *thread) { assert(thread == 0); ++get_pri_calls; return current_priority; }
void func_80062740(OSThread *thread, OSPri priority) {
    assert(thread == 0 && set_pri_calls < 2);
    set_priorities[set_pri_calls++] = priority;
}
u32 func_80061D00(void) { ++disable_calls; return 0x12345678; }
void func_80061F20(OSThread *thread, OSId id, void (*entry)(void *), void *argument,
                   void *stack, OSPri priority) {
    ++create_calls;
    created_thread = thread; created_id = id; created_entry = entry;
    created_argument = argument; created_stack = stack; created_priority = priority;
}
void func_80066270(void) { ++init_calls; }
void func_800628B0(OSThread *thread) { assert(thread == &D_8008DFA8); ++start_calls; }
void func_80061D20(u32 mask) { restored_mask = mask; ++restore_calls; }
void func_8005DD08(void *argument) { (void)argument; }

static void reset(void) {
    memset(&D_80084D20, 0, sizeof(D_80084D20));
    memset(&D_8008F190, 0xff, sizeof(D_8008F190));
    memset(&D_8008F1A8, 0xff, sizeof(D_8008F1A8));
    timer_calls = queue_calls = event_calls = get_pri_calls = set_pri_calls = 0;
    disable_calls = create_calls = init_calls = start_calls = restore_calls = 0;
    restored_mask = 0; created_thread = created_argument = created_stack = 0;
    created_entry = 0; created_id = created_priority = -1;
}

static void test_initialize(void) {
    reset();
    current_priority = 5;
    func_8005DB70(10);
    assert(timer_calls == 1 && queue_calls == 1 && event_calls == 2 && get_pri_calls == 1);
    assert(disable_calls == 1 && create_calls == 1 && init_calls == 1 && start_calls == 1);
    assert(restore_calls == 1 && restored_mask == 0x12345678);
    assert(set_pri_calls == 2 && set_priorities[0] == 10 && set_priorities[1] == 5);
    assert(D_8008F190.hdr.type == 13 && D_8008F1A8.hdr.type == 14);
    assert(D_8008F190.hdr.pri == 0 && D_8008F1A8.hdr.pri == 0);
    assert(D_8008F190.hdr.retQueue == 0 && D_8008F1A8.hdr.retQueue == 0);
    assert(D_80084D20.active == 1 && D_80084D20.thread == &D_8008DFA8);
    assert(D_80084D20.cmdQueue == &D_8008F160 && D_80084D20.evtQueue == &D_8008F160);
    assert(D_80084D20.acsQueue == 0 && D_80084D20.dma == 0 && D_80084D20.edma == 0);
    assert(created_thread == &D_8008DFA8 && created_id == 0 && created_entry == func_8005DD08);
    assert(created_argument == &D_80084D20 && created_stack == &vimgr_bss_11C0 && created_priority == 10);
}

static void test_active_manager_is_unchanged(void) {
    reset();
    D_80084D20.active = 1;
    func_8005DB70(10);
    assert(timer_calls == 0 && create_calls == 0 && restore_calls == 0 && set_pri_calls == 0);
}

int main(void) {
    test_initialize();
    test_active_manager_is_unchanged();
    return 0;
}
'''


def main():
    with tempfile.TemporaryDirectory(prefix="offroad-vi-manager-") as directory:
        directory = Path(directory)
        for name, text in (("constructor_abi.c", ABI_CONSTRUCTOR), ("loop_abi.c", ABI_LOOP)):
            source = directory / name
            source.write_text(resolve_includes(text))
            subprocess.run(["mips64-elf-gcc", "-std=c11", "-mabi=32", "-EB",
                            "-fsyntax-only", "-I", str(ROOT), "-I", str(ROOT / "include"),
                            str(source)], check=True)
        source = directory / "test.c"
        binary = directory / "test"
        source.write_text(resolve_includes(HARNESS))
        for optimization in ("-O0", "-O2"):
            subprocess.run(["cc", "-std=c99", optimization, "-fsanitize=undefined",
                            "-fno-sanitize-recover=all", "-I", str(ROOT),
                            "-I", str(ROOT / "include"), "-Wno-pointer-to-int-cast",
                            "-Wno-int-to-pointer-cast", str(source), "-o", str(binary)], check=True)
            subprocess.run([str(binary)], check=True)
    print("VI manager: MIPS ABI plus O0/O2 UBSan initialization cases passed")


if __name__ == "__main__":
    main()
