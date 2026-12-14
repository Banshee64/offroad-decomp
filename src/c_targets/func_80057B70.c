/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_sequencer.h"

/* Copy len bytes from src to dst. */
void SeqCopyBytes(u8 *dst, u8 *src, s32 len)
{
    while (len--) {
        *dst++ = *src++;
    }
}
