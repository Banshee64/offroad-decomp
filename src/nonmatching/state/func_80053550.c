#include "offroad_types.h"

/* Marks an active entry, consumes its countdown byte, and clears its enable byte at zero. */
void func_80053550(u8 *entry, u8 *state)
{
    register u32 header __asm__("$14");
    register u32 shifted __asm__("$24");
    register u8 flags __asm__("$8");
    register u8 marked __asm__("$11");
    register u8 active __asm__("$12");
    register u8 timer __asm__("$13");
    register u8 nextTimer __asm__("$14");
    register u32 maskedTimer __asm__("$15");

    header = *(u32 *)entry;
    __asm__ volatile("nop" : "=r"(header) : "0"(header));
    shifted = header << 3;
    if ((s32)shifted >= 0) {
        flags = *entry;
        __asm__ volatile("nop" : "=r"(flags) : "0"(flags));
        marked = flags | 0x40;
        *(volatile u8 *)entry = marked;
        __asm__ volatile("" : : : "memory");
        __asm__ volatile("" : "=r"(marked) : "0"(marked));
        active = marked | 0x10;
        *entry = active;
        timer = state[5];
        __asm__ volatile("nop" : "=r"(timer) : "0"(timer));
        nextTimer = timer - 1;
        maskedTimer = nextTimer & 0xFF;
        if (maskedTimer != 0) {
            state[5] = nextTimer;
            return;
        }
        state[5] = nextTimer;
        state[1] = 0;
    }
}
