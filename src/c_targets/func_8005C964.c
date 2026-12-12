#include "offroad_types.h"

typedef struct {
    u8 pad[0x44];
    s32 output_rate;
} AudioTimingConfig;

extern double D_80087C20;
extern double D_80087C28;

/* _timeToSamplesNoRound: convert a duration in microseconds to sample frames. */
s32 _timeToSamplesNoRound(config, usec)
AudioTimingConfig *config;
s32 usec;
{
    float samples;

    samples = ((float) usec * (float) config->output_rate / D_80087C20) + D_80087C28;
    return (s32) samples;
}
