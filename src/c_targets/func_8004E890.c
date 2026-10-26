/* kmc-flags: -g */
#include "offroad_types.h"

extern void *func_80069800(void *, int, u32);

void func_8004E890(u8 *block) {
    int count;
    int enabled;
    unsigned long cursor;
    func_80069800(block, 0, 0x800);
    enabled = 1;
    count = 7;
    cursor = (unsigned long)block + 7;
    do {
        *(u8 *)(cursor + 12) = enabled;
        cursor--;
    } while (--count >= 0);
}
