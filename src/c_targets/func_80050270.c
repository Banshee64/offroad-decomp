/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_audio.h"

/* Effect delay in samples, rounded down to a multiple of 8. */
s32 AudioMsToSamples(s32 ms, f32 outputRate)
{
    return (s32)((f32)ms * (outputRate / 1000.0f)) & ~7;
}
