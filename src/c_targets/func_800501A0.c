/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_audio.h"

/* Fill len bytes at dst with value. */
void AudioFillBytes(u8 *dst, u8 value, s32 len)
{
    while (len--) {
        *dst++ = value;
    }
}
