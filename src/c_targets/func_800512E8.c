/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_sequencer.h"

void SeqClearMemory(u8 *dst, s32 len)
{
    while (len--) {
        *dst++ = 0;
    }
}
