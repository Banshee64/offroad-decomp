/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_synth.h"

/* Fade a voice out over its region's release time. */
void SynthReleaseVoice(SynthVoice *voice)
{
    alSynSetPriority(gAudioSynth, &gAudioVoices[voice->index], 0);
    alSynSetVol(gAudioSynth, &gAudioVoices[voice->index], 0, voice->region->releaseTime * 1000);
    voice->releasing = 1;
    voice->attacking = 0;
    voice->time = *gSynthClock + voice->region->releaseTime;
}
