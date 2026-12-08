/* ido: 5.3 */
/* OFFROAD_TRAILING_ZERO_PADDING */
#include "offroad_synth.h"

/* Fade a voice out over `time` milliseconds. */
void SynthFadeVoice(SynthVoice *voice, s32 time)
{
    alSynSetPriority(gAudioSynth, &gAudioVoices[voice->index], 0);
    alSynSetVol(gAudioSynth, &gAudioVoices[voice->index], 0, time * 1000);
    voice->releasing = 1;
    voice->attacking = 0;
    voice->time = *gSynthClock + time;
}
