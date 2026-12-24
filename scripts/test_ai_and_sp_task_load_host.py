#!/usr/bin/env python3
"""Check AI buffer submission and SP task-loader control/DMA sequencing."""
import subprocess
import sys
import tempfile
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "scripts"))
from c_modules import function_source, resolve_includes  # functions merged into modules

ROOT = Path(__file__).resolve().parent.parent
ABI_CHECK = r'''
#include <stddef.h>
#include "src/c_targets/func_8005D880.c"
_Static_assert(sizeof(OSTask) == 0x40, "OSTask size");
_Static_assert(offsetof(OSTask_t, flags) == 4, "task flags");
_Static_assert(offsetof(OSTask_t, ucode_boot) == 8, "boot address");
_Static_assert(offsetof(OSTask_t, ucode) == 0x10, "microcode address");
_Static_assert(offsetof(OSTask_t, ucode_data) == 0x18, "data address");
_Static_assert(offsetof(OSTask_t, yield_data_ptr) == 0x38, "yield address");
'''
HARNESS = r'''
#include <assert.h>
#include <stdint.h>
#include <string.h>
#define OFFROAD_HOST_TEST
#include "src/c_targets/func_8005D6B0.c"
#include "src/c_targets/func_8005D7E0.c"
#include "src/c_targets/func_8005D880.c"

u8 D_80084D10;
s32 D_80085AB8;
OSTask D_8008DF60;
volatile u32 test_ai_dram_addr, test_ai_len;
volatile u32 test_ai_dacrate, test_ai_bitrate, test_ai_control;
static int ai_busy, translates;
static u32 translated[16];

s32 func_800660E0(void) { return ai_busy; }
u32 func_80062D10(void *address) {
    assert(translates < 16);
    translated[translates++] = (u32)(uintptr_t)address;
    return (u32)(uintptr_t)address;
}

static void test_ai_buffers(void) {
    int prior;
    D_80084D10 = 0;
    ai_busy = 0;
    translates = 0;
    test_ai_dram_addr = test_ai_len = 0;
    assert(func_8005D7E0((void *)(uintptr_t)0x80002000, 0) == 0);
    assert(D_80084D10 == 1 && translates == 1 && translated[0] == 0x80002000);
    assert(test_ai_dram_addr == 0x80002000 && test_ai_len == 0);

    assert(func_8005D7E0((void *)(uintptr_t)0x80004000, 0x120) == 0);
    assert(D_80084D10 == 0 && translates == 2 && translated[1] == 0x80002000);
    assert(test_ai_dram_addr == 0x80002000 && test_ai_len == 0x120);

    D_80084D10 = 1;
    ai_busy = 1;
    prior = translates;
    test_ai_dram_addr = 0x11111111;
    test_ai_len = 0x22222222;
    assert(func_8005D7E0((void *)(uintptr_t)0x80002000, 0) == -1);
    assert(D_80084D10 == 1 && translates == prior);
    assert(test_ai_dram_addr == 0x11111111 && test_ai_len == 0x22222222);
}

static void test_ai_frequency(void) {
    D_80085AB8 = 48681812;
    test_ai_dacrate = test_ai_bitrate = test_ai_control = 0;
    assert(func_8005D6B0(44100) == D_80085AB8 / 1104);
    assert(test_ai_dacrate == 1103 && test_ai_bitrate == 15 && test_ai_control == 1);

    test_ai_dacrate = 0x11111111;
    test_ai_bitrate = 0x22222222;
    test_ai_control = 0x33333333;
    assert(func_8005D6B0(1000000) == -1);
    assert(test_ai_dacrate == 0x11111111 && test_ai_bitrate == 0x22222222);
    assert(test_ai_control == 0x33333333);
}

static int copy_calls, cache_calls, status_calls, pc_calls, pc_retries;
static int dma_calls, device_calls, device_retries;
static u32 first_dma_address, first_dma_size, second_dma_address, second_dma_size;
static void *first_dma_source, *second_dma_source;

void func_80061470(void *source, void *destination, s32 size) {
    assert(size == 0x40 && source != destination);
    ++copy_calls;
    /* The N64 descriptor is 0x40 bytes; host pointers widen its representation. */
    memcpy(destination, source, sizeof(OSTask));
}
void func_80061E40(void *address, s32 size) {
    assert(address == &D_8008DF60 && size == 0x40);
    ++cache_calls;
}
void func_80066130(u32 status) {
    assert(status == 0x2b00);
    ++status_calls;
}
s32 func_80066140(u32 pc) {
    assert(pc == 0x04001000);
    return pc_calls++ < pc_retries ? -1 : 0;
}
s32 func_80066170(s32 direction, u32 sp_address, void *dram_address, u32 size) {
    assert(direction == 1);
    if (dma_calls < 2) {
        first_dma_address = sp_address;
        first_dma_source = dram_address;
        first_dma_size = size;
    } else {
        second_dma_address = sp_address;
        second_dma_source = dram_address;
        second_dma_size = size;
    }
    return dma_calls++ % 2 == 0 ? -1 : 0;
}
s32 func_80066100(void) { return device_calls++ < device_retries; }

static void reset_task_spies(void) {
    copy_calls = cache_calls = status_calls = pc_calls = dma_calls = device_calls = 0;
    pc_retries = 2;
    device_retries = 3;
    translates = 0;
    memset(&D_8008DF60, 0, sizeof(D_8008DF60));
}

static OSTask sample_task(u32 flags) {
    OSTask task;
    memset(&task, 0, sizeof(task));
    task.t.flags = flags;
    task.t.ucode_boot = (void *)(uintptr_t)0x80001000;
    task.t.ucode_boot_size = 0x180;
    task.t.ucode = (void *)(uintptr_t)0x80002000;
    task.t.ucode_data = (void *)(uintptr_t)0x80003000;
    task.t.dram_stack = (void *)(uintptr_t)0x80004000;
    task.t.output_buff = (void *)(uintptr_t)0x80005000;
    task.t.output_buff_size = (void *)(uintptr_t)0x80006000;
    task.t.data_ptr = (void *)(uintptr_t)0x80007000;
    task.t.yield_data_ptr = (void *)(uintptr_t)0x80008000;
    task.t.yield_data_size = 0x900;
    return task;
}

static void check_task(u32 flags) {
    OSTask input = sample_task(flags);
    func_8005D880(&input);
    assert(copy_calls == 1 && translates == 7 && cache_calls == 1 && status_calls == 1);
    assert(pc_calls == pc_retries + 1);
    assert(device_calls == device_retries + 1 && dma_calls == 4);
    assert(first_dma_address == 0x04000fc0 && first_dma_source == &D_8008DF60);
    assert(first_dma_size == 0x40);
    assert(second_dma_address == 0x04001000);
    assert(second_dma_source == (void *)(uintptr_t)0x80001000 && second_dma_size == 0x180);
    if (flags & 1) {
        assert((input.t.flags & 1) == 0);
        assert((u32)D_8008DF60.t.ucode_data == 0x80008000);
        assert(D_8008DF60.t.ucode_data_size == 0x900);
    } else {
        assert(input.t.flags == 0);
        assert((u32)D_8008DF60.t.ucode_data == 0x80003000);
    }
}

int main(void) {
    test_ai_frequency();
    test_ai_buffers();
    reset_task_spies();
    check_task(0);
    reset_task_spies();
    check_task(1);
    return 0;
}
'''


def main():
    with tempfile.TemporaryDirectory(prefix="offroad-ai-task-") as directory:
        source = Path(directory) / "test.c"
        binary = Path(directory) / "test"
        abi = Path(directory) / "abi.c"
        abi.write_text(resolve_includes(ABI_CHECK))
        subprocess.run(["mips64-elf-gcc", "-std=c11", "-mabi=32", "-EB",
                        "-fsyntax-only", "-I", str(ROOT), "-I", str(ROOT / "include"),
                        str(abi)], check=True)
        source.write_text(resolve_includes(HARNESS))
        for optimization in ("-O0", "-O2"):
            subprocess.run(["cc", "-std=c99", optimization, "-fsanitize=undefined",
                            "-fno-sanitize-recover=all", "-I", str(ROOT),
                            "-I", str(ROOT / "include"), "-Wno-pointer-to-int-cast",
                            "-Wno-int-to-pointer-cast", str(source),
                            "-o", str(binary)], check=True)
            subprocess.run([str(binary)], check=True)
    print("AI frequency/buffer and SP task loader: MIPS ABI plus O0/O2 UBSan protocol cases passed")


if __name__ == "__main__":
    main()
