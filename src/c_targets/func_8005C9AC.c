#include "offroad_libaudio.h"

extern double synthesizer_rodata_0010;
extern double synthesizer_rodata_0018;

/* _timeToSamples: convert microseconds to 16-sample-aligned sample frames. */
s32 _timeToSamples(synth, micros)
ALSynth *synth;
s32 micros;
{
    float tmp;

    tmp = ((float) micros * (float) synth->outputRate / synthesizer_rodata_0010)
          + synthesizer_rodata_0018;
    return (s32) tmp & -16;
}
