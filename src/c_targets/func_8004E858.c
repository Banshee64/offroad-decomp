#include "offroad_types.h"

/* XOR the 0x800-byte save block with its checksum word temporarily cleared. */
u32 PakSaveChecksum(u32 *block) {
    u32 checksum = 0;
    u32 saved = block[2];
    u32 count = 0;
    u32 *cursor = block;
    block[2] = 0;
    do {
        checksum ^= *cursor++;
    } while (++count < 0x200);
    block[2] = saved;
    return checksum;
}
