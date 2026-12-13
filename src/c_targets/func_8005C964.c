#include "offroad_libaudio.h"

extern double D_80087C20; /* 1000000.0 (rodata) */
extern double D_80087C28; /* 0.5 (rodata) */

/* _timeToSamplesNoRound: convert a duration in microseconds to sample frames. */
s32 _timeToSamplesNoRound(synth, micros)
ALSynth *synth;
s32 micros;
{
    float tmp;

    tmp = ((float) micros * (float) synth->outputRate / D_80087C20) + D_80087C28;
    return (s32) tmp;
}
