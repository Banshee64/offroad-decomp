/* kmc-flags: -g */
#include "offroad_types.h"
#include "offroad_os.h"

extern void *func_80069800(void *, int, u32);

/* Clear the 0x800-byte save block (memset) and set its eight bytes 12..19 to 1. */
void PakSaveClear(u32 *block) {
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
