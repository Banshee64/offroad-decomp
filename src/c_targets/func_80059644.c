/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_synth.h"

/* Save the voices SynthSilence stops until SynthEndSave. `flags` picks music
 * and/or effects. */
void SynthBeginSave(s32 flags)
{
    if ((gSynthSaving = &gSynthSaveList) != 0) {
        gSynthSaving->count = 0;
        gSynthSaving->flags = flags;
    }
}
