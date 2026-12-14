/* ido: 5.3 */
#include "offroad_synth.h"

/* Stop saving the voices that SynthSilence stops. */
void SynthEndSave(void)
{
    gSynthSaving = 0;
}
