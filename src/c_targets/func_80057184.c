/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_sequencer.h"

extern s32 (*D_8008B6C4)(u8, s32, s32, void *, s32);

/* Returns a negative value on failure. The game sets no decompressor. */
s32 SeqDecompress(u8 compression, s32 file, s32 offset, void *dst, s32 size)
{
    if (D_8008B6C4 != 0) {
        return D_8008B6C4(compression, file, offset, dst, size);
    }
    return -1;
}
