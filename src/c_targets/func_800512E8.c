/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_sequencer.h"

/* Zero len bytes at dst. The address is an s32, like the memory addresses
 * SeqOpen keeps (retail SeqOpen passes it with no pointer conversion). */
void SeqClearMemory(s32 dst, s32 len)
{
    while (len--) {
        *(u8 *)dst++ = 0;
    }
}
