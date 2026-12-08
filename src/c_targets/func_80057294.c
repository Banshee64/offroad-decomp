/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_sequencer.h"

typedef long long s64;
typedef unsigned long long u64;

/* Ticks per update in 16.16 fixed point. */
s32 SeqCalcTickRate(s16 frameRate, s16 ticksPerBeat, s16 tempo)
{
    return (u64)((s64)tempo * 0x10000 * ticksPerBeat) / 60 / frameRate;
}
