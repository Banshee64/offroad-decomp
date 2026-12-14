/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_synth.h"

/* Scale pitches for the output rate: gSynthPitchScale = gSynthBaseRate /
 * outputRate. */
void SynthSetOutputRate(u32 outputRate)
{
    gSynthPitchScale = gSynthBaseRate / (f32)outputRate;
}
