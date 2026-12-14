/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_synth.h"

/* Set stereo (nonzero) or mono output. */
void SynthSetStereo(u8 stereo)
{
    gSynthStereo = stereo;
}
