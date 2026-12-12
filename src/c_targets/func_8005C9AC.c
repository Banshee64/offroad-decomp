#include "offroad_types.h"

typedef struct {
    u8 pad[0x44];
    s32 output_rate;
} AudioTimingConfig;

extern double synthesizer_rodata_0010;
extern double synthesizer_rodata_0018;

/* _timeToSamples: convert microseconds to 16-sample-aligned sample frames. */
s32 _timeToSamples(config, usec)
AudioTimingConfig *config;
s32 usec;
{
    float samples;

    samples = ((float) usec * (float) config->output_rate / synthesizer_rodata_0010)
              + synthesizer_rodata_0018;
    return (s32) samples & -16;
}
