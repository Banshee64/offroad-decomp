#include "offroad_libaudio.h"

extern double alUsecScale; /* 1000000.0 (rodata) */
extern double alRoundHalf; /* 0.5 (rodata) */

/* _timeToSamplesNoRound: convert a duration in microseconds to sample frames. */
s32 _timeToSamplesNoRound(synth, micros)
ALSynth *synth;
s32 micros;
{
    float tmp;

    tmp = ((float) micros * (float) synth->outputRate / alUsecScale) + alRoundHalf;
    return (s32) tmp;
}
