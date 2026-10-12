#include "offroad_scheduler_matching.h"

extern void *func_80069800(void *, int, u32);

void func_8004E890(u8 *block) {
    int count;
    int enabled;
    unsigned long cursor;
    func_80069800(block, 0, 0x800);
    enabled = 1;
#ifndef OFFROAD_HOST_TEST
    __asm__("" : "=r"(enabled) : "0"(enabled));
#endif
    count = 7;
    cursor = (unsigned long)block + 7;
    do {
        *(u8 *)(cursor + 12) = enabled;
        cursor--;
    } while (--count >= 0);
    SCHEDULER_VOID_RETURN_BARRIER();
}
SCHEDULER_RETURN_TAIL();
