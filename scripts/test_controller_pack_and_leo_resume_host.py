#!/usr/bin/env python3
"""Exercise recovered PIF read packing and LEO PI-event resumption."""
import subprocess
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
ABI_CHECK = r'''
#include <stddef.h>
#include "src/c_targets/func_8005E64C.c"
#include "src/c_targets/func_8006974C.c"
_Static_assert(sizeof(OffroadContReadFormat) == 8, "PIF read record size");
_Static_assert(sizeof(OffroadPifRam) == 64, "PIF RAM size");
_Static_assert(sizeof(OffroadLeoMessageQueue) == 0x18, "message queue size");
_Static_assert(offsetof(OffroadLeoMessageQueue, messages) == 0x14, "message buffer offset");
_Static_assert(sizeof(OffroadLeoEventState) == 8, "PI event state size");
'''
HARNESS = r'''
#include <assert.h>
#include <stdint.h>
#include <string.h>
#include "src/c_targets/func_8005E64C.c"
#include "src/c_targets/func_8006974C.c"

u8 D_800970E4;
OffroadPifRam D_80094B00;
OffroadLeoEventState D_8012C178[9];
void *D_80085AD8;
static int enqueue_calls;
static void *enqueued_thread;
static void *message_slots[3];

void *func_80068D84(void **queue) {
    void *thread = *queue;
    *queue = *(void **)thread;
    return thread;
}
void func_80068D3C(void **queue, void *thread) {
    assert(queue == &D_80085AD8);
    ++enqueue_calls;
    enqueued_thread = thread;
}

static void test_pack(void) {
    static const u8 record[8] = {0xff, 1, 4, 1, 0xff, 0xff, 0xff, 0xff};
    memset(&D_80094B00, 0xa5, sizeof(D_80094B00));
    D_800970E4 = 2;
    func_8005E64C();
    assert(memcmp(&D_80094B00, record, sizeof(record)) == 0);
    assert(memcmp((u8 *)&D_80094B00 + 8, record, sizeof(record)) == 0);
    assert(((u8 *)&D_80094B00)[16] == 0xfe);
    assert(D_80094B00.pif_status == 1);
}

static void test_resume(void) {
    struct Thread { void *next; } waiting = {0}, next = {0};
    OffroadLeoMessageQueue queue;
    int message = 42;
    memset(&queue, 0, sizeof(queue));
    memset(D_8012C178, 0, sizeof(D_8012C178));
    queue.first = 2;
    queue.valid_count = 0;
    queue.message_count = 3;
    queue.messages = message_slots;
    waiting.next = &next;
    queue.message_thread_queue = &waiting;
    D_8012C178[8].queue = &queue;
    D_8012C178[8].message = &message;
    enqueue_calls = 0;
    func_8006974C();
    assert(queue.messages[2] == &message && queue.valid_count == 1);
    assert(queue.message_thread_queue == &next);
    assert(enqueue_calls == 1 && enqueued_thread == &waiting);

    queue.valid_count = queue.message_count;
    enqueue_calls = 0;
    func_8006974C();
    assert(enqueue_calls == 0 && queue.valid_count == queue.message_count);
}

int main(void) {
    test_pack();
    test_resume();
    return 0;
}
'''


def main():
    with tempfile.TemporaryDirectory(prefix="offroad-controller-leo-") as directory:
        directory = Path(directory)
        abi = directory / "abi.c"
        source = directory / "test.c"
        binary = directory / "test"
        abi.write_text(ABI_CHECK)
        subprocess.run(["mips64-elf-gcc", "-std=c11", "-mabi=32", "-EB",
                        "-fsyntax-only", "-I", str(ROOT), "-I", str(ROOT / "include"),
                        str(abi)], check=True)
        source.write_text(HARNESS)
        for optimization in ("-O0", "-O2"):
            subprocess.run(["cc", "-std=c99", optimization, "-fsanitize=undefined",
                            "-fno-sanitize-recover=all", "-I", str(ROOT),
                            "-I", str(ROOT / "include"), str(source), "-o", str(binary)], check=True)
            subprocess.run([str(binary)], check=True)
    print("Controller PIF pack and LEO resume: MIPS ABI plus O0/O2 UBSan cases passed")


if __name__ == "__main__":
    main()
