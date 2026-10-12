#include "offroad_types.h"

/* SDK-independent semantic expansion of 80016FC8. Output is 26 numeric
 * command words, not host-endian DMA memory. This does not emulate the RDP. */
static u32 coordinate(u32 s, u32 t, unsigned shift) {
    return (((s << shift) & 0xFFFu) << 12) | ((t << 2) & 0xFFFu);
}

static u32 asr(u32 value, unsigned bits) {
    return (value >> bits) | ((value & 0x80000000u) ? (~0u << (32 - bits)) : 0);
}

void offroad_ci4_tile_commands(const u32 *args, u32 *words) {
    u32 image = args[0], top = args[1], left = args[2];
    u32 bottom = args[3], right = args[4], palette = args[5];
    u32 line = (asr(asr(right - left + 1, 1) + 7, 3) & 0x1FFu) << 9;

    words[0] = 0xFD48007F; /* CI8 load view: 128 bytes per source row. */
    words[1] = image - 0x80000000u;
    words[2] = 0xF5480000 | line;
    words[3] = 0x07000000;
    words[4] = 0xE6000000;
    words[5] = 0;
    words[6] = 0xF4000000 | coordinate(left, top, 1);
    words[7] = 0x07000000 | coordinate(right, bottom, 1);
    words[8] = 0xE7000000;
    words[9] = 0;
    words[10] = 0xF5400000 | line; /* CI4 render view. */
    words[11] = 0;
    words[12] = 0xF2000000 | coordinate(left, top, 2);
    words[13] = coordinate(right, bottom, 2);
    words[14] = 0xFD100000;
    words[15] = palette - 0x80000000u;
    words[16] = 0xE8000000;
    words[17] = 0;
    words[18] = 0xF5000100;
    words[19] = 0x07000000;
    words[20] = 0xE6000000;
    words[21] = 0;
    words[22] = 0xF0000000;
    words[23] = 0x073FC000;
    words[24] = 0xE7000000;
    words[25] = 0;
}
